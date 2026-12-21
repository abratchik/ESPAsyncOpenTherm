#include "OTDiscovery.h"

void OTDiscovery::begin(OTApplication* app) {
    reset();
    // 
    
    app->submit(
    OpenThermMessageID::SConfigSMemberIDcode,
    0,
    [this](bool ok, OpenThermMessageID id, uint16_t data, AsyncOpenTherm::OTState status) {

        if (ok) {
            setIDSupport(id, OTDST_SUPPORTED);
            setDHWSupport(data & OTDST_MASK_DWH_PRESENT? OTDST_SUPPORTED : OTDST_UNSUPPORTED);
            setCoolingSupport(data & OTDST_MASK_COOLING? OTDST_SUPPORTED : OTDST_UNSUPPORTED);
            setPumpControlSupport(data & OTDST_MASK_LOW_OFF_PUMP? OTDST_SUPPORTED : OTDST_UNSUPPORTED);
            setCH2Support(data & OTDST_MASK_CH2_PRESENT? OTDST_SUPPORTED : OTDST_UNSUPPORTED);
            setSlaveMemberID(static_cast<uint8_t>(data & 0x00FF));
            DEBUG_OT_DISCOVERY("DWH %s, Cooling %s, Pump ctrl %s, CH2 %s, Slave Member ID %d",
                (getDHWSupport() == OTDST_SUPPORTED? "present":"absent"),
                (getCoolingSupport() == OTDST_SUPPORTED? "present":"absent"),
                (getPumpControlSupport() == OTDST_SUPPORTED? "present":"absent"),
                (getCH2Support() == OTDST_SUPPORTED? "present":"absent"),
                (getSlaveMemberID())
            );
        } 
        else {
            setIDSupport(id, OTDST_UNSUPPORTED);
            DEBUG_OT_DISCOVERY("SConfigSMemberIDcode(ID=3) is not supported");
        }
    },
    1);
}

void OTDiscovery::end() {
    reset();
}

/* getters and setters */

void OTDiscovery::setDHWSupport(OTDiscoveryStatus status) {
    setAppGroupStatus(0, status);
}
void OTDiscovery::setCoolingSupport(OTDiscoveryStatus status) {
    setAppGroupStatus(2, status);
}
void OTDiscovery::setCH2Support(OTDiscoveryStatus status) {
    setAppGroupStatus(4, status);
}
void OTDiscovery::setPumpControlSupport(OTDiscoveryStatus status) {
    setAppGroupStatus(6, status);
}
void OTDiscovery::setVentControlSupport(OTDiscoveryStatus status) {
    setAppGroupStatus(8, status);
}

void OTDiscovery::setIDSupport(OpenThermMessageID id, OTDiscoveryStatus status) {
    uint8_t rawId = static_cast<uint8_t>(id);
    uint8_t st = static_cast<uint8_t>(status) & 3;
    const uint8_t s = (rawId & 3) * 2;
    _idState[rawId >> 2] = (_idState[rawId >> 2] & ~(3 << s)) | (st << s);
}

OTDiscoveryStatus OTDiscovery::getDHWSupport() {
    return static_cast<OTDiscoveryStatus>((_appGroupState >> 0) & 0x3);
}

OTDiscoveryStatus OTDiscovery::getCoolingSupport() {
    return static_cast<OTDiscoveryStatus>((_appGroupState >> 2) & 0x3);
}

OTDiscoveryStatus OTDiscovery::getCH2Support() {
    return static_cast<OTDiscoveryStatus>((_appGroupState >> 4) & 0x3);
}

OTDiscoveryStatus OTDiscovery::getPumpControlSupport() {
    return static_cast<OTDiscoveryStatus>((_appGroupState >> 6) & 0x3);
}

OTDiscoveryStatus OTDiscovery::getVentControlSupport() {
    return static_cast<OTDiscoveryStatus>((_appGroupState >> 8) & 0x3);
}

OTDiscoveryStatus OTDiscovery::getIDSupport(OpenThermMessageID id) {
    uint8_t rawId = static_cast<uint8_t>(id);

    uint8_t rawStatus = (_idState[rawId >> 2] >> ((rawId & 3) * 2)) & 3;

    return static_cast<OTDiscoveryStatus>(rawStatus);
}