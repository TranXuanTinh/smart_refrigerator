#pragma once

#include "fridge/app/RefrigeratorConfig.h"
#include "fridge/app/RefrigeratorSnapshot.h"
#include "fridge/bsw/ActiveObject.h"
#include "fridge/bsw/FaultManager.h"
#include "fridge/bsw/NtcConverter.h"
#include "fridge/bsw/TimerService.h"
#include "fridge/hal/IActuatorHal.h"
#include "fridge/hal/IClock.h"
#include "fridge/hal/ISensorHal.h"

#include <functional>
#include <mutex>

namespace fridge::app {

/// Hierarchical State Machine (HSM) controller executed as a QP-style Active Object.
///
/// Architecture:
/// - Owns an orthogonal thermal HSM (Operational -> {CoolingActive, DefrostCycle} | FaultSafeMode)
///   and a concurrent DoorMonitor region (Closed -> OpenGrace -> OpenAlarm).
/// - All external commands and periodic ticks are serialized through EventQueue so
///   internal state transitions execute Run-to-Completion (RTC) with zero data races.
/// - Hardware access uses injected ISensorHal, IActuatorHal, and IClock interfaces.
class RefrigeratorHsm final : public bsw::ActiveObject {
public:
    using SnapshotCallback = std::function<void(const RefrigeratorSnapshot&)>;

    RefrigeratorHsm(hal::ISensorHal& sensorHal,
                    hal::IActuatorHal& actuatorHal,
                    hal::IClock& clock,
                    RefrigeratorConfig config = {});

    ~RefrigeratorHsm() override;

    /// Registers an observer invoked after each event updates the telemetry snapshot.
    /// Safe to call from another thread; callback must be non-blocking (e.g., queued signal).
    void setSnapshotCallback(SnapshotCallback callback);

    /// Thread-safe snapshot getter for polling consumers.
    [[nodiscard]] RefrigeratorSnapshot getSnapshot() const;

    [[nodiscard]] HsmState currentState() const;
    [[nodiscard]] DoorState currentDoorState() const;
    [[nodiscard]] const RefrigeratorConfig& config() const { return config_; }

protected:
    void dispatch(const bsw::Event& event) override;

private:
    enum class BaseCoolingMode : uint8_t {
        Normal = 0,
        Eco
    };

    // High-level event handlers
    void handleInit(hal::Milliseconds nowMs);
    void handleTick(hal::Milliseconds nowMs);
    void handleModeCommand(const bsw::Event& event, hal::Milliseconds nowMs);
    void handleInternalEvent(const bsw::Event& event, hal::Milliseconds nowMs);

    // State transition helpers (perform exit/entry actions cleanly)
    void enterCoolingMode(BaseCoolingMode mode, hal::Milliseconds nowMs);
    void enterSuperFreeze(hal::Milliseconds nowMs);
    void enterDefrostHeating(hal::Milliseconds nowMs);
    void enterDefrostDrip(hal::Milliseconds nowMs);
    void enterFaultSafeOff(hal::Milliseconds nowMs);
    void enterFaultSafeOn(hal::Milliseconds nowMs);
    void exitActiveModeTimers();

    // Evaluation & safety helpers
    void updateDoorMonitor(bool rawDoorOpen, hal::Milliseconds nowMs);
    void evaluateCoolingDemand();
    void updateCompressorRuntime(hal::Milliseconds nowMs);
    [[nodiscard]] bool isCompressorAllowedToStart(hal::Milliseconds nowMs) const;
    [[nodiscard]] bool isCompressorAllowedToStop(hal::Milliseconds nowMs) const;
    void applyActuators(hal::Milliseconds nowMs);

    // Snapshot publishing
    void publishSnapshot(hal::Milliseconds nowMs);
    [[nodiscard]] double activeFridgeSetpoint() const;
    [[nodiscard]] double activeFreezerSetpoint() const;

    // Injected dependencies (not owned)
    hal::ISensorHal& sensorHal_;
    hal::IActuatorHal& actuatorHal_;
    hal::IClock& clock_;
    RefrigeratorConfig config_;

    // BSW modules
    bsw::NtcConverter ntcConverter_;
    bsw::FaultManager faultManager_;
    bsw::TimerService timerService_;

    // HSM internal state (mutated only inside RTC dispatch())
    HsmState state_{HsmState::NormalCooling};
    BaseCoolingMode savedBaseMode_{BaseCoolingMode::Normal};
    DoorState doorState_{DoorState::Closed};

    // Latest sensor readings
    bool hasSensorSample_{false};
    bsw::NtcReading fridgeReading_{};
    bsw::NtcReading freezerReading_{};
    bsw::NtcReading evapReading_{};

    // User-configurable normal setpoints (clamped to config min/max)
    double userFridgeSetpointC_{4.0};
    double userFreezerSetpointC_{-18.0};

    // Hysteresis demand latches
    bool fridgeNeedsCooling_{false};
    bool freezerNeedsCooling_{false};
    bool superFreezeCoolingActive_{false};
    bool desiredCompressorOn_{false};
    bool antiShortCycleBlocked_{false};
    bool safeModeWaitingForAsc_{false};

    // Applied actuator state & timing bookkeeping
    hal::ActuatorStates appliedActuators_{};
    bool hasTickedOnce_{false};
    hal::Milliseconds lastTickMs_{0};

    bool hasCompressorRunOnce_{false};
    hal::Milliseconds lastCompressorStartMs_{0};
    hal::Milliseconds lastCompressorStopMs_{0};
    hal::Milliseconds accumulatedCompressorMs_{0};

    // Door switch debounce & alarm timing
    bool rawDoorStatePrev_{false};
    bool debouncedDoorOpen_{false};
    bool doorDebouncePending_{false};
    hal::Milliseconds doorDebounceStartMs_{0};
    hal::Milliseconds doorOpenSinceMs_{0};

    // Thread-safe snapshot & observer
    mutable std::mutex snapshotMutex_;
    RefrigeratorSnapshot snapshot_{};
    SnapshotCallback snapshotCallback_{};
};

}  // namespace fridge::app
