/** 
 * OTApplicaton
 * Author: Alex Bratchik (@abratchik)
 * 
 * High-level API for AsyncOpenTherm
 * 
 * Main purpose is to provide application-level abstraction over the basic OT protocol support
 * implemented by AsyncOpenTherm class. 
 * 
 */
#ifndef OTAPPLICATION_H
#define OTAPPLICATION_H

#include "ESPAsyncOpenTherm.h"

using namespace OTProtocol;

using OTDoneCallback = std::function<void(bool success, OpenThermMessageID id,
                                        uint16_t data, AsyncOpenTherm::OTState status)>;

class OTApplication {
    public:
        static const uint32_t MIN_HEARTBEAT_INTERVAL_MS = 250;
        static const uint32_t DEF_HEARTBEAT_INTERVAL_MS = 1000;
        static const uint32_t MAX_HEARTBEAT_INTERVAL_MS = 1150;
        static const uint32_t MIN_IDLE_GAP_MS = 100;
        static const uint32_t MAX_IDLE_GAP_MS = 800;

        bool begin(uint8_t rxPin, uint8_t txPin = OT_NOT_CONNECTED,
                   bool rxInverted = false, bool txInverted = false,
                   OTDoneCallback responseCallback = nullptr);

        // need to be called when AsyncOpenTherm is to be reconfigured, or the boiler probing needs to be repeated
        void end();

        // reset the ID support probing results
        void reset() { std::memset(_idState, 0, sizeof(_idState)); };

        // to be called within loop() cycle.
        void run();

        // Submit a command using the access mode defined for its OT message ID.
        bool submit(OpenThermMessageID id, uint16_t payload,
                    OTDoneCallback cb = nullptr, uint8_t retries = 1); 
        // Submit a READ_DATA command for an RO or RW message ID.
        bool submitRead(OpenThermMessageID id, OTDoneCallback cb = nullptr,
                        uint8_t retries = 1);

        uint8_t getSlaveStatus() { return _slaveStatus; };

        void setMasterStatus( uint8_t status ) { _masterStatus = status; };

        bool isConnected() { return _connected; };

        void setIDSupport(OpenThermMessageID id, OTIDSupportStatus status);
        OTIDSupportStatus getIDSupport(OpenThermMessageID id);

        void setHeartbeatIntervalMS(uint32_t millisec) {
            if(millisec < MIN_HEARTBEAT_INTERVAL_MS || millisec > MAX_HEARTBEAT_INTERVAL_MS) return;
            _heartbeat_interval_ms = millisec;
        };
        uint32_t getHeartbeatIntervalMS() {return _heartbeat_interval_ms; };

        void setIdleGapMS(uint32_t millisec) {
            if(millisec < MIN_IDLE_GAP_MS || millisec > MAX_IDLE_GAP_MS) return;
            _command_idle_gap_ms = millisec;
        }
        uint32_t getIdleGapMS(){ return _command_idle_gap_ms; };

    private:

        static const uint8_t COMMAND_QUEUE_CAPACITY = 16;

        uint32_t _heartbeat_interval_ms = DEF_HEARTBEAT_INTERVAL_MS;
        uint32_t _command_idle_gap_ms = MIN_IDLE_GAP_MS;

        struct QueuedCommand {
            OpenThermMessageID id;
            bool isWrite;
            uint16_t payload;
            uint8_t priority;
            OTDoneCallback callback;
            uint8_t retriesRemaining;
            bool heartbeat;
        };

        bool _connected = false;
        bool _heartbeatQueued = false;
        bool _commandInFlight = false;
        uint32_t _lastHeartbeatAt = 0;
        uint32_t _lastTransactionCompletedAt = 0;
        uint8_t _queuedCommandCount = 0;
        uint8_t _slaveStatus = 0;
        uint8_t _masterStatus = 0;
        OTDoneCallback _responseCallback;
        QueuedCommand _commandQueue[COMMAND_QUEUE_CAPACITY];

        AsyncOpenTherm _ot;

        // array to store IDs with their discovery status. Index of the array
        // is mapped to OpenThermMessageID. 
        // The OTIDSupportStatus is taking 2 bits for encoding
        // 2 bits per ID: 128 slots for possible IDs * 2 = 32 bytes. 
        uint8_t  _idState[32];      // packed 2-bit states of IDs

        static OTApplication* _activeApplication;
        bool enqueueCommand(OpenThermMessageID id,
                            uint16_t payload, OTDoneCallback callback,
                            uint8_t retries, bool heartbeat,
                            bool forceRead = false);
        bool submitCommand(OpenThermMessageID id, uint16_t payload,
                           OTDoneCallback callback, uint8_t retries,
                           bool forceRead);
        void dispatchNextCommand(uint32_t now);
        void handleCommandResponse(OpenThermMessageID id, OTMessageType type,
                                   AsyncOpenTherm::OTState status,
                                   uint16_t data);
        void completeFrontCommand(OpenThermMessageID id, OTMessageType type,
                                  AsyncOpenTherm::OTState status, uint16_t data);
        static uint8_t getPriority(OTFuncGroup group, OTReadWrite access);
        static void onCommandResponse(OpenThermMessageID id, OTMessageType type,
                                       AsyncOpenTherm::OTState status,
                                       uint16_t data);

};


#endif