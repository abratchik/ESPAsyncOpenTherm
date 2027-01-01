#include "OTDiscovery.h"

#define OTDST_MASK_DWH_PRESENT      (0x1u << 8)
#define OTDST_MASK_COOLING          (0x1u << 10)
#define OTDST_MASK_LOW_OFF_PUMP     (0x1u << 12)
#define OTDST_MASK_CH2_PRESENT      (0x1u << 13)

void OTDiscovery::begin(OTApplication* app,
                        OTParamChangedCallback paramChangedCallback) {
    reset();
    this->app = app;
    _paramChangedCallback = paramChangedCallback;

    app->submit(OpenThermMessageID::OpenThermVersionSlave/* ID 125 */, 0,
    [this](bool ok, OpenThermMessageID id, uint16_t data, AsyncOpenTherm::OTState status) {
        if(ok) {
            _verSlave = static_cast<uint16_t>(OTProtocol::fromF8_8(data) * 100.0f + 0.5f) / 100.0f;
            DEBUG_OT_DISCOVERY("Slave OpenTherm version is %.2f", _verSlave);
        }
        else {
            DEBUG_OT_DISCOVERY("Slave doesn't return the version of OT");
        }
    });


    app->submit(OpenThermMessageID::SlaveVersion/* ID 127 */, 0,
    [this](bool ok, OpenThermMessageID id, uint16_t data, AsyncOpenTherm::OTState status) {
        if(ok) {
            _productTypeSlave = static_cast<uint8_t>((data & 0xFF00) >> 8);
            _productVerSlave = static_cast<uint8_t>(data & 0x00FF);
            DEBUG_OT_DISCOVERY("Slave type %d, version %d", _productTypeSlave, _productVerSlave);
        }
        else {
            DEBUG_OT_DISCOVERY("Slave doesn't return the product version and type");
        }
    });

    if (app->submit(
    OpenThermMessageID::SConfigSMemberIDcode,
    0,
    [this](bool ok, OpenThermMessageID id, uint16_t data, AsyncOpenTherm::OTState status) {

        if (ok) {
            storeParam(id, data, FLAG8_U8);
            setAppGroupStatus(OTAPP_DWH, data & OTDST_MASK_DWH_PRESENT? OTSST_SUPPORTED : OTSST_UNSUPPORTED);
            setAppGroupStatus(OTAPP_COOL, data & OTDST_MASK_COOLING? OTSST_SUPPORTED : OTSST_UNSUPPORTED);
            setAppGroupStatus(OTAPP_PUMP, data & OTDST_MASK_LOW_OFF_PUMP? OTSST_SUPPORTED : OTSST_UNSUPPORTED);
            setAppGroupStatus(OTAPP_CH2, data & OTDST_MASK_CH2_PRESENT? OTSST_SUPPORTED : OTSST_UNSUPPORTED);
            _slaveID = static_cast<uint8_t>(data & 0x00FF);
            DEBUG_OT_DISCOVERY("DWH %s, Cooling %s, Pump ctrl %s, CH2 %s, Slave Member ID %d",
                (getAppGroupStatus(OTAPP_DWH) == OTSST_SUPPORTED? "present":"absent"),
                (getAppGroupStatus(OTAPP_COOL) == OTSST_SUPPORTED? "present":"absent"),
                (getAppGroupStatus(OTAPP_PUMP) == OTSST_SUPPORTED? "present":"absent"),
                (getAppGroupStatus(OTAPP_CH2) == OTSST_SUPPORTED? "present":"absent"),
                _slaveID
            );
        }
        else {
            DEBUG_OT_DISCOVERY("SConfigSMemberIDcode(ID=3) is not supported");
        }
        completeGroupProbe(0x01);
    },
    1)) {
        _pendingGroupProbes |= 0x01;
    }

    if (app->submit(OpenThermMessageID::SConfigSMemberIDCodeVentilationHeatRecovery /* ID 74 */, 0,
    [this](bool ok, OpenThermMessageID id, uint16_t data, AsyncOpenTherm::OTState status) {
        if (ok) {
            storeParam(id, data, FLAG8_U8);
        }
        setAppGroupStatus(OTAPP_VENT, ok?OTSST_SUPPORTED:OTSST_UNSUPPORTED);
        DEBUG_OT_DISCOVERY("Ventilation control %s", ok?"supported":"not supported");
        completeGroupProbe(0x02);
    })) {
        _pendingGroupProbes |= 0x02;
    }

    if (app->submit(OpenThermMessageID::SConfigSMemberIDcodeSolarStorage /* ID 103 */, 0,
    [this](bool ok, OpenThermMessageID id, uint16_t data, AsyncOpenTherm::OTState status) {
        if (ok) {
            storeParam(id, data, FLAG8_U8);
        }
        setAppGroupStatus(OTAPP_SOLAR, ok?OTSST_SUPPORTED:OTSST_UNSUPPORTED);
        DEBUG_OT_DISCOVERY("Solar storage %s", ok?"supported":"not supported");
        completeGroupProbe(0x04);
    })) {
        _pendingGroupProbes |= 0x04;
    }

}

