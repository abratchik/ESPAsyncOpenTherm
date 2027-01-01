/** 
 * OTDiscovery
 * Author: Alex Bratchik (@abratchik)
 * 
 * Initial discovery functionality for OT protocol
 * 
 * The main goal of the OTDiscovery class is to examine the slave (boiler) capabilities
 * after the initialization of the OT Application and provide the API for supported functions.
 * The other purpose is to discover functional applications supported by the slave (boiler)
 */

#ifndef OT_DISCOVERY_H
#define OT_DISCOVERY_H

#include <functional>

#include "OTProtocol.h"
#include "OTApplication.h"

using namespace OTProtocol;

#if defined(DEBUG_ESP_ASYNC_OPENTHERM_DISCOVERY) && DEBUG_ESP_ASYNC_OPENTHERM_DISCOVERY && \
    defined(DEBUG_ESP_PORT)
#define DEBUG_OT_DISCOVERY(format, ...) \
    DEBUG_ESP_PORT.printf("[OTDiscovery] " format "\n", ##__VA_ARGS__)
#else
#define DEBUG_OT_DISCOVERY(...) do { (void)0; } while (0)
#endif

enum OTDiscoveryStatus : byte {
    OTDS_PENDING,
    OTDS_RUNNING,
    OTDS_DONE
};

using OTParamChangedCallback = std::function<void(
    OpenThermMessageID id, uint16_t oldValue, uint16_t newValue)>;

class OTDiscovery {
    public:

        // For a newly cached ID, oldValue is 0. Unchanged values do not trigger the callback.
        void begin(OTApplication* app,
                   OTParamChangedCallback paramChangedCallback = nullptr);

        void end();

        // Call regularly from loop() to start config discovery after group probes.
        void run();

        /* getters and setters */

        void setAppGroupStatus(OTAppGroup grp, OTIDSupportStatus status) {
            int8_t shift = appGroup2Shift(grp);
            if (shift < 0 || shift > max_shift()) return; // OTAPP_GENERAL and OTAPP_HEAT supported by default
            uint8_t val = static_cast<uint8_t>(status) & 0x3;   // clamp to 2 bits
            const uint16_t mask = 0x3u << shift;
            _appGroupState = (_appGroupState & ~mask) | (static_cast<uint16_t>(val) << shift);
        };

        OTIDSupportStatus getAppGroupStatus(OTAppGroup grp) const {
            int8_t shift = appGroup2Shift(grp);
            if(shift < 0 ) return OTIDSupportStatus::OTSST_SUPPORTED;
            if(shift > max_shift() ) return OTIDSupportStatus::OTSST_UNSUPPORTED;
            return static_cast<OTIDSupportStatus>((_appGroupState >> shift) & 0x3u);
        };

        // Queues refreshes for readable, supported IDs in this functional group.
        void refreshFuncGroup(OTFuncGroup grp);

        // Queues a refresh for a readable, supported ID.
        // Returns false if the ID is unknown, unreadable, or not supported.
        bool refreshParam(OpenThermMessageID id);

        uint8_t getSlaveMemberID() const {return _slaveID;};

        float getVerSlave() const {return _verSlave; };
        uint8_t getProductTypeSlave() const { return _productTypeSlave; };
        uint8_t getProductVerSlave() const { return _productVerSlave; };

        // Returns false until a value has been read or accepted for writing.
        bool getParam(OpenThermMessageID id, uint16_t& value) const;

        // Submits a write to a writable parameter and caches it.
        bool setParam(OpenThermMessageID id, uint16_t value);

        size_t getParamCount() { return _cachedParamCount; };

        bool getParamAt(size_t index, OpenThermMessageID& id, uint16_t& value) const;

        uint8_t getCachedParamIndex(uint8_t messageIndex) const;

        OTDiscoveryStatus status() const { return _status;};

    private:

        // bitmap field to functional groups with their discovery status. 
        uint16_t _appGroupState;

        // MemberID code of the slave.
        uint8_t _slaveID;

        float _verSlave;

        uint8_t _productTypeSlave; 
        uint8_t _productVerSlave; 

        // Sorted OT_MESSAGES indexes for cached values; both arrays use the same slots.
        uint8_t _cachedParamIndexes[OT_MESSAGES_SIZE];
        uint16_t _cachedParamValues[OT_MESSAGES_SIZE];
        uint8_t _cachedParamCount;
        OTParamChangedCallback _paramChangedCallback;
        uint8_t _refreshPending[(OT_MESSAGES_SIZE + 7) / 8];
        bool _refreshRequested;
        uint8_t _pendingGroupProbes;
        OTDiscoveryStatus _status;

        void reset() {
            _appGroupState = 0;
            _slaveID = 0;
            _verSlave = 0;
            _productTypeSlave = 0;
            _productVerSlave = 0;
            _cachedParamCount = 0;
            _paramChangedCallback = nullptr;
            memset(_refreshPending, 0, sizeof(_refreshPending));
            _refreshRequested = false;
            _pendingGroupProbes = 0;
            _status = OTDiscoveryStatus::OTDS_PENDING;
            app = nullptr;
        };

        void storeParam(OpenThermMessageID id, uint16_t value,
                              OTEntryType type);
        void storeParam(uint8_t messageIndex, OpenThermMessageID id,
                              uint16_t value, OTEntryType type);
        void completeGroupProbe(uint8_t probe);
        void discoverNextParam();
        void processPendingRefreshes();

        int8_t appGroup2Shift(OTAppGroup grp) const {
            return (grp-2) * 2; // we return negatives for OTAPP_GENERAL and OTAPP_HEAT
        }

        static constexpr uint8_t max_shift() { return sizeof(_appGroupState)*8 - 2; };

        bool isReadableParam(const OTMessage& message) const {
            return (message.access == RO || message.access == RW);
        };

        OTApplication* app;

};


#endif