/**
 * OTScheduler
 * Author: Alex Bratchik (@abratchik)
 *
 * Fixed-capacity scheduler for OTDiscovery refresh requests.
 */
#ifndef OT_SCHEDULER_H
#define OT_SCHEDULER_H

#include "OTDiscovery.h"

#if defined(DEBUG_ESP_ASYNC_OPENTHERM_SCHEDULE) && DEBUG_ESP_ASYNC_OPENTHERM_SCHEDULE && \
    defined(DEBUG_ESP_PORT)
#define DEBUG_OT_SCHEDULER(format, ...) \
    DEBUG_ESP_PORT.printf("[OTScheduler] " format "\n", ##__VA_ARGS__)
#else
#define DEBUG_OT_SCHEDULER(...) do { (void)0; } while (0)
#endif

enum class OTScheduleUnit : uint8_t {
    MILLIS,
    SECONDS,
    HOURS,
    DAYS,
    MONTHS
};

class OTScheduler {
public:
    static const uint32_t MIN_HEARTBEAT_INTERVAL_MS = 250;
    static const uint32_t DEF_HEARTBEAT_INTERVAL_MS = 1000;
    static const uint32_t MAX_HEARTBEAT_INTERVAL_MS = 1150;

    static const uint8_t MAX_SCHEDULE_ENTRIES = 16;

    void begin(OTDiscovery* disco);
    void end();

    // Call regularly from the main loop. At most one due entry is triggered.
    void run();

    bool scheduleFuncGroup(OTFuncGroup group, uint32_t period,
                           OTScheduleUnit unit);
    bool scheduleFuncGroupOnce(OTFuncGroup group, uint32_t delay,
                               OTScheduleUnit unit);
    bool scheduleParam(OpenThermMessageID id, uint32_t period,
                       OTScheduleUnit unit);
    bool scheduleParamOnce(OpenThermMessageID id, uint32_t delay,
                           OTScheduleUnit unit);

    void cancelFuncGroup(OTFuncGroup group);
    void cancelParam(OpenThermMessageID id);
    void clear();

    // Set the heartbeat interval before calling begin() method, otherwise it will have no effect
    void setHeartbeatIntervalMS(uint32_t millisec) {
        if(millisec < MIN_HEARTBEAT_INTERVAL_MS || millisec > MAX_HEARTBEAT_INTERVAL_MS) return;
        _heartbeat_interval_ms = millisec;
    };
    uint32_t getHeartbeatIntervalMS() {return _heartbeat_interval_ms; };

private:
    struct ScheduleEntry {
        bool active;
        bool isGroup;
        bool repeating;
        OTFuncGroup group;
        OpenThermMessageID id;
        uint64_t intervalMs;
        uint64_t dueAtMs;
    };

    OTDiscovery* _disco = nullptr;
    ScheduleEntry _entries[MAX_SCHEDULE_ENTRIES] = {};
    uint32_t _lastMillis = 0;
    uint64_t _elapsedMillis = 0;
    bool _clockStarted = false;

    void updateClock();
    bool schedule(bool isGroup, OTFuncGroup group, OpenThermMessageID id,
                  uint32_t delay, OTScheduleUnit unit, bool repeating);
    static bool durationToMillis(uint32_t duration, OTScheduleUnit unit,
                                 uint64_t& milliseconds);
    
    uint32_t _heartbeat_interval_ms = DEF_HEARTBEAT_INTERVAL_MS;
};

#endif
