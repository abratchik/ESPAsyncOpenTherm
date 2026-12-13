#ifndef ESP_ASYNC_OPEN_THERM_H
#define ESP_ASYNC_OPEN_THERM_H

#include <Arduino.h>
#include <type_traits>

#include "OTManchesterDecoder.h"
#include "OTProtocol.h"

#if defined(ESP32)
#include <Ticker.h>
#endif

#define ESPASYNCOPENTHERM_VERSION "0.1.0"

#ifndef IRAM_ATTR
#define IRAM_ATTR
#endif

class AsyncOpenTherm {
public:
    enum class State : uint8_t { IDLE, SENDING, AWAITING, DONE, TIMEOUT, ERROR };
    typedef void (*ResponseCallback)(uint32_t response, State status);

    enum class MessageType : uint8_t {
        READ_DATA = 0,
        WRITE_DATA = 1,
        READ_ACK = 4,
        WRITE_ACK = 5,
        DATA_INVALID = 6,
        UNKNOWN_DATA_ID = 7
    };

    // RX/TX connect to the logic-level side of an OpenTherm interface circuit.
    // The OpenTherm bus itself must never connect directly to an ESP GPIO.
    bool begin(uint8_t rxPin) {
        return begin(rxPin, NOT_CONNECTED, false, false);
    }

    template <typename T>
    typename std::enable_if<std::is_same<T, bool>::value, bool>::type
    begin(uint8_t rxPin, T inverted) {
        return begin(rxPin, NOT_CONNECTED, inverted, false);
    }

    bool begin(uint8_t rxPin, uint8_t txPin, bool rxInverted = false,
               bool txInverted = false) {
        if (started || (activeInstance() != nullptr && activeInstance() != this)) {
            return false;
        }
        if (rxPin > 15U ||
            (txPin != NOT_CONNECTED && (txPin > 15U || txPin == rxPin))) {
            return false;
        }

        this->rxPin = rxPin;
        this->txPin = txPin;
        this->txInverted = txInverted;
        decoder.setInverted(rxInverted);
        pinMode(rxPin, INPUT);
        if (txPin != NOT_CONNECTED) {
            pinMode(txPin, OUTPUT);
            writeTxLevel(true);
        }
        resetRxQueue();
        activeInstance() = this;
        started = true;
        attachInterrupt(digitalPinToInterrupt(rxPin), receiveISR, CHANGE);
        return true;
    }

    AsyncOpenTherm() = default;

    ~AsyncOpenTherm() {
        end();
    }

    AsyncOpenTherm(const AsyncOpenTherm&) = delete;
    AsyncOpenTherm& operator=(const AsyncOpenTherm&) = delete;

    void end() {
        if (!started) {
            return;
        }

        detachInterrupt(digitalPinToInterrupt(rxPin));
        if (txTimerActive) {
#if defined(ESP8266)
            timer1_detachInterrupt();
            timer1_disable();
#elif defined(ESP32)
            txTicker.detach();
#endif
            txTimerActive = false;
        }
        if (txPin != NOT_CONNECTED) {
            writeTxLevel(true);
        }
        if (activeInstance() == this) {
            activeInstance() = nullptr;
        }
        started = false;
        state = State::IDLE;
        txFinished = false;
        resetRxQueue();
        decoder.reset();
    }

    // Non-blocking: arms the transaction, returns immediately.
    // Returns false if a transaction is already in progress.
    bool send(uint32_t request, ResponseCallback callback = nullptr) {
        if (!started || txPin == NOT_CONNECTED || state != State::IDLE ||
            !hasEvenParity(request) || !isMasterRequest(request)) {
            return false;
        }

        noInterrupts();
        txBuffer = request;
        responseReady = false;
        transactionSucceeded = false;
        transactionTimedOut = false;
        transactionResultAvailable = false;
        responseCallback = callback;
        responseError = false;
        rxTransactionError = false;
        rxFrameAvailable = false;
        rxBuffer = 0;
        receivedBuffer = 0;
        txFinished = false;
        txFinishedAt = 0;
        txHalfIndex = 0;
        rxHead = 0;
        rxTail = 0;
        rxOverflow = false;
        txTimerActive = true;
        decoder.reset();
        state = State::SENDING;
        interrupts();

        writeTxLevel(halfBitLevel(this, 0));
#if defined(ESP8266)
        timer1_attachInterrupt(transmitISR);
        timer1_enable(TIM_DIV16, TIM_EDGE, TIM_SINGLE);
        timer1_write(HALF_BIT_TICKS);
#elif defined(ESP32)
        txTicker.attach_us(500, transmitTickerCallback);
#else
        txTimerActive = false;
        state = State::IDLE;
        return false;
#endif
        return true;
    }

