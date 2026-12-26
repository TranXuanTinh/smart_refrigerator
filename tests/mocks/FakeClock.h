#pragma once

#include "fridge/hal/IClock.h"

namespace fridge::testing {

/// Deterministic controllable clock for unit tests.
class FakeClock final : public hal::IClock {
public:
    explicit FakeClock(hal::Milliseconds initialMs = 1000) : nowMs_(initialMs) {}

    [[nodiscard]] hal::Milliseconds nowMs() const override { return nowMs_; }

    void advanceMs(hal::Milliseconds deltaMs) { nowMs_ += deltaMs; }
    void setMs(hal::Milliseconds ms) { nowMs_ = ms; }

private:
    hal::Milliseconds nowMs_{0};
};

}  // namespace fridge::testing
