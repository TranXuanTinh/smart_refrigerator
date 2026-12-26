#pragma once

#include "fridge/hal/IClock.h"

#include <chrono>
#include <mutex>

namespace fridge::services {

/// Monotonic clock supporting runtime-adjustable time scaling (1x..120x) for simulation.
/// Changing the scale preserves accumulated virtual time so timers never jump backwards.
class ScaledClock final : public hal::IClock {
public:
    explicit ScaledClock(double initialScale = 1.0);

    [[nodiscard]] hal::Milliseconds nowMs() const override;

    void setTimeScale(double scale);
    [[nodiscard]] double timeScale() const;

private:
    void advanceLocked(std::chrono::steady_clock::time_point now) const;

    mutable std::mutex mutex_;
    mutable std::chrono::steady_clock::time_point lastRealTime_;
    mutable double virtualTimeMs_{0.0};
    double scale_{1.0};
};

}  // namespace fridge::services
