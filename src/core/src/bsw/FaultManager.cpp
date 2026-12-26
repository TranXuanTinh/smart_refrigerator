#include "fridge/bsw/FaultManager.h"

namespace fridge::bsw {

const char* faultCodeToString(FaultCode code) {
    switch (code) {
        case FaultCode::FridgeNtcOpen:   return "DTC_01: Fridge NTC Open Circuit";
        case FaultCode::FridgeNtcShort:  return "DTC_02: Fridge NTC Short to GND";
        case FaultCode::FreezerNtcOpen:  return "DTC_03: Freezer NTC Open Circuit";
        case FaultCode::FreezerNtcShort: return "DTC_04: Freezer NTC Short to GND";
        case FaultCode::EvapNtcOpen:     return "DTC_05: Evaporator NTC Open Circuit";
        case FaultCode::EvapNtcShort:    return "DTC_06: Evaporator NTC Short to GND";
        case FaultCode::FridgeOverTemp:  return "DTC_07: Fridge Over-Temperature";
        case FaultCode::FreezerOverTemp: return "DTC_08: Freezer Over-Temperature";
        case FaultCode::Count:           break;
    }
    return "DTC_UNKNOWN";
}

FaultManager::FaultManager(FaultConfig config)
    : config_(config) {
    if (config_.debounceSamples == 0) {
        config_.debounceSamples = 1;
    }
}

void FaultManager::update(const NtcReading& fridge,
                          const NtcReading& freezer,
                          const NtcReading& evap,
                          bool defrostActive,
                          hal::Milliseconds nowMs) {
    updateDebounced(FaultCode::FridgeNtcOpen, fridge.status == NtcStatus::OpenCircuit);
    updateDebounced(FaultCode::FridgeNtcShort, fridge.status == NtcStatus::ShortToGnd);

    updateDebounced(FaultCode::FreezerNtcOpen, freezer.status == NtcStatus::OpenCircuit);
    updateDebounced(FaultCode::FreezerNtcShort, freezer.status == NtcStatus::ShortToGnd);

    updateDebounced(FaultCode::EvapNtcOpen, evap.status == NtcStatus::OpenCircuit);
    updateDebounced(FaultCode::EvapNtcShort, evap.status == NtcStatus::ShortToGnd);

    updateOverTemp(FaultCode::FridgeOverTemp,
                   fridge.status == NtcStatus::Ok,
                   fridge.tempC,
                   config_.fridgeOverTempC,
                   defrostActive,
                   nowMs,
                   fridgeOverTempStartMs_,
                   fridgeOverTempTimerRunning_);

    updateOverTemp(FaultCode::FreezerOverTemp,
                   freezer.status == NtcStatus::Ok,
                   freezer.tempC,
                   config_.freezerOverTempC,
                   defrostActive,
                   nowMs,
                   freezerOverTempStartMs_,
                   freezerOverTempTimerRunning_);
}

void FaultManager::updateDebounced(FaultCode code, bool conditionActive) {
    DebounceEntry& entry = entries_[static_cast<std::size_t>(code)];
    if (conditionActive) {
        entry.clearCount = 0;
        if (!entry.latched) {
            if (entry.faultCount < config_.debounceSamples) {
                ++entry.faultCount;
            }
            if (entry.faultCount >= config_.debounceSamples) {
                entry.latched = true;
            }
        }
    } else {
        entry.faultCount = 0;
        if (entry.latched) {
            if (entry.clearCount < config_.debounceSamples) {
                ++entry.clearCount;
            }
            if (entry.clearCount >= config_.debounceSamples) {
                entry.latched = false;
            }
        }
    }
}

void FaultManager::updateOverTemp(FaultCode code,
                                  bool validTemp,
                                  double tempC,
                                  double thresholdC,
                                  bool defrostActive,
                                  hal::Milliseconds nowMs,
                                  hal::Milliseconds& startMs,
                                  bool& timerRunning) {
    DebounceEntry& entry = entries_[static_cast<std::size_t>(code)];

    if (!validTemp || defrostActive) {
        timerRunning = false;
        if (defrostActive) {
            entry.latched = false;
        }
        return;
    }

    if (tempC > thresholdC) {
        if (!timerRunning) {
            timerRunning = true;
            startMs = nowMs;
        }
        if ((nowMs - startMs) >= config_.overTempGraceMs) {
            entry.latched = true;
        }
    } else if (tempC <= (thresholdC - config_.overTempHysteresisC)) {
        timerRunning = false;
        entry.latched = false;
    }
}

bool FaultManager::isActive(FaultCode code) const {
    return entries_[static_cast<std::size_t>(code)].latched;
}

bool FaultManager::hasCriticalSensorFault() const {
    return isActive(FaultCode::FridgeNtcOpen) ||
           isActive(FaultCode::FridgeNtcShort) ||
           isActive(FaultCode::FreezerNtcOpen) ||
           isActive(FaultCode::FreezerNtcShort);
}

bool FaultManager::hasEvapSensorFault() const {
    return isActive(FaultCode::EvapNtcOpen) ||
           isActive(FaultCode::EvapNtcShort);
}

bool FaultManager::hasAnyFault() const {
    for (const DebounceEntry& entry : entries_) {
        if (entry.latched) {
            return true;
        }
    }
    return false;
}

std::vector<FaultCode> FaultManager::activeFaults() const {
    std::vector<FaultCode> faults;
    for (std::size_t i = 0; i < static_cast<std::size_t>(FaultCode::Count); ++i) {
        if (entries_[i].latched) {
            faults.push_back(static_cast<FaultCode>(i));
        }
    }
    return faults;
}

void FaultManager::reset() {
    entries_.fill(DebounceEntry{});
    fridgeOverTempStartMs_ = 0;
    fridgeOverTempTimerRunning_ = false;
    freezerOverTempStartMs_ = 0;
    freezerOverTempTimerRunning_ = false;
}

}  // namespace fridge::bsw
