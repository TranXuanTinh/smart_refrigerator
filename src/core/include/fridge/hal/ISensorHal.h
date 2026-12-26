#pragma once

#include "fridge/hal/HalTypes.h"

#include <cstdint>

namespace fridge::hal {

/// Abstract hardware interface for reading NTC thermistors and the door reed switch.
/// Injected via Dependency Injection so unit tests can substitute GMock implementations.
class ISensorHal {
public:
    virtual ~ISensorHal() = default;

    /// Returns a 12-bit raw ADC sample (0..4095) for the requested NTC channel.
    [[nodiscard]] virtual uint16_t readAdc(AdcChannel channel) const = 0;

    /// Returns true if the magnetic door reed switch indicates the door is open.
    [[nodiscard]] virtual bool isDoorOpen() const = 0;
};

}  // namespace fridge::hal