void OTDiscovery::end() {
    reset();
}

void OTDiscovery::run() {

    if (_status != OTDS_DONE && _pendingGroupProbes == 0) {
        if(_status == OTDS_PENDING)
            _status = OTDS_RUNNING;
        discoverNextParam();
    }
    if (_status == OTDS_DONE && _refreshRequested) {
        processPendingRefreshes();
    }
}

void OTDiscovery::refreshFuncGroup(OTFuncGroup grp) {
    if (app == nullptr) {
        return;
    }

    OTMessage message;
    for (uint8_t cacheIndex = 0; cacheIndex < _cachedParamCount;
         ++cacheIndex) {
        const uint8_t messageIndex = _cachedParamIndexes[cacheIndex];
        memcpy_P(&message, &OT_MESSAGES[messageIndex], sizeof(message));
        if (message.funcgrp != grp || !isReadableParam(message) ) {
            continue;
        }

        _refreshPending[messageIndex >> 3] |= 1u << (messageIndex & 7);
        _refreshRequested = true;
    }
}

bool OTDiscovery::refreshParam(OpenThermMessageID id) {
    if (app == nullptr) {
        return false;
    }

    OTMessage message;
    const uint8_t messageIndex = getMessageIDIndex(id, &message);
    if (messageIndex >= OT_MESSAGES_SIZE || !isReadableParam(message)) {
        return false;
    }

    const uint8_t cacheIndex = getCachedParamIndex(messageIndex);
    if (cacheIndex >= _cachedParamCount ||
        _cachedParamIndexes[cacheIndex] != messageIndex) {
        return false;
    }

    _refreshPending[messageIndex >> 3] |= 1u << (messageIndex & 7);
    _refreshRequested = true;
    return true;
}

void OTDiscovery::processPendingRefreshes() {
    if (app == nullptr || !_refreshRequested) {
        return;
    }

    OTMessage message;
    for (uint8_t cacheIndex = 0; cacheIndex < _cachedParamCount;
         ++cacheIndex) {
        const uint8_t messageIndex = _cachedParamIndexes[cacheIndex];
        const uint8_t mask = 1u << (messageIndex & 7);
        uint8_t& pendingByte = _refreshPending[messageIndex >> 3];
        if (!(pendingByte & mask)) {
            continue;
        }

        memcpy_P(&message, &OT_MESSAGES[messageIndex], sizeof(message));
        if (!isReadableParam(message)) {
            pendingByte &= static_cast<uint8_t>(~mask);
            continue;
        }

        const OTEntryType type = message.type;
        if (!app->submitRead(message.id,
                [this, type](bool ok, OpenThermMessageID responseId,
                             uint16_t data, AsyncOpenTherm::OTState status) {
                    if (ok) {
                        storeParam(responseId, data, type);
                    }
                })) {
            return;
        }

        pendingByte &= static_cast<uint8_t>(~mask);
    }

    _refreshRequested = false;
}

bool OTDiscovery::getParam(OpenThermMessageID id,
                                 uint16_t& value) const {
    OTMessage message;
    const uint8_t messageIndex = getMessageIDIndex(id, &message);
    if (messageIndex >= OT_MESSAGES_SIZE ) {
        return false;
    }
    const uint8_t index = getCachedParamIndex(messageIndex);
    if (index >= _cachedParamCount ||
        _cachedParamIndexes[index] != messageIndex) {
        return false;
    }
    value = _cachedParamValues[index];
    return true;
}

bool OTDiscovery::getParamAt(size_t index, OpenThermMessageID& id, uint16_t& value) const {
    if (index >= _cachedParamCount) return false;
    const uint8_t messageIndex = _cachedParamIndexes[index];
    id    = static_cast<OpenThermMessageID>(messageIndex);
    value = _cachedParamValues[index];
    return true;
}

void OTDiscovery::completeGroupProbe(uint8_t probe) {
    _pendingGroupProbes &= static_cast<uint8_t>(~probe);
}

bool OTDiscovery::setParam(OpenThermMessageID id, uint16_t value) {
    if (app == nullptr) {
        return false;
    }

    OTMessage message;
    const uint8_t messageIndex = getMessageIDIndex(id, &message);
    if (messageIndex >= OT_MESSAGES_SIZE ) {
        return false;
    }
    if (message.access != WO && message.access != RW) {
        return false;
    }

    OTEntryType type = message.type;
    if (!app->submit(id, value,
        [this, type](bool ok, OpenThermMessageID responseId, uint16_t data,
                AsyncOpenTherm::OTState status) {
                    if(ok) {
                        storeParam(responseId, data, type);
                    }
                }
            )) {
        return false;
    }

    return true;
}

