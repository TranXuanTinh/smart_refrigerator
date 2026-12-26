#include "fridge/bsw/TimerService.h"

#include <algorithm>

namespace fridge::bsw {

std::size_t TimerService::toIndex(TimerId id) {
    return static_cast<std::size_t>(id);
}

void TimerService::startOneShot(TimerId id, hal::Milliseconds durationMs, Signal signal, hal::Milliseconds nowMs) {
    std::lock_guard<std::mutex> lock(mutex_);
    TimerSlot& slot = slots_[toIndex(id)];
    slot.active = true;
    slot.periodic = false;
    slot.intervalMs = std::max<hal::Milliseconds>(0, durationMs);
    slot.expiryMs = nowMs + slot.intervalMs;
    slot.signal = signal;
}

void TimerService::startPeriodic(TimerId id, hal::Milliseconds periodMs, Signal signal, hal::Milliseconds nowMs) {
    std::lock_guard<std::mutex> lock(mutex_);
    TimerSlot& slot = slots_[toIndex(id)];
    slot.active = true;
    slot.periodic = true;
    slot.intervalMs = std::max<hal::Milliseconds>(1, periodMs);
    slot.expiryMs = nowMs + slot.intervalMs;
    slot.signal = signal;
}

void TimerService::cancel(TimerId id) {
    std::lock_guard<std::mutex> lock(mutex_);
    slots_[toIndex(id)].active = false;
}

void TimerService::cancelAll() {
    std::lock_guard<std::mutex> lock(mutex_);
    for (TimerSlot& slot : slots_) {
        slot.active = false;
    }
}

bool TimerService::isActive(TimerId id) const {
    std::lock_guard<std::mutex> lock(mutex_);
    return slots_[toIndex(id)].active;
}

hal::Milliseconds TimerService::remainingMs(TimerId id, hal::Milliseconds nowMs) const {
    std::lock_guard<std::mutex> lock(mutex_);
    const TimerSlot& slot = slots_[toIndex(id)];
    if (!slot.active) {
        return 0;
    }
    return std::max<hal::Milliseconds>(0, slot.expiryMs - nowMs);
}

std::vector<Event> TimerService::processTick(hal::Milliseconds nowMs) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<Event> expired;

    for (TimerSlot& slot : slots_) {
        if (!slot.active) {
            continue;
        }
        if (nowMs >= slot.expiryMs) {
            expired.push_back(Event{slot.signal, 0.0, 0.0, nowMs});
            if (slot.periodic) {
                slot.expiryMs = nowMs + slot.intervalMs;
            } else {
                slot.active = false;
            }
        }
    }

    return expired;
}

}  // namespace fridge::bsw
