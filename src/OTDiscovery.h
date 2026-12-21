/**
 * Initial discovery functionality for OT protocol
 * 
 * The main goal of the OTDiscovery class is to examine the slave (boiler) capabilities
 * after the initialization of the OT Application and provide the API for supported functions.
 * The other purpose is 
 * - to maintain the database of supported IDs based on the slave responses with UNKNOWN_DATA_ID. 
 * - to discover functional applications supported by the slave (boiler)
 */

#ifndef OT_DISCOVERY_H
#define OT_DISCOVERY_H

#include "OTProtocol.h"
#include "OTApplication.h"

#define OTDST_MASK_DWH_PRESENT      (0x1u << 8) 
#define OTDST_MASK_COOLING          (0x1u << 10)
#define OTDST_MASK_LOW_OFF_PUMP     (0x1u << 12) 
#define OTDST_MASK_CH2_PRESENT       (0x1u << 13) 

#if defined(DEBUG_ESP_ASYNC_OPENTHERM_DISCOVERY) && DEBUG_ESP_ASYNC_OPENTHERM_DISCOVERY && \
    defined(DEBUG_ESP_PORT)
#define DEBUG_OT_DISCOVERY(format, ...) \
    DEBUG_ESP_PORT.printf("[OTDiscovery] " format "\n", ##__VA_ARGS__)
#else
#define DEBUG_OT_DISCOVERY(...) do { (void)0; } while (0)
#endif


enum OTDiscoveryStatus : uint8_t {
    // first probe pending
    OTDST_PROBE_PENDING = 0,   
    // probe in flight
    OTDST_PROBING       = 1,   
     // success (WRITE_ACK/READ_ACK/INVALID_DATA) recevied
    OTDST_SUPPORTED     = 2,  
    // UNKNOWN_DATA_ID received or all retries failed with no response 
    OTDST_UNSUPPORTED   = 3,   
};


class OTDiscovery {
    public:

        void begin(OTApplication* app);

        void end();

        /* getters and setters */

        void setDHWSupport(OTDiscoveryStatus status);
        void setCoolingSupport(OTDiscoveryStatus status);
        void setCH2Support(OTDiscoveryStatus status);
        void setPumpControlSupport(OTDiscoveryStatus status);
        void setVentControlSupport(OTDiscoveryStatus status);
        void setIDSupport(OpenThermMessageID id, OTDiscoveryStatus status);
        
        OTDiscoveryStatus getDHWSupport();
        OTDiscoveryStatus getCoolingSupport();
        OTDiscoveryStatus getCH2Support();
        OTDiscoveryStatus getPumpControlSupport();
        OTDiscoveryStatus getVentControlSupport();
        OTDiscoveryStatus getIDSupport(OpenThermMessageID id);

        void setSlaveMemberID(uint8_t id) { _slaveID = id; };
        uint8_t getSlaveMemberID() {return _slaveID;};

    private:
        // array to store IDs with their discovery status. Index of the array
        // is mapped to OpenThermMessageID. 
        // The OTDiscoveryStatus is taking 2 bits for encoding
        // 2 bits per ID: 128 slots for possible IDs * 2 = 32 bytes. 
        uint8_t  _idState[32];      // packed 2-bit states of IDs

        // bitmap field to functional groups with their discovery status. 
        // b0-b1    - DWH support status
        // b2-b3    - Cooling support status
        // b4-b5    - CH2 support status
        // b6-b7    - Pump control status
        // b8-b9    - Ventilation control support
        // b10-b15      - reserved
        uint16_t _appGroupState;

        // MemberID code of the slave.
        uint8_t _slaveID;

        void reset() {
            std::memset(_idState, 0, sizeof(_idState));
            _appGroupState = 0;
            _slaveID = 0;
        };

        void setAppGroupStatus(uint8_t shift, OTDiscoveryStatus status) {
            uint8_t val = static_cast<uint8_t>(status) & 0x3;   // clamp to 2 bits
            const uint16_t mask = 0x3u << shift;
            _appGroupState = (_appGroupState & ~mask) | (static_cast<uint16_t>(val) << shift);
        };

        OTApplication* app;

};


#endif