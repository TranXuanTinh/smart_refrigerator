#pragma once

#include "fridge/bsw/Event.h"
#include "fridge/hal/IClock.h"

#include <array>
#include <cstdint>
#include <mutex>
#include <vector>

namespace fridge::bsw {

/// Fixed set of logical software timers managed by TimerService.
enum class TimerId : uint8_t {
    DoorOpenAlarm = 0,
    SuperFreeze,
    DefrostHeatingMax,
    DefrostDrip,
    AntiShortCycle,
    SafeModeDuty,
    Count
};

/// Thread-safe cooperative software timer service (zero dynamic allocation per timer).
///
/// Timers are driven by an injected monotonic timestamp (`nowMs`) rather than OS sleep
/// threads. This makes timing deterministic under both real-time execution and
/// accelerated unit/simulation clocks.
class TimerService {
public:
    TimerService() = default;

    void startOneShot(TimerId id, hal::Milliseconds durationMs, Signal signal, hal::Milliseconds nowMs);
    void startPeriodic(TimerId id, hal::Milliseconds periodMs, Signal signal, hal::Milliseconds nowMs);
    void cancel(TimerId id);
    void cancelAll();

    [[nodiscard]] bool isActive(TimerId id) const;
    [[nodiscard]] hal::Milliseconds remainingMs(TimerId id, hal::Milliseconds nowMs) const;

    /// Evaluates all armed timers against `nowMs` and returns expired events.
    std::vector<Event> processTick(hal::Milliseconds nowMs);

private:
    struct TimerSlot {
        bool active{false};
        bool periodic{false};
        hal::Milliseconds intervalMs{0};
        hal::Milliseconds expiryMs{0};
        Signal signal{Signal::Tick};
    };

    static std::size_t toIndex(TimerId id);

    mutable std::mutex mutex_;
    std::array<TimerSlot, static_cast<std::size_t>(TimerId::Count)> slots_{};
};

}  // namespace fridge::bsw
