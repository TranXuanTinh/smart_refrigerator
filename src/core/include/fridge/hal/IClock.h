#pragma once

#include <chrono>
#include <cstdint>

namespace fridge::hal {

using Milliseconds = int64_t;

/// Monotonic time source abstraction.
/// Injecting a FakeClock in unit tests lets us verify hours of defrost and
/// anti-short-cycle timing deterministically without sleeping.
class IClock {
public:
    virtual ~IClock() = default;

    [[nodiscard]] virtual Milliseconds nowMs() const = 0;
};

/// Production clock backed by std::chrono::steady_clock.
class SystemClock final : public IClock {
public:
    [[nodiscard]] Milliseconds nowMs() const override {
        const auto now = std::chrono::steady_clock::now().time_since_epoch();
        return std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
    }
};

}  // namespace fridge::hal
