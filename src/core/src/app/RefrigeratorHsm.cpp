#include "fridge/app/RefrigeratorHsm.h"

#include <algorithm>
#include <vector>

namespace fridge::app {

RefrigeratorHsm::RefrigeratorHsm(hal::ISensorHal& sensorHal,
                                 hal::IActuatorHal& actuatorHal,
                                 hal::IClock& clock,
                                 RefrigeratorConfig config)
    : ActiveObject(64),
      sensorHal_(sensorHal),
      actuatorHal_(actuatorHal),
      clock_(clock),
      config_(config),
      ntcConverter_(config_.ntcParams),
      faultManager_(config_.faultConfig),
      userFridgeSetpointC_(config_.normalFridgeSetpointC),
      userFreezerSetpointC_(config_.normalFreezerSetpointC) {
    snapshot_.fridgeSetpointC = userFridgeSetpointC_;
    snapshot_.freezerSetpointC = userFreezerSetpointC_;
    snapshot_.defrostIntervalMs = config_.defrostIntervalRuntimeMs;
}

RefrigeratorHsm::~RefrigeratorHsm() {
    stop();
}

void RefrigeratorHsm::setSnapshotCallback(SnapshotCallback callback) {
    std::lock_guard<std::mutex> lock(snapshotMutex_);
    snapshotCallback_ = std::move(callback);
}

RefrigeratorSnapshot RefrigeratorHsm::getSnapshot() const {
    std::lock_guard<std::mutex> lock(snapshotMutex_);
    return snapshot_;
}

HsmState RefrigeratorHsm::currentState() const {
    std::lock_guard<std::mutex> lock(snapshotMutex_);
    return snapshot_.hsmState;
}

DoorState RefrigeratorHsm::currentDoorState() const {
    std::lock_guard<std::mutex> lock(snapshotMutex_);
    return snapshot_.doorState;
}

void RefrigeratorHsm::dispatch(const bsw::Event& event) {
    const hal::Milliseconds nowMs = (event.timestampMs > 0) ? event.timestampMs : clock_.nowMs();

    switch (event.signal) {
        case bsw::Signal::Init:
            handleInit(nowMs);
            break;

        case bsw::Signal::Tick:
            handleTick(nowMs);
            break;

        case bsw::Signal::SetNormalMode:
        case bsw::Signal::SetEcoMode:
        case bsw::Signal::SetSuperFreezeMode:
        case bsw::Signal::ForceDefrost:
        case bsw::Signal::UpdateSetpoints:
            handleModeCommand(event, nowMs);
            break;

        case bsw::Signal::DoorOpened:
        case bsw::Signal::DoorClosed:
        case bsw::Signal::DoorAlarmTimeout:
        case bsw::Signal::SuperFreezeTimeout:
        case bsw::Signal::DefrostMaxTimeout:
        case bsw::Signal::DripDrainTimeout:
        case bsw::Signal::AntiShortCycleElapsed:
        case bsw::Signal::SafeModeDutyTimeout:
        case bsw::Signal::CriticalSensorFault:
        case bsw::Signal::EvapSensorFault:
        case bsw::Signal::FaultsCleared:
            handleInternalEvent(event, nowMs);
            break;

        case bsw::Signal::Shutdown:
            timerService_.cancelAll();
            desiredCompressorOn_ = false;
            appliedActuators_ = hal::ActuatorStates{};
            actuatorHal_.setDefrostHeater(false);
            actuatorHal_.setEvaporatorFan(false);
            actuatorHal_.setCompressor(false);
            actuatorHal_.setBuzzer(false);
            break;
    }
}

void RefrigeratorHsm::handleInit(hal::Milliseconds nowMs) {
    state_ = HsmState::NormalCooling;
    savedBaseMode_ = BaseCoolingMode::Normal;
    doorState_ = DoorState::Closed;
    appliedActuators_ = hal::ActuatorStates{};
    actuatorHal_.setDefrostHeater(false);
    actuatorHal_.setEvaporatorFan(false);
    actuatorHal_.setCompressor(false);
    actuatorHal_.setBuzzer(false);
    publishSnapshot(nowMs);
}

void RefrigeratorHsm::handleTick(hal::Milliseconds nowMs) {
    // 1. Update accumulated compressor runtime before evaluating new transitions.
    updateCompressorRuntime(nowMs);

    // 2. Sample all 12-bit ADC channels and convert NTC resistance to Celsius.
    const uint16_t fridgeAdc = sensorHal_.readAdc(hal::AdcChannel::FridgeNtc);
    const uint16_t freezerAdc = sensorHal_.readAdc(hal::AdcChannel::FreezerNtc);
    const uint16_t evapAdc = sensorHal_.readAdc(hal::AdcChannel::EvapNtc);

    fridgeReading_ = ntcConverter_.adcToCelsius(fridgeAdc);
    freezerReading_ = ntcConverter_.adcToCelsius(freezerAdc);
    evapReading_ = ntcConverter_.adcToCelsius(evapAdc);
    hasSensorSample_ = true;

    // 3. Update debounced diagnostics (over-temp suppressed during defrost).
    const bool defrostActive = (state_ == HsmState::DefrostHeating || state_ == HsmState::DefrostDrip);
    const bool prevCriticalFault = faultManager_.hasCriticalSensorFault();
    const bool prevEvapFault = faultManager_.hasEvapSensorFault();

    faultManager_.update(fridgeReading_, freezerReading_, evapReading_, defrostActive, nowMs);

    const bool currCriticalFault = faultManager_.hasCriticalSensorFault();
    const bool currEvapFault = faultManager_.hasEvapSensorFault();

    if (currCriticalFault && !prevCriticalFault) {
        handleInternalEvent(bsw::Event{bsw::Signal::CriticalSensorFault, 0.0, 0.0, nowMs}, nowMs);
    } else if (!currCriticalFault && prevCriticalFault) {
        handleInternalEvent(bsw::Event{bsw::Signal::FaultsCleared, 0.0, 0.0, nowMs}, nowMs);
    }

    if (currEvapFault && !prevEvapFault) {
        handleInternalEvent(bsw::Event{bsw::Signal::EvapSensorFault, 0.0, 0.0, nowMs}, nowMs);
    }

    // 4. Read and debounce magnetic door reed switch (orthogonal region).
    updateDoorMonitor(sensorHal_.isDoorOpen(), nowMs);

    // 5. Process cooperative software timers and dispatch expired events in RTC order.
    const std::vector<bsw::Event> expiredTimers = timerService_.processTick(nowMs);
    for (const bsw::Event& timerEvent : expiredTimers) {
        handleInternalEvent(timerEvent, nowMs);
    }

    // 6. State-specific cyclic checks.
    if (state_ == HsmState::DefrostHeating) {
        // Primary termination: evaporator coil warmed above melt threshold.
        // If evaporator NTC is faulted, this guard is disabled and the 30-min backup
        // timer (DefrostMaxTimeout) safely terminates heating instead.
        if (evapReading_.status == bsw::NtcStatus::Ok &&
            evapReading_.tempC >= config_.defrostTerminateEvapTempC) {
            enterDefrostDrip(nowMs);
        }
    } else if (state_ == HsmState::NormalCooling ||
               state_ == HsmState::EcoMode ||
               state_ == HsmState::SuperFreeze) {
        // Automatic defrost triggered by accumulated compressor runtime.
        if (accumulatedCompressorMs_ >= config_.defrostIntervalRuntimeMs) {
            enterDefrostHeating(nowMs);
        } else {
            evaluateCoolingDemand();
        }
    }

    // 7. Apply centralized safety interlocks to physical actuators and publish snapshot.
    applyActuators(nowMs);
    publishSnapshot(nowMs);
}

void RefrigeratorHsm::handleModeCommand(const bsw::Event& event, hal::Milliseconds nowMs) {
    // Ignore mode changes when in FaultSafeMode except updating stored setpoints.
    if (event.signal == bsw::Signal::UpdateSetpoints) {
        userFridgeSetpointC_ = std::clamp(event.valueA, config_.normalFridgeMinC, config_.normalFridgeMaxC);
        userFreezerSetpointC_ = std::clamp(event.valueB, config_.normalFreezerMinC, config_.normalFreezerMaxC);
        if (state_ == HsmState::NormalCooling) {
            evaluateCoolingDemand();
            applyActuators(nowMs);
        }
        publishSnapshot(nowMs);
        return;
    }

    const bool inSafeMode = (state_ == HsmState::FaultSafeOff || state_ == HsmState::FaultSafeOn);
    const bool inDefrost = (state_ == HsmState::DefrostHeating || state_ == HsmState::DefrostDrip);

    switch (event.signal) {
        case bsw::Signal::SetNormalMode:
            if (inSafeMode) {
                savedBaseMode_ = BaseCoolingMode::Normal;
            } else if (inDefrost) {
                savedBaseMode_ = BaseCoolingMode::Normal;
            } else {
                enterCoolingMode(BaseCoolingMode::Normal, nowMs);
            }
            break;

        case bsw::Signal::SetEcoMode:
            if (inSafeMode) {
                savedBaseMode_ = BaseCoolingMode::Eco;
            } else if (inDefrost) {
                savedBaseMode_ = BaseCoolingMode::Eco;
            } else {
                enterCoolingMode(BaseCoolingMode::Eco, nowMs);
            }
            break;

        case bsw::Signal::SetSuperFreezeMode:
            if (!inSafeMode && !inDefrost && state_ != HsmState::SuperFreeze) {
                enterSuperFreeze(nowMs);
            }
            break;

        case bsw::Signal::ForceDefrost:
            if (!inSafeMode && !inDefrost) {
                enterDefrostHeating(nowMs);
            }
            break;

        default:
            break;
    }

    applyActuators(nowMs);
    publishSnapshot(nowMs);
}

void RefrigeratorHsm::handleInternalEvent(const bsw::Event& event, hal::Milliseconds nowMs) {
    switch (event.signal) {
        // ── Orthogonal DoorMonitor region ──────────────────────────────────
        case bsw::Signal::DoorOpened:
            if (doorState_ == DoorState::Closed) {
                doorState_ = DoorState::OpenGrace;
                doorOpenSinceMs_ = nowMs;
                timerService_.startOneShot(bsw::TimerId::DoorOpenAlarm,
                                           config_.doorAlarmDelayMs,
                                           bsw::Signal::DoorAlarmTimeout,
                                           nowMs);
            }
            break;

        case bsw::Signal::DoorClosed:
            if (doorState_ != DoorState::Closed) {
                doorState_ = DoorState::Closed;
                doorOpenSinceMs_ = 0;
                timerService_.cancel(bsw::TimerId::DoorOpenAlarm);
            }
            break;

        case bsw::Signal::DoorAlarmTimeout:
            if (doorState_ == DoorState::OpenGrace) {
                doorState_ = DoorState::OpenAlarm;
            }
            break;

        // ── Thermal HSM timers ─────────────────────────────────────────────
        case bsw::Signal::SuperFreezeTimeout:
            if (state_ == HsmState::SuperFreeze) {
                enterCoolingMode(savedBaseMode_, nowMs);
            }
            break;

        case bsw::Signal::DefrostMaxTimeout:
            if (state_ == HsmState::DefrostHeating) {
                enterDefrostDrip(nowMs);
            }
            break;

        case bsw::Signal::DripDrainTimeout:
            if (state_ == HsmState::DefrostDrip) {
                accumulatedCompressorMs_ = 0;
                enterCoolingMode(savedBaseMode_, nowMs);
            }
            break;

        case bsw::Signal::AntiShortCycleElapsed:
            // If FaultSafeOff was waiting on anti-short-cycle protection before
            // starting its limp-home ON window, transition immediately now.
            if (state_ == HsmState::FaultSafeOff && safeModeWaitingForAsc_) {
                safeModeWaitingForAsc_ = false;
                enterFaultSafeOn(nowMs);
            }
            break;

        case bsw::Signal::SafeModeDutyTimeout:
            if (state_ == HsmState::FaultSafeOff) {
                if (isCompressorAllowedToStart(nowMs)) {
                    enterFaultSafeOn(nowMs);
                } else {
                    // Safety priority: wait until AntiShortCycleElapsed fires.
                    safeModeWaitingForAsc_ = true;
                }
            } else if (state_ == HsmState::FaultSafeOn) {
                enterFaultSafeOff(nowMs);
            }
            break;

        // ── Diagnostics transitions ────────────────────────────────────────
        case bsw::Signal::CriticalSensorFault:
            if (state_ != HsmState::FaultSafeOff && state_ != HsmState::FaultSafeOn) {
                if (state_ == HsmState::NormalCooling) {
                    savedBaseMode_ = BaseCoolingMode::Normal;
                } else if (state_ == HsmState::EcoMode) {
                    savedBaseMode_ = BaseCoolingMode::Eco;
                }
                exitActiveModeTimers();
                enterFaultSafeOff(nowMs);
            }
            break;

        case bsw::Signal::EvapSensorFault:
            // Logged in FaultManager as warning DTC. System stays operational;
            // defrost relies on the backup thermal timeout instead of evap NTC.
            break;

        case bsw::Signal::FaultsCleared:
            if (state_ == HsmState::FaultSafeOff || state_ == HsmState::FaultSafeOn) {
                timerService_.cancel(bsw::TimerId::SafeModeDuty);
                safeModeWaitingForAsc_ = false;
                enterCoolingMode(savedBaseMode_, nowMs);
            }
            break;

        default:
            break;
    }
}

void RefrigeratorHsm::enterCoolingMode(BaseCoolingMode mode, hal::Milliseconds nowMs) {
    (void)nowMs;
    exitActiveModeTimers();
    savedBaseMode_ = mode;
    state_ = (mode == BaseCoolingMode::Eco) ? HsmState::EcoMode : HsmState::NormalCooling;
    superFreezeCoolingActive_ = false;
    evaluateCoolingDemand();
}

void RefrigeratorHsm::enterSuperFreeze(hal::Milliseconds nowMs) {
    if (state_ == HsmState::NormalCooling) {
        savedBaseMode_ = BaseCoolingMode::Normal;
    } else if (state_ == HsmState::EcoMode) {
        savedBaseMode_ = BaseCoolingMode::Eco;
    }

    exitActiveModeTimers();
    state_ = HsmState::SuperFreeze;
    superFreezeCoolingActive_ = true;
    desiredCompressorOn_ = true;

    timerService_.startOneShot(bsw::TimerId::SuperFreeze,
                               config_.superFreezeDurationMs,
                               bsw::Signal::SuperFreezeTimeout,
                               nowMs);
    evaluateCoolingDemand();
}

void RefrigeratorHsm::enterDefrostHeating(hal::Milliseconds nowMs) {
    if (state_ == HsmState::NormalCooling) {
        savedBaseMode_ = BaseCoolingMode::Normal;
    } else if (state_ == HsmState::EcoMode) {
        savedBaseMode_ = BaseCoolingMode::Eco;
    }

    exitActiveModeTimers();
    state_ = HsmState::DefrostHeating;
    desiredCompressorOn_ = false;
    superFreezeCoolingActive_ = false;

    timerService_.startOneShot(bsw::TimerId::DefrostHeatingMax,
                               config_.defrostMaxHeatingMs,
                               bsw::Signal::DefrostMaxTimeout,
                               nowMs);
}

void RefrigeratorHsm::enterDefrostDrip(hal::Milliseconds nowMs) {
    timerService_.cancel(bsw::TimerId::DefrostHeatingMax);
    state_ = HsmState::DefrostDrip;
    desiredCompressorOn_ = false;

    timerService_.startOneShot(bsw::TimerId::DefrostDrip,
                               config_.defrostDripMs,
                               bsw::Signal::DripDrainTimeout,
                               nowMs);
}

void RefrigeratorHsm::enterFaultSafeOff(hal::Milliseconds nowMs) {
    timerService_.cancel(bsw::TimerId::SafeModeDuty);
    state_ = HsmState::FaultSafeOff;
    desiredCompressorOn_ = false;
    safeModeWaitingForAsc_ = false;

    timerService_.startOneShot(bsw::TimerId::SafeModeDuty,
                               config_.safeModeOffMs,
                               bsw::Signal::SafeModeDutyTimeout,
                               nowMs);
}

void RefrigeratorHsm::enterFaultSafeOn(hal::Milliseconds nowMs) {
    timerService_.cancel(bsw::TimerId::SafeModeDuty);
    state_ = HsmState::FaultSafeOn;
    desiredCompressorOn_ = true;
    safeModeWaitingForAsc_ = false;

    timerService_.startOneShot(bsw::TimerId::SafeModeDuty,
                               config_.safeModeOnMs,
                               bsw::Signal::SafeModeDutyTimeout,
                               nowMs);
}

void RefrigeratorHsm::exitActiveModeTimers() {
    timerService_.cancel(bsw::TimerId::SuperFreeze);
    timerService_.cancel(bsw::TimerId::DefrostHeatingMax);
    timerService_.cancel(bsw::TimerId::DefrostDrip);
    timerService_.cancel(bsw::TimerId::SafeModeDuty);
    safeModeWaitingForAsc_ = false;
}

void RefrigeratorHsm::updateDoorMonitor(bool rawDoorOpen, hal::Milliseconds nowMs) {
    if (rawDoorOpen != rawDoorStatePrev_) {
        rawDoorStatePrev_ = rawDoorOpen;
        doorDebouncePending_ = true;
        doorDebounceStartMs_ = nowMs;
    }

    if (doorDebouncePending_ &&
        (nowMs - doorDebounceStartMs_) >= config_.doorDebounceMs) {
        doorDebouncePending_ = false;
        if (rawDoorStatePrev_ != debouncedDoorOpen_) {
            debouncedDoorOpen_ = rawDoorStatePrev_;
            if (debouncedDoorOpen_) {
                handleInternalEvent(bsw::Event{bsw::Signal::DoorOpened, 0.0, 0.0, nowMs}, nowMs);
            } else {
                handleInternalEvent(bsw::Event{bsw::Signal::DoorClosed, 0.0, 0.0, nowMs}, nowMs);
            }
        }
    }
}

void RefrigeratorHsm::evaluateCoolingDemand() {
    // Do not latch cooling demand before the first real ADC sample has been acquired.
    if (!hasSensorSample_) {
        desiredCompressorOn_ = false;
        return;
    }

    // Hysteresis prevents rapid compressor cycling around the setpoint:
    //   turn ON  when temp >= setpoint + hysteresis
    //   turn OFF when temp <= setpoint - hysteresis
    //   hold current latch inside the deadband.
    if (state_ == HsmState::SuperFreeze) {
        if (freezerReading_.status == bsw::NtcStatus::Ok) {
            if (freezerReading_.tempC <= config_.superFreezeFreezerFloorC) {
                superFreezeCoolingActive_ = false;
            } else if (freezerReading_.tempC >=
                       config_.superFreezeFreezerFloorC + config_.superFreezeFreezerHysteresisC) {
                superFreezeCoolingActive_ = true;
            }
        }
        desiredCompressorOn_ = superFreezeCoolingActive_;
        return;
    }

    const double fridgeSp = activeFridgeSetpoint();
    const double freezerSp = activeFreezerSetpoint();
    const double fridgeHyst = (state_ == HsmState::EcoMode)
                                  ? config_.ecoFridgeHysteresisC
                                  : config_.normalFridgeHysteresisC;
    const double freezerHyst = (state_ == HsmState::EcoMode)
                                   ? config_.ecoFreezerHysteresisC
                                   : config_.normalFreezerHysteresisC;

    if (fridgeReading_.status == bsw::NtcStatus::Ok) {
        if (fridgeReading_.tempC >= (fridgeSp + fridgeHyst)) {
            fridgeNeedsCooling_ = true;
        } else if (fridgeReading_.tempC <= (fridgeSp - fridgeHyst)) {
            fridgeNeedsCooling_ = false;
        }
    }

    if (freezerReading_.status == bsw::NtcStatus::Ok) {
        if (freezerReading_.tempC >= (freezerSp + freezerHyst)) {
            freezerNeedsCooling_ = true;
        } else if (freezerReading_.tempC <= (freezerSp - freezerHyst)) {
            freezerNeedsCooling_ = false;
        }
    }

    desiredCompressorOn_ = fridgeNeedsCooling_ || freezerNeedsCooling_;
}

void RefrigeratorHsm::updateCompressorRuntime(hal::Milliseconds nowMs) {
    if (!hasTickedOnce_) {
        hasTickedOnce_ = true;
        lastTickMs_ = nowMs;
        return;
    }

    const hal::Milliseconds dtMs = std::max<hal::Milliseconds>(0, nowMs - lastTickMs_);
    lastTickMs_ = nowMs;

    if (appliedActuators_.compressor) {
        accumulatedCompressorMs_ += dtMs;
    }
}

bool RefrigeratorHsm::isCompressorAllowedToStart(hal::Milliseconds nowMs) const {
    if (!hasCompressorRunOnce_) {
        return true;  // First cold boot start is allowed immediately.
    }
    return (nowMs - lastCompressorStopMs_) >= config_.minCompressorOffMs;
}

bool RefrigeratorHsm::isCompressorAllowedToStop(hal::Milliseconds nowMs) const {
    return (nowMs - lastCompressorStartMs_) >= config_.minCompressorOnMs;
}

void RefrigeratorHsm::applyActuators(hal::Milliseconds nowMs) {
    const bool safetyOverrideOff =
        (state_ == HsmState::DefrostHeating ||
         state_ == HsmState::DefrostDrip ||
         state_ == HsmState::FaultSafeOff);

    // 1. Defrost heater: strictly allowed only in DefrostHeating and mutually
    //    exclusive with compressor and fan.
    const bool nextHeater = (state_ == HsmState::DefrostHeating);

    // 2. Compressor relay gate: enforces anti-short-cycle (min OFF-time) and
    //    anti-chatter (min ON-time unless overridden by defrost or fault-safe OFF).
    bool nextCompressor = appliedActuators_.compressor;
    antiShortCycleBlocked_ = false;

    if (nextHeater || safetyOverrideOff) {
        nextCompressor = false;
    } else if (desiredCompressorOn_ && !appliedActuators_.compressor) {
        if (isCompressorAllowedToStart(nowMs)) {
            nextCompressor = true;
        } else {
            nextCompressor = false;
            antiShortCycleBlocked_ = true;
        }
    } else if (!desiredCompressorOn_ && appliedActuators_.compressor) {
        if (isCompressorAllowedToStop(nowMs)) {
            nextCompressor = false;
        } else {
            nextCompressor = true;  // Hold ON until min ON-time elapses.
        }
    }

    // Track compressor state transitions for anti-short-cycle protection.
    if (nextCompressor && !appliedActuators_.compressor) {
        lastCompressorStartMs_ = nowMs;
        timerService_.cancel(bsw::TimerId::AntiShortCycle);
    } else if (!nextCompressor && appliedActuators_.compressor) {
        hasCompressorRunOnce_ = true;
        lastCompressorStopMs_ = nowMs;
        timerService_.startOneShot(bsw::TimerId::AntiShortCycle,
                                   config_.minCompressorOffMs,
                                   bsw::Signal::AntiShortCycleElapsed,
                                   nowMs);
    }

    // 3. Evaporator fan: runs with compressor, immediately paused when door is open
    //    or during defrost/fault-off.
    const bool doorIsOpen = (doorState_ != DoorState::Closed);
    const bool nextFan = nextCompressor && !doorIsOpen && !nextHeater;

    // 4. Piezo buzzer: active during DoorOpenAlarm.
    const bool nextBuzzer = (doorState_ == DoorState::OpenAlarm);

    // Safe ordering: de-energize conflicting actuators before energizing heater/compressor.
    if (nextHeater && !appliedActuators_.defrostHeater) {
        actuatorHal_.setCompressor(false);
        actuatorHal_.setEvaporatorFan(false);
        actuatorHal_.setDefrostHeater(true);
    } else {
        if (!nextHeater) {
            actuatorHal_.setDefrostHeater(false);
        }
        actuatorHal_.setCompressor(nextCompressor);
        actuatorHal_.setEvaporatorFan(nextFan);
    }
    actuatorHal_.setBuzzer(nextBuzzer);

    appliedActuators_.compressor = nextCompressor;
    appliedActuators_.evaporatorFan = nextFan;
    appliedActuators_.defrostHeater = nextHeater;
    appliedActuators_.buzzer = nextBuzzer;
}

void RefrigeratorHsm::publishSnapshot(hal::Milliseconds nowMs) {
    RefrigeratorSnapshot snap;
    snap.hsmState = state_;
    snap.doorState = doorState_;

    snap.fridgeTempC = fridgeReading_.tempC;
    snap.freezerTempC = freezerReading_.tempC;
    snap.evapTempC = evapReading_.tempC;
    snap.fridgeSensorStatus = fridgeReading_.status;
    snap.freezerSensorStatus = freezerReading_.status;
    snap.evapSensorStatus = evapReading_.status;
    snap.fridgeRawAdc = fridgeReading_.rawAdc;
    snap.freezerRawAdc = freezerReading_.rawAdc;
    snap.evapRawAdc = evapReading_.rawAdc;

    snap.fridgeSetpointC = activeFridgeSetpoint();
    snap.freezerSetpointC = activeFreezerSetpoint();
    snap.actuators = appliedActuators_;

    snap.antiShortCycleBlocked = antiShortCycleBlocked_;
    snap.antiShortCycleRemainingMs = timerService_.remainingMs(bsw::TimerId::AntiShortCycle, nowMs);
    snap.doorOpenElapsedMs = (doorState_ != DoorState::Closed)
                                 ? std::max<hal::Milliseconds>(0, nowMs - doorOpenSinceMs_)
                                 : 0;
    snap.accumulatedCompressorMs = accumulatedCompressorMs_;
    snap.defrostIntervalMs = config_.defrostIntervalRuntimeMs;
    snap.superFreezeRemainingMs = timerService_.remainingMs(bsw::TimerId::SuperFreeze, nowMs);
    snap.defrostRemainingMs = (state_ == HsmState::DefrostHeating)
                                  ? timerService_.remainingMs(bsw::TimerId::DefrostHeatingMax, nowMs)
                                  : timerService_.remainingMs(bsw::TimerId::DefrostDrip, nowMs);
    snap.safeModeRemainingMs = timerService_.remainingMs(bsw::TimerId::SafeModeDuty, nowMs);

    snap.hasCriticalFault = faultManager_.hasCriticalSensorFault();
    snap.activeFaults = faultManager_.activeFaults();
    snap.timestampMs = nowMs;

    SnapshotCallback callbackCopy;
    {
        std::lock_guard<std::mutex> lock(snapshotMutex_);
        snapshot_ = snap;
        callbackCopy = snapshotCallback_;
    }

    // Invoke observer outside mutex to avoid deadlocks if observer queries getters.
    if (callbackCopy) {
        callbackCopy(snap);
    }
}

double RefrigeratorHsm::activeFridgeSetpoint() const {
    return (state_ == HsmState::EcoMode) ? config_.ecoFridgeSetpointC : userFridgeSetpointC_;
}

double RefrigeratorHsm::activeFreezerSetpoint() const {
    return (state_ == HsmState::EcoMode) ? config_.ecoFreezerSetpointC : userFreezerSetpointC_;
}

}  // namespace fridge::app
