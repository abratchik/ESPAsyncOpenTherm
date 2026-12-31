#include "OTApplication.h"

OTApplication* OTApplication::_activeApplication = nullptr;

bool OTApplication::begin(uint8_t rxPin, uint8_t txPin, bool rxInverted,
                          bool txInverted, OTDoneCallback responseCallback) {
    if (!_ot.init(rxPin, txPin, rxInverted, txInverted)) {
        return false;
    }

    _activeApplication = this;
    _responseCallback = responseCallback;
    _connected = false;
    _slaveStatus = 0;
    _heartbeatQueued = false;
    _commandInFlight = false;
    _queuedCommandCount = 0;
    // _lastHeartbeatAt = millis() - _heartbeat_interval_ms;
    _lastTransactionCompletedAt = millis() - _command_idle_gap_ms;

    return true;
}

void OTApplication::end() {
    reset();

    _ot.end();

    if (_activeApplication == this) {
        _activeApplication = nullptr;
    }
    _connected = false;
    _slaveStatus = 0;
    _responseCallback = nullptr;
    _heartbeatQueued = false;
    _commandInFlight = false;
    _queuedCommandCount = 0;
}

void OTApplication::run() {
    _ot.run();

    const uint32_t now = millis();
    // if (_ot.isStarted() && !_heartbeatQueued &&
    //     static_cast<uint32_t>(now - _lastHeartbeatAt) >= _heartbeat_interval_ms) {
    //     const uint16_t payload = static_cast<uint16_t>(_masterStatus) << 8U;
    //     if (enqueueCommand(OpenThermMessageID::Status, payload,
    //                        nullptr, 0, true)) {
    //         _lastHeartbeatAt = now;
    //     }
    // }

    dispatchNextCommand(now);
}

bool OTApplication::enqueueCommand(OpenThermMessageID id,
                                   uint16_t payload, OTDoneCallback callback,
                                   uint8_t retries, bool heartbeat,
                                   bool forceRead) {
    if (_queuedCommandCount >= COMMAND_QUEUE_CAPACITY) {
        return false;
    }
    
    // 
    const uint8_t first = _commandInFlight ? 1 : 0;

    for (uint8_t i = first; i < _queuedCommandCount; ++i) {
        if (_commandQueue[i].id == id) {
            return false;
        }
    }

    OTMessage message;
    const uint8_t messageIndex = getMessageIDIndex(id, &message);
    if (messageIndex >= OT_MESSAGES_SIZE ||
        (forceRead && !(message.access & RO))) {
        return false;
    }
    const bool isWrite = !forceRead && (message.access & WO);

    QueuedCommand command = {
        id, isWrite, payload,
        getPriority(message.funcgrp, message.access),
        callback, retries, heartbeat
    };

    uint8_t insertAt = first;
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
            _command_idle_gap_ms) {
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
    const bool success = status == AsyncOpenTherm::OTState::DONE &&
                         id == command.id;
    const bool unsupported =
        status == AsyncOpenTherm::OTState::ERROR &&
        type == OTMessageType::UNKNOWN_DATA_ID;

    if (!unsupported && !success && command.retriesRemaining > 0) {
        --command.retriesRemaining;
        _commandInFlight = false;
        _lastTransactionCompletedAt = millis();
        return;
    }

    if (unsupported) {
        setIDSupport(id, OTIDSupportStatus::OTSST_UNSUPPORTED);
    }
    else {
        if (getIDSupport(id) != OTIDSupportStatus::OTSST_UNSUPPORTED) {
            setIDSupport(id, OTIDSupportStatus::OTSST_SUPPORTED);
        }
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
    
    bool success = (status == AsyncOpenTherm::OTState::DONE && id == command.id);

    if (success && _responseCallback) {
        _responseCallback(true, id, data, status);
    }

    if (command.callback)
        command.callback(success, id, data, status);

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
        case OTF_STATS:
            return 4;
        default:
            return 5;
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

bool OTApplication::submit(OpenThermMessageID id, uint16_t payload,
                           OTDoneCallback cb, uint8_t retries) {
    return submitCommand(id, payload, cb, retries, false);
}

bool OTApplication::submitRead(OpenThermMessageID id, OTDoneCallback cb,
                               uint8_t retries) {
    return submitCommand(id, 0, cb, retries, true);
}

bool OTApplication::submitCommand(OpenThermMessageID id, uint16_t payload,
                                  OTDoneCallback cb, uint8_t retries,
                                  bool forceRead) {
    if (!_ot.isStarted()) {
        return false;
    }

    const OTIDSupportStatus idStatus = getIDSupport(id);
    switch(idStatus) {
        case OTIDSupportStatus::OTSST_UNSUPPORTED:
        case OTIDSupportStatus::OTSST_PROBING:
            return false;
        case OTIDSupportStatus::OTSST_PROBE_PENDING:
            break;
        case OTIDSupportStatus::OTSST_SUPPORTED:
            break;
    }

    if (!enqueueCommand(id, payload, cb, retries, id == OpenThermMessageID::Status, forceRead)) {
        return false;
    }
    if (idStatus == OTIDSupportStatus::OTSST_PROBE_PENDING) {
        setIDSupport(id, OTIDSupportStatus::OTSST_PROBING);
    }
    return true;
}

void OTApplication::setIDSupport(OpenThermMessageID id, OTIDSupportStatus status) {
    uint8_t rawId = static_cast<uint8_t>(id);
    uint8_t st = static_cast<uint8_t>(status) & 3;
    const uint8_t s = (rawId & 3) * 2;
    _idState[rawId >> 2] = (_idState[rawId >> 2] & ~(3 << s)) | (st << s);
}

OTIDSupportStatus OTApplication::getIDSupport(OpenThermMessageID id) {
    uint8_t rawId = static_cast<uint8_t>(id);

    uint8_t rawStatus = (_idState[rawId >> 2] >> ((rawId & 3) * 2)) & 3;

    return static_cast<OTIDSupportStatus>(rawStatus);
}