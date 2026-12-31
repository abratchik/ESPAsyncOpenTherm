#include "OTScheduler.h"

void OTScheduler::begin(OTDiscovery* disco) {
    clear();
    _disco = disco;
    _lastMillis = millis();
    _elapsedMillis = 0;
    _clockStarted = true;

    DEBUG_OT_SCHEDULER("Scheduler initialized");

    // add heartbeat schedule
    if(!scheduleParam(OpenThermMessageID::Status, _heartbeat_interval_ms,OTScheduleUnit::MILLIS)){
        DEBUG_OT_SCHEDULER("CRITICAL: heartbeat not scheduled!");
    }
}

void OTScheduler::end() {
    clear();
    _disco = nullptr;
    _clockStarted = false;
}

void OTScheduler::run() {
    if (_disco == nullptr) {
        return;
    }

    updateClock();
    if (_disco->status() != OTDS_DONE) {
        return;
    }

    for (uint8_t index = 0; index < MAX_SCHEDULE_ENTRIES; ++index) {
        ScheduleEntry& entry = _entries[index];
        if (!entry.active || _elapsedMillis < entry.dueAtMs) {
            continue;
        }

        if (entry.isGroup) {
            _disco->refreshFuncGroup(entry.group);
        } else {
            _disco->refreshParam(entry.id);
        }

        if (entry.repeating) {
            // Skip missed intervals rather than generating a catch-up burst.
            entry.dueAtMs = _elapsedMillis + entry.intervalMs;
        } else {
            entry.active = false;
        }
        return;
    }
}

bool OTScheduler::scheduleFuncGroup(OTFuncGroup group, uint32_t period,
                                   OTScheduleUnit unit) {
    return schedule(true, group, OpenThermMessageID::Status,
                    period, unit, true);
}

bool OTScheduler::scheduleFuncGroupOnce(OTFuncGroup group, uint32_t delay,
                                        OTScheduleUnit unit) {
    return schedule(true, group, OpenThermMessageID::Status,
                    delay, unit, false);
}

bool OTScheduler::scheduleParam(OpenThermMessageID id, uint32_t period,
                                OTScheduleUnit unit) {
    return schedule(false, OTF_STATUS, id, period, unit, true);
}

bool OTScheduler::scheduleParamOnce(OpenThermMessageID id, uint32_t delay,
                                    OTScheduleUnit unit) {
    return schedule(false, OTF_STATUS, id, delay, unit, false);
}

void OTScheduler::cancelFuncGroup(OTFuncGroup group) {
    for (uint8_t index = 0; index < MAX_SCHEDULE_ENTRIES; ++index) {
        if (_entries[index].active && _entries[index].isGroup &&
            _entries[index].group == group) {
            _entries[index].active = false;
        }
    }
}

void OTScheduler::cancelParam(OpenThermMessageID id) {
    for (uint8_t index = 0; index < MAX_SCHEDULE_ENTRIES; ++index) {
        if (_entries[index].active && !_entries[index].isGroup &&
            _entries[index].id == id) {
            _entries[index].active = false;
        }
    }
}

void OTScheduler::clear() {
    for (uint8_t index = 0; index < MAX_SCHEDULE_ENTRIES; ++index) {
        _entries[index].active = false;
    }
}

void OTScheduler::updateClock() {
    const uint32_t now = millis();
    if (!_clockStarted) {
        _lastMillis = now;
        _elapsedMillis = 0;
        _clockStarted = true;
        return;
    }

    _elapsedMillis += static_cast<uint32_t>(now - _lastMillis);
    _lastMillis = now;
}

bool OTScheduler::schedule(bool isGroup, OTFuncGroup group,
                           OpenThermMessageID id, uint32_t delay,
                           OTScheduleUnit unit, bool repeating) {
    if (_disco == nullptr || delay == 0 ||
        (isGroup && group > OTF_DIAG)) {
        DEBUG_OT_SCHEDULER("Discovery not initialized or invalid schedule group");
        return false;
    }

    uint64_t intervalMs = 0;
    if (!durationToMillis(delay, unit, intervalMs)) {
        DEBUG_OT_SCHEDULER("Invalid schedule interval!");
        return false;
    }
    updateClock();

    ScheduleEntry* availableEntry = nullptr;
    for (uint8_t index = 0; index < MAX_SCHEDULE_ENTRIES; ++index) {
        ScheduleEntry& entry = _entries[index];
        const bool sameTarget = entry.isGroup == isGroup &&
            (isGroup ? entry.group == group : entry.id == id);
        if (entry.active && sameTarget && entry.repeating == repeating) {
            availableEntry = &entry;
            break;
        }
        if (!entry.active && availableEntry == nullptr) {
            availableEntry = &entry;
        }
    }

    if (availableEntry == nullptr) {
        DEBUG_OT_SCHEDULER("Max number of schedule entries exceeded!");
        return false;
    }

    availableEntry->active = true;
    availableEntry->isGroup = isGroup;
    availableEntry->repeating = repeating;
    availableEntry->group = group;
    availableEntry->id = id;
    availableEntry->intervalMs = intervalMs;
    availableEntry->dueAtMs = _elapsedMillis + intervalMs;
    return true;
}

bool OTScheduler::durationToMillis(uint32_t duration, OTScheduleUnit unit,
                                  uint64_t& milliseconds) {
    uint64_t multiplier = 0;
    switch (unit) {
        case OTScheduleUnit::MILLIS:
            multiplier = 1ULL;
            break;
        case OTScheduleUnit::SECONDS:
            multiplier = 1000ULL;
            break;
        case OTScheduleUnit::HOURS:
            multiplier = 60ULL * 60ULL * 1000ULL;
            break;
        case OTScheduleUnit::DAYS:
            multiplier = 24ULL * 60ULL * 60ULL * 1000ULL;
            break;
        case OTScheduleUnit::MONTHS:
            multiplier = 30ULL * 24ULL * 60ULL * 60ULL * 1000ULL;
            break;
        default:
            return false;
    }

    milliseconds = static_cast<uint64_t>(duration) * multiplier;
    return true;
}
