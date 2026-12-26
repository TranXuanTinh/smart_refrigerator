#pragma once

#include <cstdint>

namespace fridge::hal {

/// Analog input channels corresponding to MCU ADC pins (see docs/ARCHITECTURE.md).
enum class AdcChannel : uint8_t {
    FridgeNtc = 0,   // PA0 / ADC1_IN0
    FreezerNtc = 1,  // PA1 / ADC1_IN1
    EvapNtc = 2      // PA2 / ADC1_IN2
};

/// Current commanded state of all discrete digital outputs.
struct ActuatorStates {
    bool compressor{false};     // PC0 / DOUT_COMP_RLY
    bool evaporatorFan{false};  // PC1 / DOUT_EVAP_FAN
    bool defrostHeater{false};  // PC2 / DOUT_DEFROST_HTR
    bool buzzer{false};         // PC3 / DOUT_BUZZER
};

/// Fault injection modes used by the simulator and hardware-in-the-loop tests.
enum class SensorFaultInjection : uint8_t {
    None = 0,
    OpenCircuit = 1,  // Simulates disconnected thermistor (ADC -> 4095)
    ShortToGnd = 2    // Simulates shorted thermistor (ADC -> 0)
};

}  // namespace fridge::hal
