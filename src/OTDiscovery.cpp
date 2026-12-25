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

    app->submit(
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
        discoverNextConfigParam();
    },
    1);

    app->submit(OpenThermMessageID::SConfigSMemberIDCodeVentilationHeatRecovery /* ID 74 */, 0,
    [this](bool ok, OpenThermMessageID id, uint16_t data, AsyncOpenTherm::OTState status) {
        if (ok) {
            storeConfigParam(id, data, FLAG8_U8);
        }
        setAppGroupStatus(OTAPP_VENT, ok?OTSST_SUPPORTED:OTSST_UNSUPPORTED);
        DEBUG_OT_DISCOVERY("Ventilation control %s", ok?"supported":"not supported");
        discoverNextConfigParam();
    });

    app->submit(OpenThermMessageID::SConfigSMemberIDcodeSolarStorage /* ID 103 */, 0,
    [this](bool ok, OpenThermMessageID id, uint16_t data, AsyncOpenTherm::OTState status) {
        if (ok) {
            storeConfigParam(id, data, FLAG8_U8);
        }
        setAppGroupStatus(OTAPP_SOLAR, ok?OTSST_SUPPORTED:OTSST_UNSUPPORTED);
        DEBUG_OT_DISCOVERY("Solar storage %s", ok?"supported":"not supported");
        discoverNextConfigParam();
    });

    discoverNextConfigParam();
}

void OTDiscovery::end() {
    reset();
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

bool OTDiscovery::setConfigParam(OpenThermMessageID id, uint16_t value) {
    if (app == nullptr) {
        return false;
    }

    OTMessage message;
    const size_t messageCount = sizeof(OT_MESSAGES) / sizeof(OT_MESSAGES[0]);
    for (size_t i = 0; i < messageCount; ++i) {
        memcpy_P(&message, &OT_MESSAGES[i], sizeof(message));
        if (message.id != id || message.funcgrp != OTF_CONFIG ||
            (message.access != WO && message.access != RW)) {
            continue;
        }

        if (!app->submit(id, value)) {
            return false;
        }
        storeConfigParam(id, value, message.type);
        return true;
    }
    return false;
}

uint8_t OTDiscovery::getConfigParamIndex(OpenThermMessageID id) const {
    OTMessage message;
    uint8_t index = 0;
    const size_t messageCount = sizeof(OT_MESSAGES) / sizeof(OT_MESSAGES[0]);
    for (size_t i = 0; i < messageCount; ++i) {
        memcpy_P(&message, &OT_MESSAGES[i], sizeof(message));
        if (message.funcgrp != OTF_CONFIG) {
            continue;
        }
        if (message.id == id) {
            return index;
        }
        ++index;
    }
    return CONFIG_PARAM_COUNT;
}

void OTDiscovery::storeConfigParam(OpenThermMessageID id, uint16_t value,
                                   OTEntryType type) {
    const uint8_t index = getConfigParamIndex(id);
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
    while (_configScanIndex < messageCount) {
        const uint8_t tableIndex = _configScanIndex;
        memcpy_P(&message, &OT_MESSAGES[tableIndex], sizeof(message));
        if (!isReadableConfigParam(message)) {
            ++_configScanIndex;
            continue;
        }

        const uint8_t index = getConfigParamIndex(message.id);
        if (index >= CONFIG_PARAM_COUNT ||
            (_configParamValid[index >> 3] & (1u << (index & 7)))) {
            ++_configScanIndex;
            continue;
        }

        const OTIDSupportStatus groupStatus = getAppGroupStatus(message.appgrp);
        if (groupStatus == OTSST_PROBE_PENDING ||
            groupStatus == OTSST_PROBING) {
            return;
        }
        if (groupStatus == OTSST_UNSUPPORTED) {
            ++_configScanIndex;
            continue;
        }

        ++_configScanIndex;
        const OTEntryType type = message.type;
        if (!app->submitRead(message.id,
                [this, type](bool ok, OpenThermMessageID responseId, uint16_t data,
                       AsyncOpenTherm::OTState status) {
                    if (ok) {
                        storeConfigParam(responseId, data, type);
                    }
                    discoverNextConfigParam();
                })) {
            continue;
        }
        return;
    }
}
