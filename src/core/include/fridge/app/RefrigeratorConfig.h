#pragma once

#include "fridge/bsw/FaultManager.h"
#include "fridge/bsw/NtcConverter.h"
#include "fridge/hal/IClock.h"

namespace fridge::app {

/// Central configuration table for RefrigeratorHsm.
/// Defaults follow realistic household appliance parameters (IEC 60730 / BSH-style),
/// while remaining injectable so unit tests can use short deterministic durations.
struct RefrigeratorConfig {
    // Normal mode setpoints & hysteresis (C)
    double normalFridgeSetpointC{4.0};
    double normalFridgeMinC{2.0};
    double normalFridgeMaxC{8.0};
    double normalFridgeHysteresisC{1.0};

    double normalFreezerSetpointC{-18.0};
    double normalFreezerMinC{-20.0};
    double normalFreezerMaxC{-16.0};
    double normalFreezerHysteresisC{1.5};

    // Eco mode setpoints & hysteresis (C)
    double ecoFridgeSetpointC{6.0};
    double ecoFridgeHysteresisC{1.5};
    double ecoFreezerSetpointC{-16.0};
    double ecoFreezerHysteresisC{2.0};

    // SuperFreeze / FastCool
    double superFreezeFreezerFloorC{-24.0};
    double superFreezeFreezerHysteresisC{1.0};
    double superFreezeFridgeFloorC{1.0};
    hal::Milliseconds superFreezeDurationMs{6LL * 60 * 60 * 1000};  // 6 hours

    // Compressor protection interlocks
    hal::Milliseconds minCompressorOffMs{5LL * 60 * 1000};  // 300 s anti-short-cycle
    hal::Milliseconds minCompressorOnMs{60LL * 1000};       // 60 s anti-chatter

    // Automatic defrost parameters
    hal::Milliseconds defrostIntervalRuntimeMs{8LL * 60 * 60 * 1000};  // 8 h compressor runtime
    double defrostTerminateEvapTempC{8.0};
    hal::Milliseconds defrostMaxHeatingMs{30LL * 60 * 1000};  // 30 min backup safety timeout
    hal::Milliseconds defrostDripMs{5LL * 60 * 1000};         // 5 min drip/drain pause

    // Door switch & alarm
    hal::Milliseconds doorDebounceMs{50};           // 50 ms reed switch debounce
    hal::Milliseconds doorAlarmDelayMs{60LL * 1000};  // 60 s open-door alarm

    // Limp-home duty cycle in FaultSafeMode
    hal::Milliseconds safeModeOnMs{15LL * 60 * 1000};   // 15 min ON
    hal::Milliseconds safeModeOffMs{30LL * 60 * 1000};  // 30 min OFF

    // Sub-module configurations
    bsw::NtcParams ntcParams{};
    bsw::FaultConfig faultConfig{};
};

}  // namespace fridge::app