    // Call frequently from loop(); this advances the transaction and decodes
    // queued receive edges outside interrupt context.
    void run() {
        if (state == State::SENDING && txFinished) {
            state = State::AWAITING;
            deadline = txFinishedAt + RESPONSE_WINDOW;
        }

        decodeReceivedEdges();

        switch (state) {
            case State::AWAITING:
                if (responseReady) {
                    finishTransaction(responseError ? State::ERROR : State::DONE,
                                      static_cast<uint32_t>(rxBuffer));
                } else if (rxTransactionError) {
                    finishTransaction(State::ERROR, 0);
                } else if ((int32_t)(micros() - deadline) >= 0) {
                    finishTransaction(State::TIMEOUT, 0);
                }
                break;

            case State::DONE:
            case State::TIMEOUT:
                state = State::IDLE;
                break;

            default:
                break;
        }
    }

    bool isIdle() const { return state == State::IDLE; }
    bool succeeded() const { return transactionSucceeded; }
    uint32_t result() const { return static_cast<uint32_t>(rxBuffer); }
    bool timedOut() const { return transactionTimedOut; }
    State getState() const { return state; }

    bool takeTransactionResult(bool& success) {
        if (!transactionResultAvailable) {
            return false;
        }

        success = transactionSucceeded;
        transactionResultAvailable = false;
        return true;
    }

    static uint32_t makeMessage(MessageType type, OpenThermMessageID id,
                                uint16_t data) {
        uint32_t message =
            (static_cast<uint32_t>(type) << 28U) |
            (static_cast<uint32_t>(id) << 16U) |
            static_cast<uint32_t>(data);
        if (hasOddParity(message)) {
            message |= 0x80000000UL;
        }
        return message;
    }

    bool readReceivedFrame(uint32_t& frame) {
        if (!rxFrameAvailable) {
            return false;
        }

        frame = static_cast<uint32_t>(receivedBuffer);
        rxFrameAvailable = false;
        return true;
    }

    bool takeRxOverflow() {
        noInterrupts();
        const bool overflowed = rxOverflowDetected;
        rxOverflowDetected = false;
        interrupts();
        return overflowed;
    }

    uint32_t invalidFrameCount() const { return invalidFrames; }
    bool isStarted() const { return started; }

private:
    static const uint8_t NOT_CONNECTED = 0xFF;
    struct RxEdge {
        uint32_t timestamp;
        bool level;
    };

    static const uint8_t RX_QUEUE_SIZE = 128;
    static const uint8_t RX_QUEUE_MASK = RX_QUEUE_SIZE - 1;
    static const uint8_t TX_BIT_COUNT = 34;
    static const uint8_t TX_HALF_BIT_COUNT = TX_BIT_COUNT * 2;
#if defined(ESP8266)
    static const uint32_t HALF_BIT_TICKS = (F_CPU / 16U / 1000000U) * 500U;
#endif

    State state = State::IDLE;
    volatile uint32_t txBuffer = 0;
    volatile uint32_t rxBuffer = 0;
    volatile uint32_t receivedBuffer = 0;
    volatile bool responseReady = false;
    volatile bool txFinished = false;
    volatile bool txTimerActive = false;
    bool rxFrameAvailable = false;
    bool transactionSucceeded = false;
    bool transactionTimedOut = false;
    bool transactionResultAvailable = false;
    bool responseError = false;
    bool rxTransactionError = false;
    ResponseCallback responseCallback = nullptr;
    bool txInverted = false;
    uint32_t deadline = 0;
    volatile uint32_t txFinishedAt = 0;
    uint8_t rxPin = 0;
    uint8_t txPin = NOT_CONNECTED;
    volatile uint8_t txHalfIndex = 0;
    bool started = false;
    volatile uint8_t rxHead = 0;
    volatile uint8_t rxTail = 0;
    volatile bool rxOverflow = false;
    volatile bool rxOverflowDetected = false;
    uint32_t invalidFrames = 0;
    RxEdge rxEdges[RX_QUEUE_SIZE];
    OTManchesterDecoder decoder;
#if defined(ESP32)
    Ticker txTicker;
#endif

    static const uint32_t RESPONSE_WINDOW = 800000UL;

    static AsyncOpenTherm*& IRAM_ATTR activeInstance() {
        static AsyncOpenTherm* instance = nullptr;
        return instance;
    }

    static bool hasOddParity(uint32_t value) {
        bool parity = false;
        while (value != 0U) {
            parity = !parity;
            value &= value - 1U;
        }
        return parity;
    }

    static bool hasEvenParity(uint32_t value) {
        return !hasOddParity(value);
    }

    static bool isMasterRequest(uint32_t message) {
        const uint8_t type = static_cast<uint8_t>((message >> 28U) & 0x07U);
        return type == static_cast<uint8_t>(MessageType::READ_DATA) ||
               type == static_cast<uint8_t>(MessageType::WRITE_DATA);
    }

    bool hasMatchingResponseId(uint32_t response) const {
        const uint8_t requestId =
            static_cast<uint8_t>((txBuffer >> 16U) & 0xFFU);
        const uint8_t responseId =
            static_cast<uint8_t>((response >> 16U) & 0xFFU);
        return requestId == responseId;
    }

