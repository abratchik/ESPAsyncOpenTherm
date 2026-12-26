/** 
 * ESPAsyncOpenTherm
 * Author: Alex Bratchik (@abratchik)
 * 
 * Low-level OpenTherm API 
 */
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

#if defined(DEBUG_ESP_ASYNC_OPENTHERM) && DEBUG_ESP_ASYNC_OPENTHERM && \
    defined(DEBUG_ESP_PORT)
#define DEBUG_ASYNC_OPENTHERM(format, ...) \
    DEBUG_ESP_PORT.printf("[ESPAsyncOpenTherm] " format "\n", ##__VA_ARGS__)
#else
#define DEBUG_ASYNC_OPENTHERM(...) do { (void)0; } while (0)
#endif

#ifndef IRAM_ATTR
#define IRAM_ATTR
#endif

using namespace OTProtocol;

static const uint8_t OT_NOT_CONNECTED = 0xFF;

class AsyncOpenTherm {
public:

    enum class OTState : uint8_t { IDLE, SENDING, AWAITING, DONE, TIMEOUT, ERROR };

    typedef void (*OTResponseCallback)(OpenThermMessageID id, OTMessageType type, OTState status,
                                        uint16_t data);

    AsyncOpenTherm();
    ~AsyncOpenTherm();

    AsyncOpenTherm(const AsyncOpenTherm&) = delete;
    AsyncOpenTherm& operator=(const AsyncOpenTherm&) = delete;

    // RX/TX connect to the logic-level side of an OpenTherm interface circuit.
    // The OpenTherm bus itself must never connect directly to an ESP GPIO.
    bool init(uint8_t rxPin);

    template <typename T>
    typename std::enable_if<std::is_same<T, bool>::value, bool>::type
    init(uint8_t rxPin, T inverted) {
        return init(rxPin, OT_NOT_CONNECTED, inverted, false);
    }

    bool init(uint8_t rxPin, uint8_t txPin, bool rxInverted = false,
              bool txInverted = false);
    void end();
    bool send(uint32_t request, OTResponseCallback callback = nullptr);
    bool send(OTMessageType type, OpenThermMessageID id,
              uint16_t data, OTResponseCallback = nullptr);
    void run();

    static const char* stateName(OTState status);
    bool isIdle() const;
    bool succeeded() const;
    uint32_t result() const;
    bool timedOut() const;
    OTState getState() const;
    bool takeTransactionResult(bool& success);
    static uint32_t makeMessage(OTMessageType type, OpenThermMessageID id,
                                uint16_t data);
    bool readReceivedFrame(uint32_t& frame);
    bool takeRxOverflow();
    uint32_t invalidFrameCount() const;
    bool isStarted() const;

private:
    static const uint8_t RX_QUEUE_SIZE = 128;
    static const uint8_t RX_QUEUE_MASK = RX_QUEUE_SIZE - 1;
    static const uint8_t TX_BIT_COUNT = 34;
    static const uint8_t TX_HALF_BIT_COUNT = TX_BIT_COUNT * 2;
    static const uint32_t RESPONSE_WINDOW = 800000UL;
#if defined(ESP8266)
    static const uint32_t HALF_BIT_TICKS = (F_CPU / 16U / 1000000U) * 500U;
#endif

    struct RxEdge {
        uint32_t timestamp;
        bool level;
    };

    OTState state = OTState::IDLE;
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
    OTMessageType responseMessageType = OTMessageType::NO_RESPONSE;
    bool rxTransactionError = false;
    OTResponseCallback responseCallback = nullptr;
    bool txInverted = false;
    uint32_t deadline = 0;
    volatile uint32_t txFinishedAt = 0;
    uint8_t rxPin = 0;
    uint8_t txPin = OT_NOT_CONNECTED;
    volatile uint8_t txHalfIndex = 0;
    bool initialized = false;
    volatile uint8_t rxHead = 0;
    volatile uint8_t rxTail = 0;
    volatile bool rxOverflow = false;         // internal overflow flag
    volatile bool rxOverflowDetected = false; // sticky overflow flag for reporting
    uint32_t invalidFrames = 0;
    RxEdge rxEdges[RX_QUEUE_SIZE];
    OTManchesterDecoder decoder;
#if defined(ESP32)
    Ticker txTicker;
#endif

    static AsyncOpenTherm*& IRAM_ATTR activeInstance();
    static bool hasOddParity(uint32_t value);
    static bool hasEvenParity(uint32_t value);
    static bool isMasterRequest(uint32_t message);
    bool hasMatchingResponseId(uint32_t response) const;
    bool isSuccessfulResponse(OTMessageType responseType) const;
    void finishTransaction(OTState status, uint32_t response, bool hasResponse);
    static bool IRAM_ATTR halfBitLevel(const AsyncOpenTherm* instance,
                                       uint8_t halfIndex);
    void IRAM_ATTR writeTxLevel(bool logicalLevel);
    static bool IRAM_ATTR advanceTransmit(AsyncOpenTherm* instance);
#if defined(ESP8266)
    static void IRAM_ATTR transmitISR();
#elif defined(ESP32)
    static void transmitTickerCallback();
#endif
    static void IRAM_ATTR receiveISR();
    void decodeReceivedEdges();
    void resetRxQueue();
};

#endif
