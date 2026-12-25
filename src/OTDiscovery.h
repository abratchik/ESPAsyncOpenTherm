/**
 * Initial discovery functionality for OT protocol
 * 
 * The main goal of the OTDiscovery class is to examine the slave (boiler) capabilities
 * after the initialization of the OT Application and provide the API for supported functions.
 * The other purpose is to discover functional applications supported by the slave (boiler)
 */

#ifndef OT_DISCOVERY_H
#define OT_DISCOVERY_H

#include "OTProtocol.h"
#include "OTApplication.h"

#if defined(DEBUG_ESP_ASYNC_OPENTHERM_DISCOVERY) && DEBUG_ESP_ASYNC_OPENTHERM_DISCOVERY && \
    defined(DEBUG_ESP_PORT)
#define DEBUG_OT_DISCOVERY(format, ...) \
    DEBUG_ESP_PORT.printf("[OTDiscovery] " format "\n", ##__VA_ARGS__)
#else
#define DEBUG_OT_DISCOVERY(...) do { (void)0; } while (0)
#endif


class OTDiscovery {
    public:

        void begin(OTApplication* app);

        void end();

        /* getters and setters */
        

        void setAppGroupStatus(OTAppGroup grp, OTIDSupportStatus status) {
            int8_t shift = appGroup2Shift(grp);
            if (shift < 0 || shift > max_shift()) return; // OTAPP_GENERAL and OTAPP_HEAT supported by default
            uint8_t val = static_cast<uint8_t>(status) & 0x3;   // clamp to 2 bits
            const uint16_t mask = 0x3u << shift;
            _appGroupState = (_appGroupState & ~mask) | (static_cast<uint16_t>(val) << shift);
        };

        OTIDSupportStatus getAppGroupStatus(OTAppGroup grp) {
            int8_t shift = appGroup2Shift(grp);
            if(shift < 0 ) return OTIDSupportStatus::OTSST_SUPPORTED;
            if(shift > max_shift() ) return OTIDSupportStatus::OTSST_UNSUPPORTED;
            return static_cast<OTIDSupportStatus>((_appGroupState >> shift) & 0x3u);
        };

        uint8_t getSlaveMemberID() {return _slaveID;};

        float getVerSlave() {return _verSlave; };
        uint8_t getProductTypeSlave() { return _productTypeSlave; };
        uint8_t getProductVerSlave() { return _productVerSlave; };

    private:

        // bitmap field to functional groups with their discovery status. 
        // b0-b1    - DWH support status
        // b2-b3    - Cooling support status
        // b4-b5    - CH2 support status
        // b6-b7    - Pump control status
        // b8-b9    - Ventilation control support
        // b10-b11  - Solar support
        // b12-b15  - reserved
        uint16_t _appGroupState;

        // MemberID code of the slave.
        uint8_t _slaveID;

        float _verSlave;

        uint8_t _productTypeSlave; 
        uint8_t _productVerSlave; 

        void reset() {
            _appGroupState = 0;
            _slaveID = 0;
        };

        int8_t appGroup2Shift(OTAppGroup grp) {
            return (grp-2) * 2; // we return negatives for OTAPP_GENERAL and OTAPP_HEAT
        }

        static constexpr uint8_t max_shift() {return sizeof(_appGroupState)*8 - 2;}

        OTApplication* app;

};


#endif