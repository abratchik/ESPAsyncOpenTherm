#include "OTApplication.h"

OTApplication* OTApplication::_activeApplication = nullptr;

bool OTApplication::begin(uint8_t rxPin, uint8_t txPin, bool rxInverted, bool txInverted) {
    if (!_ot.init(rxPin, txPin, rxInverted, txInverted)) {
        return false;
    }

    _activeApplication = this;
    _connected = false;
    _slaveStatus = 0;
    _heartbeatQueued = false;
    _commandInFlight = false;
    _queuedCommandCount = 0;
    _lastHeartbeatAt = millis() - HEARTBEAT_INTERVAL_MS;
    _lastTransactionCompletedAt = millis() - COMMAND_IDLE_GAP_MS;
    return true;
}

void OTApplication::end() {
    // ...
    _ot.end();

    if (_activeApplication == this) {
        _activeApplication = nullptr;
    }
    _connected = false;
    _slaveStatus = 0;
    _heartbeatQueued = false;
    _commandInFlight = false;
    _queuedCommandCount = 0;
}

void OTApplication::run() {
    _ot.run();

    const uint32_t now = millis();
    if (_ot.isStarted() && !_heartbeatQueued &&
        static_cast<uint32_t>(now - _lastHeartbeatAt) >= HEARTBEAT_INTERVAL_MS) {
        const uint16_t payload = static_cast<uint16_t>(_masterStatus) << 8U;
        if (enqueueCommand(OpenThermMessageID::Status, false, payload,
                           nullptr, 0, true)) {
            _lastHeartbeatAt = now;
        }
    }

    dispatchNextCommand(now);
}

bool OTApplication::enqueueCommand(OpenThermMessageID id, bool isWrite,
                                   uint16_t payload, OTDoneCallback callback,
                                   uint8_t retries, bool heartbeat) {
    if (_queuedCommandCount >= COMMAND_QUEUE_CAPACITY) {
        return false;
    }

    OTMessage message;
    bool found = false;
    const size_t messageCount = sizeof(OT_MESSAGES) / sizeof(OT_MESSAGES[0]);
    for (size_t i = 0; i < messageCount; ++i) {
        memcpy_P(&message, &OT_MESSAGES[i], sizeof(message));
        if (message.id == id) {
            found = true;
            break;
        }
    }
    if (!found || (isWrite && message.access == RO) ||
        (!isWrite && message.access == WO)) {
        return false;
    }

    QueuedCommand command = {
        id, isWrite, payload,
        getPriority(message.funcgrp, message.access),
        callback, retries, heartbeat
    };
    uint8_t insertAt = _commandInFlight ? 1 : 0;
    while (insertAt < _queuedCommandCount &&
           _commandQueue[insertAt].priority <= command.priority) {
        ++insertAt;
    }
    for (uint8_t i = _queuedCommandCount; i > insertAt; --i) {
        _commandQueue[i] = _commandQueue[i - 1];
    }
    _commandQueue[insertAt] = command;
    ++_queuedCommandCount;
    if (heartbeat) {
        _heartbeatQueued = true;
    }
    return true;
}

void OTApplication::dispatchNextCommand(uint32_t now) {
    if (_commandInFlight || _queuedCommandCount == 0 || !_ot.isStarted() ||
        !_ot.isIdle() ||
        static_cast<uint32_t>(now - _lastTransactionCompletedAt) <
            COMMAND_IDLE_GAP_MS) {
        return;
    }

    QueuedCommand& command = _commandQueue[0];
    const OTMessageType type = command.isWrite
        ? OTMessageType::WRITE_DATA
        : OTMessageType::READ_DATA;
    _commandInFlight = true;
    if (!_ot.send(type, command.id, command.payload, onCommandResponse)) {
        _commandInFlight = false;
        completeFrontCommand(command.id, OTMessageType::NO_RESPONSE,
                             AsyncOpenTherm::OTState::ERROR, 0);
    }
}

void OTApplication::handleCommandResponse(OpenThermMessageID id,
                                          OTMessageType type,
                                          AsyncOpenTherm::OTState status,
                                          uint16_t data) {
    if (!_commandInFlight || _queuedCommandCount == 0) {
        return;
    }

    QueuedCommand& command = _commandQueue[0];
    const bool success =
        status == AsyncOpenTherm::OTState::DONE &&
        id == command.id &&
        type == (command.isWrite ? OTMessageType::WRITE_ACK
                                 : OTMessageType::READ_ACK);

    if (!success && command.retriesRemaining > 0) {
        --command.retriesRemaining;
        _commandInFlight = false;
        _lastTransactionCompletedAt = millis();
        return;
    }

    completeFrontCommand(id, type, status, data);
}

void OTApplication::completeFrontCommand(OpenThermMessageID id,
                                         OTMessageType type,
                                         AsyncOpenTherm::OTState status,
                                         uint16_t data) {
    QueuedCommand command = _commandQueue[0];
    for (uint8_t i = 1; i < _queuedCommandCount; ++i) {
        _commandQueue[i - 1] = _commandQueue[i];
    }
    --_queuedCommandCount;

    _commandInFlight = false;
    _lastTransactionCompletedAt = millis();
    if (command.heartbeat) {
        _heartbeatQueued = false;
        _connected =
            id == OpenThermMessageID::Status &&
            type == OTMessageType::READ_ACK &&
            status == AsyncOpenTherm::OTState::DONE;
        if (_connected) {
            _slaveStatus = static_cast<uint8_t>(data);
        }
    }

    if (command.callback) {
        const bool success =
            status == AsyncOpenTherm::OTState::DONE &&
            id == command.id &&
            type == (command.isWrite ? OTMessageType::WRITE_ACK
                                     : OTMessageType::READ_ACK);
        command.callback(success, id, data, status);
    }
}

uint8_t OTApplication::getPriority(OTFuncGroup group,
                                          OTReadWrite access) {
    switch (group) {
        case OTF_CONFIG:
            return access == RO ? 2 : 0;
        case OTF_SENSORS:
            return 1;    
        case OTF_DIAG:
            return 3;
        case OTF_INFO:
            return 4;
        case OTF_STATS:
            return 5;
        default:
            return 6;
    }
}

void OTApplication::onCommandResponse(OpenThermMessageID id,
                                      OTMessageType type,
                                      AsyncOpenTherm::OTState status,
                                      uint16_t data) {
    OTApplication* const application = _activeApplication;
    if (application == nullptr) {
        return;
    }

    application->handleCommandResponse(id, type, status, data);
}

bool OTApplication::submit(OpenThermMessageID id, bool isWrite, uint16_t payload,
                           OTDoneCallback cb, uint8_t retries) {
    if (!_ot.isStarted()) {
        return false;
    }
    return enqueueCommand(id, isWrite, payload, cb, retries, false);
}