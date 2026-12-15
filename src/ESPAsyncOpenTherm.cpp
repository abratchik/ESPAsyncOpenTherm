#include "ESPAsyncOpenTherm.h"

const uint32_t AsyncOpenTherm::RESPONSE_WINDOW;
#if defined(ESP8266)
const uint32_t AsyncOpenTherm::HALF_BIT_TICKS;
#endif

AsyncOpenTherm::AsyncOpenTherm() = default;

AsyncOpenTherm::~AsyncOpenTherm() {
    end();
}

bool AsyncOpenTherm::init(uint8_t rxPin) {
    return init(rxPin, NOT_CONNECTED, false, false);
}

bool AsyncOpenTherm::init(uint8_t rxPin, uint8_t txPin, bool rxInverted,
                          bool txInverted) {
    if (initialized || (activeInstance() != nullptr && activeInstance() != this)) {
        DEBUG_ASYNC_OPENTHERM("init rejected: another instance is active");
        return false;
    }
    if (rxPin > 15U ||
        (txPin != NOT_CONNECTED && (txPin > 15U || txPin == rxPin))) {
        DEBUG_ASYNC_OPENTHERM("init rejected: invalid RX/TX pins (%u, %u)",
                              rxPin, txPin);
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
    initialized = true;
    attachInterrupt(digitalPinToInterrupt(rxPin), receiveISR, CHANGE);
    if (txPin == NOT_CONNECTED) {
        DEBUG_ASYNC_OPENTHERM("initialized RX pin %u (receive-only)", rxPin);
    } else {
        DEBUG_ASYNC_OPENTHERM("initialized RX pin %u, TX pin %u", rxPin, txPin);
    }
    return true;
}

void AsyncOpenTherm::end() {
    if (!initialized) {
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
    initialized = false;
    state = OTState::IDLE;
    txFinished = false;
    resetRxQueue();
    decoder.reset();
    DEBUG_ASYNC_OPENTHERM("stopped");
}

bool AsyncOpenTherm::send(OTMessageType type, OpenThermMessageID id,
                          uint16_t data, OTResponseCallback callback) {

    uint32_t request = AsyncOpenTherm::makeMessage(type, id, data);
    if (!send(request, callback)) {
        DEBUG_ASYNC_OPENTHERM("OT request failed");
        return false;
    }            
    return true;
}

bool AsyncOpenTherm::send(uint32_t request, OTResponseCallback callback) {
    if (!initialized || txPin == NOT_CONNECTED || state != OTState::IDLE ||
        !hasEvenParity(request) || !isMasterRequest(request)) {
        DEBUG_ASYNC_OPENTHERM(
            "send rejected: initialized=%u TX=%u state=%u parity=%u requestType=%u",
            initialized, txPin != NOT_CONNECTED, static_cast<unsigned>(state),
            hasEvenParity(request),
            static_cast<unsigned>((request >> 28U) & 0x07U));
        return false;
    }

    noInterrupts();
    txBuffer = request;
    responseReady = false;
    transactionSucceeded = false;
    transactionTimedOut = false;
    transactionResultAvailable = false;
    responseCallback = callback;
    responseMessageType = OTMessageType::NO_RESPONSE;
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
    state = OTState::SENDING;
    interrupts();

    DEBUG_ASYNC_OPENTHERM("sending request 0x%08lx",
                          static_cast<unsigned long>(request));
    writeTxLevel(halfBitLevel(this, 0));
#if defined(ESP8266)
    timer1_attachInterrupt(transmitISR);
    timer1_enable(TIM_DIV16, TIM_EDGE, TIM_SINGLE);
    timer1_write(HALF_BIT_TICKS);
#elif defined(ESP32)
    txTicker.attach_us(500, transmitTickerCallback);
#else
    txTimerActive = false;
    state = OTState::IDLE;
    DEBUG_ASYNC_OPENTHERM("send failed: no supported TX timer on this platform");
    return false;
#endif
    return true;
}

void AsyncOpenTherm::run() {
    if (state == OTState::SENDING && txFinished) {
        state = OTState::AWAITING;
        deadline = txFinishedAt + RESPONSE_WINDOW;
    }

    decodeReceivedEdges();

    switch (state) {
        case OTState::AWAITING:
            if (responseReady) {
                finishTransaction(isSuccessfulResponse(responseMessageType)
                                      ? OTState::DONE
                                      : OTState::ERROR,
                                  static_cast<uint32_t>(rxBuffer), true);
            } else if (rxTransactionError) {
                finishTransaction(OTState::ERROR, 0, false);
            } else if ((int32_t)(micros() - deadline) >= 0) {
                finishTransaction(OTState::TIMEOUT, 0, false);
            }
            break;

        case OTState::DONE:
        case OTState::TIMEOUT:
            state = OTState::IDLE;
            break;

        default:
            break;
    }
}

const char* AsyncOpenTherm::stateName(OTState status) {
    switch (status) {
        case OTState::DONE:
            return "DONE";
        case OTState::TIMEOUT:
            return "TIMEOUT";
        case OTState::ERROR:
            return "ERROR";
        default:
            return "UNKNOWN";
    }
}

bool AsyncOpenTherm::isIdle() const {
    return state == OTState::IDLE;
}

bool AsyncOpenTherm::succeeded() const {
    return transactionSucceeded;
}

uint32_t AsyncOpenTherm::result() const {
    return static_cast<uint32_t>(rxBuffer);
}

bool AsyncOpenTherm::timedOut() const {
    return transactionTimedOut;
}

OTState AsyncOpenTherm::getState() const {
    return state;
}

bool AsyncOpenTherm::takeTransactionResult(bool& success) {
    if (!transactionResultAvailable) {
        return false;
    }

    success = transactionSucceeded;
    transactionResultAvailable = false;
    return true;
}

uint32_t AsyncOpenTherm::makeMessage(OTMessageType type, OpenThermMessageID id,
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

bool AsyncOpenTherm::readReceivedFrame(uint32_t& frame) {
    if (!rxFrameAvailable) {
        return false;
    }

    frame = static_cast<uint32_t>(receivedBuffer);
    rxFrameAvailable = false;
    DEBUG_ASYNC_OPENTHERM("received frame 0x%08lx",
                          static_cast<unsigned long>(frame));
    return true;
}

bool AsyncOpenTherm::takeRxOverflow() {
    noInterrupts();
    const bool overflowed = rxOverflowDetected;
    rxOverflowDetected = false;
    interrupts();
    return overflowed;
}

uint32_t AsyncOpenTherm::invalidFrameCount() const {
    return invalidFrames;
}

bool AsyncOpenTherm::isStarted() const {
    return initialized;
}

AsyncOpenTherm*& IRAM_ATTR AsyncOpenTherm::activeInstance() {
    static AsyncOpenTherm* instance = nullptr;
    return instance;
}

bool AsyncOpenTherm::hasOddParity(uint32_t value) {
    bool parity = false;
    while (value != 0U) {
        parity = !parity;
        value &= value - 1U;
    }
    return parity;
}

bool AsyncOpenTherm::hasEvenParity(uint32_t value) {
    return !hasOddParity(value);
}

bool AsyncOpenTherm::isMasterRequest(uint32_t message) {
    const uint8_t type = static_cast<uint8_t>((message >> 28U) & 0x07U);
    return type == static_cast<uint8_t>(OTMessageType::READ_DATA) ||
           type == static_cast<uint8_t>(OTMessageType::WRITE_DATA);
}

bool AsyncOpenTherm::hasMatchingResponseId(uint32_t response) const {
    const uint8_t requestId =
        static_cast<uint8_t>((txBuffer >> 16U) & 0xFFU);
    const uint8_t responseId =
        static_cast<uint8_t>((response >> 16U) & 0xFFU);
    return requestId == responseId;
}

bool AsyncOpenTherm::isSuccessfulResponse(OTMessageType responseType) const {
    const uint8_t requestType =
        static_cast<uint8_t>((txBuffer >> 28U) & 0x07U);
    return requestType == static_cast<uint8_t>(OTMessageType::READ_DATA)
        ? responseType == OTMessageType::READ_ACK
        : responseType == OTMessageType::WRITE_ACK;
}

void AsyncOpenTherm::finishTransaction(OTState status, uint32_t response,
                                       bool hasResponse) {
    state = status;
    transactionSucceeded = status == OTState::DONE;
    transactionTimedOut = status == OTState::TIMEOUT;
    transactionResultAvailable = true;
    const OpenThermMessageID responseId = hasResponse
        ? static_cast<OpenThermMessageID>((response >> 16U) & 0xFFU)
        : static_cast<OpenThermMessageID>((txBuffer >> 16U) & 0xFFU);
    const OTMessageType responseType = hasResponse
        ? static_cast<OTMessageType>((response >> 28U) & 0x07U)
        : OTMessageType::NO_RESPONSE;
    const uint16_t responseData = hasResponse
        ? static_cast<uint16_t>(response & 0xFFFFU)
        : 0U;
    DEBUG_ASYNC_OPENTHERM("transaction %s, id=%u type=%u data=0x%04x",
                          stateName(status),
                          static_cast<unsigned>(responseId),
                          static_cast<unsigned>(responseType),
                          responseData);

    const OTResponseCallback callback = responseCallback;
    responseCallback = nullptr;
    state = OTState::IDLE;
    if (callback != nullptr) {
        callback(responseId, responseType, status, responseData );
    }
}

bool IRAM_ATTR AsyncOpenTherm::halfBitLevel(const AsyncOpenTherm* instance,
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

void IRAM_ATTR AsyncOpenTherm::writeTxLevel(bool logicalLevel) {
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

bool IRAM_ATTR AsyncOpenTherm::advanceTransmit(AsyncOpenTherm* instance) {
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
void IRAM_ATTR AsyncOpenTherm::transmitISR() {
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
void AsyncOpenTherm::transmitTickerCallback() {
    AsyncOpenTherm* instance = activeInstance();
    if (instance != nullptr && !advanceTransmit(instance)) {
        instance->txTicker.detach();
    }
}
#endif

void IRAM_ATTR AsyncOpenTherm::receiveISR() {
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

void AsyncOpenTherm::decodeReceivedEdges() {
    if (rxOverflow) {
        noInterrupts();
        rxOverflow = false;
        rxTail = rxHead;
        interrupts();
        decoder.reset();
        if (state == OTState::AWAITING) {
            rxTransactionError = true;
        }
        DEBUG_ASYNC_OPENTHERM("RX edge queue overflow; decoder reset");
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
            if (state == OTState::AWAITING && hasMatchingResponseId(frame) &&
                static_cast<int32_t>(edge.timestamp - txFinishedAt) >= 0 &&
                static_cast<int32_t>(deadline - edge.timestamp) >= 0) {
                rxBuffer = frame;
                responseMessageType =
                    static_cast<OTMessageType>((frame >> 28U) & 0x07U);
                responseReady = true;
            }
        } else if (result == OTManchesterDecoder::Result::INVALID_FRAME) {
            ++invalidFrames;
            DEBUG_ASYNC_OPENTHERM("discarded frame with invalid parity");
        }
    }
}

void AsyncOpenTherm::resetRxQueue() {
    noInterrupts();
    rxHead = 0;
    rxTail = 0;
    rxOverflow = false;
    rxOverflowDetected = false;
    interrupts();
}
