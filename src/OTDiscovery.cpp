#include "OTDiscovery.h"

#define OTDST_MASK_DWH_PRESENT      (0x1u << 8) 
#define OTDST_MASK_COOLING          (0x1u << 10)
#define OTDST_MASK_LOW_OFF_PUMP     (0x1u << 12) 
#define OTDST_MASK_CH2_PRESENT      (0x1u << 13)

void OTDiscovery::begin(OTApplication* app) {
    reset();
    // 
    
    app->submit(
    OpenThermMessageID::SConfigSMemberIDcode,
    0,
    [this](bool ok, OpenThermMessageID id, uint16_t data, AsyncOpenTherm::OTState status) {

        if (ok) {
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
    },
    1);

    app->submit(OpenThermMessageID::SConfigSMemberIDCodeVentilationHeatRecovery /* ID 74 */, 0,
    [this](bool ok, OpenThermMessageID id, uint16_t data, AsyncOpenTherm::OTState status) {
        setAppGroupStatus(OTAPP_VENT, ok?OTSST_SUPPORTED:OTSST_UNSUPPORTED);
        DEBUG_OT_DISCOVERY("Ventilation control %s", ok?"supported":"not supported");
    });

    app->submit(OpenThermMessageID::SConfigSMemberIDcodeSolarStorage /* ID 103 */, 0,
    [this](bool ok, OpenThermMessageID id, uint16_t data, AsyncOpenTherm::OTState status) {
        setAppGroupStatus(OTAPP_SOLAR, ok?OTSST_SUPPORTED:OTSST_UNSUPPORTED);
        DEBUG_OT_DISCOVERY("Solar storage %s", ok?"supported":"not supported");
    });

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

}

void OTDiscovery::end() {
    reset();
}


