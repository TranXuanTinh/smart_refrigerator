#pragma once

#include <cstdint>

namespace fridge::bsw {

/// Strongly-typed signal identifiers processed by the Refrigerator Active Object.
enum class Signal : uint16_t {
    Init = 0,
    Tick,

    // User / HMI commands
    SetNormalMode,
    SetEcoMode,
    SetSuperFreezeMode,
    ForceDefrost,
    UpdateSetpoints,

    // Hardware / Debounced sensor events
    DoorOpened,
    DoorClosed,

    // Software timer expiry events
    DoorAlarmTimeout,
    SuperFreezeTimeout,
    DefrostMaxTimeout,
    DripDrainTimeout,
    AntiShortCycleElapsed,
    SafeModeDutyTimeout,

    // Diagnostics / fault events
    CriticalSensorFault,
    EvapSensorFault,
    FaultsCleared,

    // Lifecycle
    Shutdown
};

/// Lightweight fixed-size event passed through EventQueue (zero heap allocation).
struct Event {
    Signal signal{Signal::Tick};
    double valueA{0.0};   // e.g., fridge setpoint (C)
    double valueB{0.0};   // e.g., freezer setpoint (C)
    int64_t timestampMs{0};
};

}  // namespace fridge::bsw
