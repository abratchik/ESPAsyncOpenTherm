/**
 * OTScheduler
 * Author: Alex Bratchik (@abratchik)
 *
 * Fixed-capacity scheduler for OTDiscovery refresh requests.
 */
#ifndef OT_SCHEDULER_H
#define OT_SCHEDULER_H

#include "OTDiscovery.h"

enum class OTScheduleUnit : uint8_t {
    SECONDS,
    HOURS,
    DAYS,
    MONTHS
};

class OTScheduler {
public:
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
};

#endif