    bool isSuccessfulResponse(uint32_t response) const {
        const uint8_t requestType =
            static_cast<uint8_t>((txBuffer >> 28U) & 0x07U);
        const uint8_t responseType =
            static_cast<uint8_t>((response >> 28U) & 0x07U);
        return requestType == static_cast<uint8_t>(MessageType::READ_DATA)
            ? responseType == static_cast<uint8_t>(MessageType::READ_ACK)
            : responseType == static_cast<uint8_t>(MessageType::WRITE_ACK);
    }

    void finishTransaction(State status, uint32_t response) {
        state = status;
        transactionSucceeded = status == State::DONE;
        transactionTimedOut = status == State::TIMEOUT;
        transactionResultAvailable = true;

        const ResponseCallback callback = responseCallback;
        responseCallback = nullptr;
        state = State::IDLE;
        if (callback != nullptr) {
            callback(response, status);
        }
    }

    static bool IRAM_ATTR halfBitLevel(const AsyncOpenTherm* instance,
                                       uint8_t halfIndex) {
        const uint8_t bitIndex = halfIndex / 2U;
        bool bit = true;
        if (bitIndex > 0U && bitIndex < (TX_BIT_COUNT - 1U)) {
            bit = ((instance->txBuffer >>
                    (TX_BIT_COUNT - 2U - bitIndex)) & 1U) != 0U;
        }
        if ((halfIndex & 1U) != 0U) {
            bit = !bit;
        }
        return bit;
    }

    void IRAM_ATTR writeTxLevel(bool logicalLevel) {
        const bool physicalLevel = logicalLevel != txInverted;
#if defined(ESP8266)
        const uint32_t mask = 1UL << txPin;
        if (physicalLevel) {
            GPOS = mask;
        } else {
            GPOC = mask;
        }
#else
        digitalWrite(txPin, physicalLevel ? HIGH : LOW);
#endif
    }

    static bool IRAM_ATTR advanceTransmit(AsyncOpenTherm* instance) {
        const uint8_t next = instance->txHalfIndex + 1U;
        if (next >= TX_HALF_BIT_COUNT) {
            instance->txTimerActive = false;
            instance->txFinishedAt = micros();
            instance->writeTxLevel(true);
            instance->txFinished = true;
            return false;
        }

        instance->txHalfIndex = next;
        instance->writeTxLevel(halfBitLevel(instance, next));
        return true;
    }

#if defined(ESP8266)
    static void IRAM_ATTR transmitISR() {
        AsyncOpenTherm* instance = activeInstance();
        if (instance == nullptr) {
            return;
        }

        if (!advanceTransmit(instance)) {
            timer1_disable();
            timer1_detachInterrupt();
            return;
        }

        timer1_write(HALF_BIT_TICKS);
    }
#elif defined(ESP32)
    static void transmitTickerCallback() {
        AsyncOpenTherm* instance = activeInstance();
        if (instance != nullptr && !advanceTransmit(instance)) {
            instance->txTicker.detach();
        }
    }
#endif

    static void IRAM_ATTR receiveISR() {
        AsyncOpenTherm* instance = activeInstance();
        if (instance == nullptr) {
            return;
        }

        const uint32_t timestamp = micros();
        const bool level = digitalRead(instance->rxPin) != LOW;
        const uint8_t head = instance->rxHead;
        const uint8_t next = (head + 1U) & RX_QUEUE_MASK;
        if (next == instance->rxTail) {
            instance->rxOverflow = true;
            instance->rxOverflowDetected = true;
            return;
        }

        instance->rxEdges[head].timestamp = timestamp;
        instance->rxEdges[head].level = level;
        instance->rxHead = next;
    }

    void decodeReceivedEdges() {
        if (rxOverflow) {
            noInterrupts();
            rxOverflow = false;
            rxTail = rxHead;
            interrupts();
            decoder.reset();
            if (state == State::AWAITING) {
                rxTransactionError = true;
            }
        }

        while (rxTail != rxHead) {
            const uint8_t tail = rxTail;
            const RxEdge edge = rxEdges[tail];
            rxTail = (tail + 1U) & RX_QUEUE_MASK;

            uint32_t frame = 0;
            const OTManchesterDecoder::Result result =
                decoder.feedEdge(edge.timestamp, edge.level, frame);
            if (result == OTManchesterDecoder::Result::FRAME) {
                receivedBuffer = frame;
                rxFrameAvailable = true;
                if (state == State::AWAITING && hasMatchingResponseId(frame) &&
                    static_cast<int32_t>(edge.timestamp - txFinishedAt) >= 0 &&
                    static_cast<int32_t>(deadline - edge.timestamp) >= 0) {
                    rxBuffer = frame;
                    responseError = !isSuccessfulResponse(frame);
                    responseReady = true;
                }
            } else if (result == OTManchesterDecoder::Result::INVALID_FRAME) {
                ++invalidFrames;
            }
        }
    }

    void resetRxQueue() {
        noInterrupts();
        rxHead = 0;
        rxTail = 0;
        rxOverflow = false;
        rxOverflowDetected = false;
        interrupts();
    }
};

#endif
