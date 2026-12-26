#pragma once

#include "fridge/bsw/FaultManager.h"
#include "fridge/bsw/NtcConverter.h"
#include "fridge/hal/HalTypes.h"
#include "fridge/hal/IClock.h"

#include <vector>

namespace fridge::app {

/// Leaf states of the primary thermal/operational HSM.
enum class HsmState : uint8_t {
    NormalCooling = 0,
    EcoMode,
    SuperFreeze,
    DefrostHeating,
    DefrostDrip,
    FaultSafeOff,
    FaultSafeOn
};

/// States of the orthogonal Door & Alarm monitor region.
enum class DoorState : uint8_t {
    Closed = 0,
    OpenGrace,
    OpenAlarm
};

[[nodiscard]] inline const char* stateToString(HsmState state) {
    switch (state) {
        case HsmState::NormalCooling:  return "Normal Cooling";
        case HsmState::EcoMode:        return "Eco Mode";
        case HsmState::SuperFreeze:    return "Super Freeze";
        case HsmState::DefrostHeating: return "Defrost Heating";
        case HsmState::DefrostDrip:    return "Defrost Drip";
        case HsmState::FaultSafeOff:   return "Fault Safe (OFF)";
        case HsmState::FaultSafeOn:    return "Fault Safe (ON)";
    }
    return "Unknown";
}

[[nodiscard]] inline const char* doorStateToString(DoorState state) {
    switch (state) {
        case DoorState::Closed:    return "Closed";
        case DoorState::OpenGrace: return "Open (Grace)";
        case DoorState::OpenAlarm: return "ALARM: Door Open";
    }
    return "Unknown";
}

/// Immutable telemetry snapshot marshaled from the Core Active Object to UI/observers.
struct RefrigeratorSnapshot {
    HsmState hsmState{HsmState::NormalCooling};
    DoorState doorState{DoorState::Closed};

    // Sensor readings & health
    double fridgeTempC{4.0};
    double freezerTempC{-18.0};
    double evapTempC{-18.0};
    bsw::NtcStatus fridgeSensorStatus{bsw::NtcStatus::Ok};
    bsw::NtcStatus freezerSensorStatus{bsw::NtcStatus::Ok};
    bsw::NtcStatus evapSensorStatus{bsw::NtcStatus::Ok};
    uint16_t fridgeRawAdc{0};
    uint16_t freezerRawAdc{0};
    uint16_t evapRawAdc{0};

    // Active setpoints (reflecting Eco/Normal adjustments)
    double fridgeSetpointC{4.0};
    double freezerSetpointC{-18.0};

    // Actuators
    hal::ActuatorStates actuators{};

    // Timing & protection diagnostics
    bool antiShortCycleBlocked{false};
    hal::Milliseconds antiShortCycleRemainingMs{0};
    hal::Milliseconds doorOpenElapsedMs{0};
    hal::Milliseconds accumulatedCompressorMs{0};
    hal::Milliseconds defrostIntervalMs{0};
    hal::Milliseconds superFreezeRemainingMs{0};
    hal::Milliseconds defrostRemainingMs{0};
    hal::Milliseconds safeModeRemainingMs{0};

    // Faults
    bool hasCriticalFault{false};
    std::vector<bsw::FaultCode> activeFaults;

    hal::Milliseconds timestampMs{0};
};

}  // namespace fridge::app
