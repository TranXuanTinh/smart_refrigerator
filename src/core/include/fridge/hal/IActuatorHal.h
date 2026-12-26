#pragma once

namespace fridge::hal {

/// Abstract hardware interface for controlling appliance actuators.
/// Implementations may wrap MCU GPIO/PWM drivers, simulation plants, or test mocks.
class IActuatorHal {
public:
    virtual ~IActuatorHal() = default;

    virtual void setCompressor(bool enabled) = 0;
    virtual void setEvaporatorFan(bool enabled) = 0;
    virtual void setDefrostHeater(bool enabled) = 0;
    virtual void setBuzzer(bool enabled) = 0;
};

}  // namespace fridge::hal
