#pragma once

#include "fridge/bsw/NtcConverter.h"
#include "fridge/hal/IClock.h"

#include <array>
#include <cstdint>
#include <vector>

namespace fridge::bsw {

/// Diagnostic Trouble Codes (DTCs) tracked by FaultManager.
enum class FaultCode : uint8_t {
    FridgeNtcOpen = 0,
    FridgeNtcShort,
    FreezerNtcOpen,
    FreezerNtcShort,
    EvapNtcOpen,
    EvapNtcShort,
    FridgeOverTemp,
    FreezerOverTemp,
    Count
};

[[nodiscard]] const char* faultCodeToString(FaultCode code);

struct FaultConfig {
    uint8_t debounceSamples{3};                   // Consecutive fault samples before asserting DTC
    double fridgeOverTempC{12.0};                 // Warning threshold above normal food-safe range
    double freezerOverTempC{-10.0};               // Warning threshold above frozen-safe range
    double overTempHysteresisC{1.5};              // Clear margin below threshold
    hal::Milliseconds overTempGraceMs{10 * 60 * 1000};  // 10 min sustained duration
};

/// Diagnostics & Fault Manager (BSW layer).
///
/// Embedded reliability features:
/// - Debounces transient ADC glitches (EMI spikes) requiring `debounceSamples`
///   consecutive out-of-range readings before latching a sensor DTC.
/// - Distinguishes safety-critical compartment sensor faults (trigger FaultSafeMode)
///   from evaporator coil sensor faults (degrade defrost to timer-only backup).
/// - Suppresses over-temperature warnings during defrost cycles so expected
///   defrost warming does not cause nuisance alarms.
class FaultManager {
public:
    explicit FaultManager(FaultConfig config = {});

    /// Updates sensor and over-temperature diagnostics for one control tick.
    void update(const NtcReading& fridge,
                const NtcReading& freezer,
                const NtcReading& evap,
                bool defrostActive,
                hal::Milliseconds nowMs);

    [[nodiscard]] bool isActive(FaultCode code) const;
    [[nodiscard]] bool hasCriticalSensorFault() const;
    [[nodiscard]] bool hasEvapSensorFault() const;
    [[nodiscard]] bool hasAnyFault() const;
    [[nodiscard]] std::vector<FaultCode> activeFaults() const;

    void reset();

private:
    struct DebounceEntry {
        bool latched{false};
        uint8_t faultCount{0};
        uint8_t clearCount{0};
    };

    void updateDebounced(FaultCode code, bool conditionActive);
    void updateOverTemp(FaultCode code,
                        bool validTemp,
                        double tempC,
                        double thresholdC,
                        bool defrostActive,
                        hal::Milliseconds nowMs,
                        hal::Milliseconds& startMs,
                        bool& timerRunning);

    FaultConfig config_;
    std::array<DebounceEntry, static_cast<std::size_t>(FaultCode::Count)> entries_{};
    hal::Milliseconds fridgeOverTempStartMs_{0};
    bool fridgeOverTempTimerRunning_{false};
    hal::Milliseconds freezerOverTempStartMs_{0};
    bool freezerOverTempTimerRunning_{false};
};

}  // namespace fridge::bsw
