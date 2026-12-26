#include "fridge/services/ThermalPlantSimulator.h"

#include <algorithm>

namespace fridge::services {

std::size_t ThermalPlantSimulator::toIndex(hal::AdcChannel channel) {
    return static_cast<std::size_t>(channel);
}

void ThermalPlantSimulator::step(double dtSec) {
    if (dtSec <= 0.0) {
        return;
    }

    // Sub-step large simulated deltas to keep Euler integration numerically stable.
    constexpr double kMaxSubStepSec = 2.0;
    std::lock_guard<std::mutex> lock(mutex_);

    double remaining = dtSec;
    while (remaining > 0.0) {
        const double h = std::min(remaining, kMaxSubStepSec);
        remaining -= h;

        // Passive insulation heat leak towards ambient (increased dramatically when door is open).
        const double fridgeLeakK = doorOpen_ ? 0.015 : 0.00055;
        const double freezerLeakK = doorOpen_ ? 0.008 : 0.00030;
        const double evapLeakK = 0.0012;

        double dFridge = fridgeLeakK * (ambientTempC_ - fridgeTempC_);
        double dFreezer = freezerLeakK * (ambientTempC_ - freezerTempC_);
        double dEvap = evapLeakK * (freezerTempC_ - evapTempC_);

        // Active cooling when compressor is energized.
        if (actuators_.compressor) {
            const double fanFactor = actuators_.evaporatorFan ? 1.0 : 0.35;
            dEvap -= 0.045;
            // Evaporator draws heat from both compartments when fan circulates cold air.
            dFreezer -= 0.018 * fanFactor;
            dFridge -= 0.016 * fanFactor;
        }

        // Active defrost heater warms the evaporator coil and slightly warms compartments.
        if (actuators_.defrostHeater) {
            dEvap += 0.032;
            dFreezer += 0.0018;
            dFridge += 0.0006;
        }

        fridgeTempC_ = std::clamp(fridgeTempC_ + dFridge * h, -10.0, 50.0);
        freezerTempC_ = std::clamp(freezerTempC_ + dFreezer * h, -32.0, 50.0);
        evapTempC_ = std::clamp(evapTempC_ + dEvap * h, -35.0, 45.0);
    }
}

void ThermalPlantSimulator::setAmbientTempC(double tempC) {
    std::lock_guard<std::mutex> lock(mutex_);
    ambientTempC_ = std::clamp(tempC, 10.0, 45.0);
}

double ThermalPlantSimulator::ambientTempC() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return ambientTempC_;
}

void ThermalPlantSimulator::setDoorOpen(bool open) {
    std::lock_guard<std::mutex> lock(mutex_);
    doorOpen_ = open;
}

bool ThermalPlantSimulator::isDoorOpen() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return doorOpen_;
}

void ThermalPlantSimulator::setSensorFault(hal::AdcChannel channel, hal::SensorFaultInjection fault) {
    std::lock_guard<std::mutex> lock(mutex_);
    faults_[toIndex(channel)] = fault;
}

hal::SensorFaultInjection ThermalPlantSimulator::sensorFault(hal::AdcChannel channel) const {
    std::lock_guard<std::mutex> lock(mutex_);
    return faults_[toIndex(channel)];
}

void ThermalPlantSimulator::resetAllFaults() {
    std::lock_guard<std::mutex> lock(mutex_);
    faults_.fill(hal::SensorFaultInjection::None);
}

void ThermalPlantSimulator::setCompressor(bool on) {
    std::lock_guard<std::mutex> lock(mutex_);
    actuators_.compressor = on;
}

void ThermalPlantSimulator::setEvaporatorFan(bool on) {
    std::lock_guard<std::mutex> lock(mutex_);
    actuators_.evaporatorFan = on;
}

void ThermalPlantSimulator::setDefrostHeater(bool on) {
    std::lock_guard<std::mutex> lock(mutex_);
    actuators_.defrostHeater = on;
}

void ThermalPlantSimulator::setBuzzer(bool on) {
    std::lock_guard<std::mutex> lock(mutex_);
    actuators_.buzzer = on;
}

hal::ActuatorStates ThermalPlantSimulator::actuators() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return actuators_;
}

double ThermalPlantSimulator::trueTempC(hal::AdcChannel channel) const {
    std::lock_guard<std::mutex> lock(mutex_);
    switch (channel) {
        case hal::AdcChannel::FridgeNtc:  return fridgeTempC_;
        case hal::AdcChannel::FreezerNtc: return freezerTempC_;
        case hal::AdcChannel::EvapNtc:    return evapTempC_;
    }
    return 0.0;
}

void ThermalPlantSimulator::setTrueTempC(hal::AdcChannel channel, double tempC) {
    std::lock_guard<std::mutex> lock(mutex_);
    switch (channel) {
        case hal::AdcChannel::FridgeNtc:  fridgeTempC_ = tempC; break;
        case hal::AdcChannel::FreezerNtc: freezerTempC_ = tempC; break;
        case hal::AdcChannel::EvapNtc:    evapTempC_ = tempC; break;
    }
}

}  // namespace fridge::services
