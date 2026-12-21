#include "OTApplication.h"

OTApplication* OTApplication::_activeApplication = nullptr;

bool OTApplication::begin(uint8_t rxPin, uint8_t txPin, bool rxInverted, bool txInverted) {
    if (!_ot.init(rxPin, txPin, rxInverted, txInverted)) {
        return false;
    }

    _activeApplication = this;
    _connected = false;
    _slaveStatus = 0;
    _heartbeatInFlight = false;
    _lastHeartbeatAt = millis() - HEARTBEAT_INTERVAL_MS;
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
    _heartbeatInFlight = false;
}

void OTApplication::run() {
    _ot.run();

    const uint32_t now = millis();
    if (_ot.isStarted() && !_heartbeatInFlight && _ot.isIdle() &&
        static_cast<uint32_t>(now - _lastHeartbeatAt) >= HEARTBEAT_INTERVAL_MS) {
        _lastHeartbeatAt = now;
        _heartbeatInFlight =
            _ot.send(OTMessageType::READ_DATA, OpenThermMessageID::Status, 
                (static_cast<uint16_t>(_masterStatus) << 8),
                onHeartbeatResponse);
    }
}

void OTApplication::onHeartbeatResponse(OpenThermMessageID id,
                                        OTMessageType type,
                                        AsyncOpenTherm::OTState status,
                                        uint16_t data) {
    OTApplication* const application = _activeApplication;
    if (application == nullptr || !application->_heartbeatInFlight) {
        return;
    }

    application->_heartbeatInFlight = false;
    application->_connected =
        id == OpenThermMessageID::Status &&
        type == OTMessageType::READ_ACK &&
        status == AsyncOpenTherm::OTState::DONE;
    if (application->_connected) {
        application->_slaveStatus = static_cast<uint8_t>(data);
    }
}

bool OTApplication::submit(OpenThermMessageID id, bool isWrite, uint16_t payload,
                           OTDoneCallback cb, uint8_t retries) {
    (void)id;
    (void)isWrite;
    (void)payload;
    (void)cb;
    (void)retries;
    return false;

}