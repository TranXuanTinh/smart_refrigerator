#include "fridge/services/ScaledClock.h"

#include <algorithm>

namespace fridge::services {

ScaledClock::ScaledClock(double initialScale)
    : lastRealTime_(std::chrono::steady_clock::now()),
      scale_(std::clamp(initialScale, 0.1, 1000.0)) {}

void ScaledClock::advanceLocked(std::chrono::steady_clock::time_point now) const {
    const auto elapsedUs = std::chrono::duration_cast<std::chrono::microseconds>(now - lastRealTime_).count();
    if (elapsedUs > 0) {
        virtualTimeMs_ += (static_cast<double>(elapsedUs) / 1000.0) * scale_;
        lastRealTime_ = now;
    }
}

hal::Milliseconds ScaledClock::nowMs() const {
    std::lock_guard<std::mutex> lock(mutex_);
    advanceLocked(std::chrono::steady_clock::now());
    return static_cast<hal::Milliseconds>(virtualTimeMs_);
}

void ScaledClock::setTimeScale(double scale) {
    std::lock_guard<std::mutex> lock(mutex_);
    advanceLocked(std::chrono::steady_clock::now());
    scale_ = std::clamp(scale, 0.1, 1000.0);
}

double ScaledClock::timeScale() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return scale_;
}

}  // namespace fridge::services
