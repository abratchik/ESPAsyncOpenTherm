/**
 * High-level API for AsyncOpenTherm
 * 
 * Main purpose is to provide application-level abstraction over the basic OT protocol support
 * implemented by AsyncOpenTherm class. 
 * 
 */
#ifndef OTAPPLICATION_H
#define OTAPPLICATION_H

#include <functional>

#include "ESPAsyncOpenTherm.h"

// f8.8 coding used by OpenTherm temperature fields
static uint16_t toF8_8(float v)      { return (uint16_t)(int16_t)(v * 10.0f); }
static float    fromF8_8(uint16_t v) { return (int16_t)v / 10.0f; }


class OTApplication {
    public:

        using OTDoneCallback = std::function<void(bool ok, OpenThermMessageID id,
                                              uint16_t data, AsyncOpenTherm::OTState status)>;

        bool begin(uint8_t rxPin, uint8_t txPin = OT_NOT_CONNECTED, 
                  bool rxInverted = false, bool txInverted = false);

        // need to be called when AsyncOpenTherm is to be reconfigured, or the boiler probing needs to be repeated
        void end();

        // to be called within loop() cycle.
        void run();

        // One-off OT query: WO/RW commands of CONFIG, on-demand reading INFO/STATS.
        bool submit(OpenThermMessageID id, bool isWrite, uint16_t payload,
                    OTDoneCallback cb = nullptr, uint8_t retries = 1); 

        uint8_t getSlaveStatus() { return _slaveStatus; };

        void setMasterStatus( uint8_t status ) { _masterStatus = status; };

        bool isConnected() { return _connected; };

    private:

        static const uint32_t HEARTBEAT_INTERVAL_MS = 5000;
        static const uint32_t COMMAND_IDLE_GAP_MS = 100;
        static const uint8_t COMMAND_QUEUE_CAPACITY = 16;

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
        QueuedCommand _commandQueue[COMMAND_QUEUE_CAPACITY];

        AsyncOpenTherm _ot;

        static OTApplication* _activeApplication;
        bool enqueueCommand(OpenThermMessageID id, bool isWrite,
                            uint16_t payload, OTDoneCallback callback,
                            uint8_t retries, bool heartbeat);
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