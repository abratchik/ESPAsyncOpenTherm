#include "OTDiscovery.h"

#define OTDST_MASK_DWH_PRESENT      (0x1u << 8)
#define OTDST_MASK_COOLING          (0x1u << 10)
#define OTDST_MASK_LOW_OFF_PUMP     (0x1u << 12)
#define OTDST_MASK_CH2_PRESENT      (0x1u << 13)

void OTDiscovery::begin(OTApplication* app) {
    reset();
    this->app = app;

    app->submit(OpenThermMessageID::OpenThermVersionSlave/* ID 125 */, 0,
    [this](bool ok, OpenThermMessageID id, uint16_t data, AsyncOpenTherm::OTState status) {
        if(ok) {
            _verSlave = static_cast<uint16_t>(fromF8_8(data) * 100.0f + 0.5f) / 100.0f;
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
            storeConfigParam(id, data, FLAG8_U8);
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
            storeConfigParam(id, data, FLAG8_U8);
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
            storeConfigParam(id, data, FLAG8_U8);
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
    if (!_configDiscoveryStarted && _pendingGroupProbes == 0) {
        _configDiscoveryStarted = true;
        discoverNextConfigParam();
    }
}

bool OTDiscovery::getConfigParam(OpenThermMessageID id,
                                 uint16_t& value) const {
    const uint8_t index = getConfigParamIndex(id);
    if (index >= CONFIG_PARAM_COUNT ||
        !(_configParamValid[index >> 3] & (1u << (index & 7)))) {
        return false;
    }
    value = _configParamValues[index];
    return true;
}

void OTDiscovery::completeGroupProbe(uint8_t probe) {
    _pendingGroupProbes &= static_cast<uint8_t>(~probe);
}

bool OTDiscovery::setConfigParam(OpenThermMessageID id, uint16_t value) {
    OTMessage message;
    const uint8_t index = getConfigParamIndex(id, &message);
    if (app == nullptr || index >= CONFIG_PARAM_COUNT ||
        (message.access != WO && message.access != RW)) {
        return false;
    }

    if (!app->submit(id, value)) {
        return false;
    }
    storeConfigParam(index, id, value, message.type);
    return true;
}

uint8_t OTDiscovery::getConfigParamIndex(OpenThermMessageID id,
                                         OTMessage* foundMessage) const {
    OTMessage message;
    const size_t messageCount = sizeof(OT_MESSAGES) / sizeof(OT_MESSAGES[0]);
    const uint8_t rawId = static_cast<uint8_t>(id);
    size_t low = 0;
    size_t high = messageCount;
    while (low < high) {
        const size_t middle = low + (high - low) / 2;
        memcpy_P(&message, &OT_MESSAGES[middle], sizeof(message));
        const uint8_t messageId = static_cast<uint8_t>(message.id);
        if (messageId < rawId) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }

    if (low == messageCount) {
        return CONFIG_PARAM_COUNT;
    }
    memcpy_P(&message, &OT_MESSAGES[low], sizeof(message));
    if (message.id != id || message.funcgrp != OTF_CONFIG) {
        return CONFIG_PARAM_COUNT;
    }
    if (foundMessage != nullptr) {
        *foundMessage = message;
    }

    uint8_t configIndex = 0;
    for (size_t i = 0; i < low; ++i) {
        memcpy_P(&message, &OT_MESSAGES[i], sizeof(message));
        if (message.funcgrp == OTF_CONFIG) {
            ++configIndex;
        }
    }
    return configIndex;
}

void OTDiscovery::storeConfigParam(OpenThermMessageID id, uint16_t value,
                                   OTEntryType type) {
    const uint8_t index = getConfigParamIndex(id);
    storeConfigParam(index, id, value, type);
}

void OTDiscovery::storeConfigParam(uint8_t index, OpenThermMessageID id,
                                   uint16_t value, OTEntryType type) {
    if (index >= CONFIG_PARAM_COUNT) {
        return;
    }
    _configParamValues[index] = value;
    _configParamValid[index >> 3] |= 1u << (index & 7);
#ifdef DEBUG_ESP_ASYNC_OPENTHERM_DISCOVERY
    if (type == FLOAT8_8) {
        DEBUG_OT_DISCOVERY("Config parameter ID %u value %.2f",
            static_cast<unsigned int>(id), fromF8_8(value));
    }
    else if (type == U8_U8) {
        DEBUG_OT_DISCOVERY("Config parameter ID %u value %d / %d",
            static_cast<unsigned int>(id),
            static_cast<uint8_t>((value & 0xFF00) >> 8),
            static_cast<uint8_t>(value & 0x00FF)
        );
    }
    else if (type == S8_S8) {
        DEBUG_OT_DISCOVERY("Config parameter ID %u value %d / %d",
            static_cast<unsigned int>(id),
            static_cast<int8_t>((value & 0xFF00) >> 8),
            static_cast<int8_t>(value & 0x00FF)
        );
    }
    else {
        DEBUG_OT_DISCOVERY("Config parameter ID %u value 0x%04X (%u)",
            static_cast<unsigned int>(id),
            static_cast<unsigned int>(value),
            static_cast<unsigned int>(value));
    }
#endif
}

void OTDiscovery::discoverNextConfigParam() {
    if (app == nullptr) {
        return;
    }

    OTMessage message;
    const size_t messageCount = sizeof(OT_MESSAGES) / sizeof(OT_MESSAGES[0]);
    for (size_t tableIndex = 0; tableIndex < messageCount; ++tableIndex) {
        memcpy_P(&message, &OT_MESSAGES[tableIndex], sizeof(message));

        if (!isReadableConfigParam(message)) {
            continue;
        }

        if (getAppGroupStatus(message.appgrp) != OTSST_SUPPORTED ||
            app->getIDSupport(message.id) != OTSST_PROBE_PENDING) {
            continue;
        }

        const uint8_t index = getConfigParamIndex(message.id);
        if (index >= CONFIG_PARAM_COUNT) {
            continue;
        }

        const OTEntryType type = message.type;
        if (!app->submitRead(message.id,
                [this, type](bool ok, OpenThermMessageID responseId, uint16_t data,
                       AsyncOpenTherm::OTState status) {
                    if (ok) {
                        storeConfigParam(responseId, data, type);
                    }
                })) {
            DEBUG_OT_DISCOVERY("Failed to queue config parameter ID %u",
                static_cast<unsigned int>(message.id));
        }
    }
}