uint8_t OTDiscovery::getCachedParamIndex(uint8_t messageIndex) const {
    uint8_t low = 0;
    uint8_t high = _cachedParamCount;
    while (low < high) {
        const uint8_t middle = low + (high - low) / 2;
        if (_cachedParamIndexes[middle] < messageIndex) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    return low;
}

void OTDiscovery::storeParam(OpenThermMessageID id, uint16_t value,
                                   OTEntryType type) {
    OTMessage message;
    const uint8_t messageIndex = getMessageIDIndex(id, &message);
    if (messageIndex >= OT_MESSAGES_SIZE ) {
        return;
    }
    storeParam(messageIndex, id, value, type);
}

void OTDiscovery::storeParam(uint8_t messageIndex, OpenThermMessageID id,
                                   uint16_t value, OTEntryType type) {
    const uint8_t index = getCachedParamIndex(messageIndex);
    const bool alreadyStored = index < _cachedParamCount &&
        _cachedParamIndexes[index] == messageIndex;
    const uint16_t oldValue = alreadyStored ? _cachedParamValues[index] : 0;
    if (!alreadyStored) {
        if (_cachedParamCount >= OT_MESSAGES_SIZE) {
            return;
        }
        for (uint8_t i = _cachedParamCount; i > index; --i) {
            _cachedParamIndexes[i] = _cachedParamIndexes[i - 1];
            _cachedParamValues[i] = _cachedParamValues[i - 1];
        }
        _cachedParamIndexes[index] = messageIndex;
        ++_cachedParamCount;
    }

    if (index >= _cachedParamCount) {
        return;
    }
    _cachedParamValues[index] = value;
    if ((!alreadyStored || oldValue != value) && _paramChangedCallback) {
        _paramChangedCallback(id, oldValue, value);
    }
#ifdef DEBUG_ESP_ASYNC_OPENTHERM_DISCOVERY
    if(_status != OTDS_DONE) {
        if (type == FLOAT8_8) {
            DEBUG_OT_DISCOVERY("OpenTherm ID %u value %.2f",
                static_cast<unsigned int>(id), OTProtocol::fromF8_8(value));
        }
        else if (type == U8_U8) {
            DEBUG_OT_DISCOVERY("OpenTherm ID %u value %d / %d",
                static_cast<unsigned int>(id),
                static_cast<uint8_t>((value & 0xFF00) >> 8),
                static_cast<uint8_t>(value & 0x00FF)
            );
        }
        else if (type == S8_S8) {
            DEBUG_OT_DISCOVERY("OpenTherm ID %u value %d / %d",
                static_cast<unsigned int>(id),
                static_cast<int8_t>((value & 0xFF00) >> 8),
                static_cast<int8_t>(value & 0x00FF)
            );
        }
        else {
            DEBUG_OT_DISCOVERY("OpenTherm ID %u value 0x%04X (%u)",
                static_cast<unsigned int>(id),
                static_cast<unsigned int>(value),
                static_cast<unsigned int>(value));
        }
    }
#endif
}

void OTDiscovery::discoverNextParam() {
    if (app == nullptr) {
        return;
    }

    OTMessage message;
    uint8_t pendingDiscovery = 0;
    for (size_t tableIndex = 0; tableIndex < OT_MESSAGES_SIZE; ++tableIndex) {
        memcpy_P(&message, &OT_MESSAGES[tableIndex], sizeof(message));

        if (!isReadableParam(message)) {
            continue;
        }

        if (getAppGroupStatus(message.appgrp) != OTSST_SUPPORTED ) {
            continue;
        }
        switch(app->getIDSupport(message.id)) {
            case OTSST_SUPPORTED:
            case OTSST_UNSUPPORTED:
                continue;
            case OTSST_PROBING:
                pendingDiscovery++;
                continue;
            case OTSST_PROBE_PENDING:
                pendingDiscovery++;
                break;   
        } 
        
        const OTEntryType type = message.type;
        // if submit fails the ID code remains in OTSST_PROBE_PENDING
        app->submitRead(message.id,
                [this, type](bool ok, OpenThermMessageID responseId, uint16_t data,
                       AsyncOpenTherm::OTState status) {
                    if (ok) {
                        storeParam(responseId, data, type);
                    }
                });
    }

    if(!pendingDiscovery) {
        _status = OTDS_DONE;
        DEBUG_OT_DISCOVERY("Completed, %d of %d ID supported", _cachedParamCount, OT_MESSAGES_SIZE );
    }
}
