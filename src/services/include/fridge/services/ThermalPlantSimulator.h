#pragma once

#include "fridge/hal/HalTypes.h"

#include <array>
#include <mutex>

namespace fridge::services {

/// First-order lumped thermal model of a dual-compartment refrigerator.
/// Thread-safe so the GUI simulation timer and controller Active Object can interact cleanly.
class ThermalPlantSimulator {
public:
    ThermalPlantSimulator() = default;

    /// Advances compartment & evaporator coil temperatures by `dtSec` seconds.
    void step(double dtSec);

    // Environment / fault controls
    void setAmbientTempC(double tempC);
    [[nodiscard]] double ambientTempC() const;

    void setDoorOpen(bool open);
    [[nodiscard]] bool isDoorOpen() const;

    void setSensorFault(hal::AdcChannel channel, hal::SensorFaultInjection fault);
    [[nodiscard]] hal::SensorFaultInjection sensorFault(hal::AdcChannel channel) const;
    void resetAllFaults();

    // Actuator inputs (driven by SimulatedRefrigeratorHal)
    void setCompressor(bool on);
    void setEvaporatorFan(bool on);
    void setDefrostHeater(bool on);
    void setBuzzer(bool on);
    [[nodiscard]] hal::ActuatorStates actuators() const;

    // Ground-truth physical temperatures
    [[nodiscard]] double trueTempC(hal::AdcChannel channel) const;
    void setTrueTempC(hal::AdcChannel channel, double tempC);

private:
    static std::size_t toIndex(hal::AdcChannel channel);

    mutable std::mutex mutex_;
    double ambientTempC_{24.0};
    double fridgeTempC_{6.0};
    double freezerTempC_{-14.0};
    double evapTempC_{-18.0};
    bool doorOpen_{false};

    hal::ActuatorStates actuators_{};
    std::array<hal::SensorFaultInjection, 3> faults_{
        hal::SensorFaultInjection::None,
        hal::SensorFaultInjection::None,
        hal::SensorFaultInjection::None
    };
};

}  // namespace fridge::services
