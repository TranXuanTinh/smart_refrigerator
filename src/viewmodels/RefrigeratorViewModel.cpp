#include "RefrigeratorViewModel.h"

#include <algorithm>
#include <cmath>

namespace fridge::vm {

RefrigeratorViewModel::RefrigeratorViewModel(app::RefrigeratorHsm& controller, QObject* parent)
    : QObject(parent),
      controller_(controller),
      snapshot_(controller.getSnapshot()),
      userFridgeSetpointC_(controller.config().normalFridgeSetpointC),
      userFreezerSetpointC_(controller.config().normalFreezerSetpointC) {}

double RefrigeratorViewModel::fridgeTempC() const {
    return std::isfinite(snapshot_.fridgeTempC) ? snapshot_.fridgeTempC : 0.0;
}

double RefrigeratorViewModel::freezerTempC() const {
    return std::isfinite(snapshot_.freezerTempC) ? snapshot_.freezerTempC : 0.0;
}

double RefrigeratorViewModel::evapTempC() const {
    return std::isfinite(snapshot_.evapTempC) ? snapshot_.evapTempC : 0.0;
}

QString RefrigeratorViewModel::hsmState() const {
    return QString::fromUtf8(app::stateToString(snapshot_.hsmState));
}

QString RefrigeratorViewModel::hsmStateColor() const {
    switch (snapshot_.hsmState) {
        case app::HsmState::NormalCooling:  return QStringLiteral("#0284C7");
        case app::HsmState::EcoMode:        return QStringLiteral("#059669");
        case app::HsmState::SuperFreeze:    return QStringLiteral("#7C3AED");
        case app::HsmState::DefrostHeating: return QStringLiteral("#D97706");
        case app::HsmState::DefrostDrip:    return QStringLiteral("#B45309");
        case app::HsmState::FaultSafeOff:
        case app::HsmState::FaultSafeOn:    return QStringLiteral("#DC2626");
    }
    return QStringLiteral("#475569");
}

QString RefrigeratorViewModel::activeModeKey() const {
    switch (snapshot_.hsmState) {
        case app::HsmState::NormalCooling:  return QStringLiteral("normal");
        case app::HsmState::EcoMode:        return QStringLiteral("eco");
        case app::HsmState::SuperFreeze:    return QStringLiteral("super");
        case app::HsmState::DefrostHeating:
        case app::HsmState::DefrostDrip:    return QStringLiteral("defrost");
        case app::HsmState::FaultSafeOff:
        case app::HsmState::FaultSafeOn:    return QStringLiteral("fault");
    }
    return QStringLiteral("normal");
}

QString RefrigeratorViewModel::doorState() const {
    return QString::fromUtf8(app::doorStateToString(snapshot_.doorState));
}

void RefrigeratorViewModel::setNormalMode() {
    controller_.post(bsw::Event{bsw::Signal::SetNormalMode, 0.0, 0.0, 0});
}

void RefrigeratorViewModel::setEcoMode() {
    controller_.post(bsw::Event{bsw::Signal::SetEcoMode, 0.0, 0.0, 0});
}

void RefrigeratorViewModel::setSuperFreezeMode() {
    controller_.post(bsw::Event{bsw::Signal::SetSuperFreezeMode, 0.0, 0.0, 0});
}

void RefrigeratorViewModel::forceDefrost() {
    controller_.post(bsw::Event{bsw::Signal::ForceDefrost, 0.0, 0.0, 0});
}

void RefrigeratorViewModel::adjustFridgeSetpoint(double deltaC) {
    const auto& cfg = controller_.config();
    userFridgeSetpointC_ = std::clamp(userFridgeSetpointC_ + deltaC, cfg.normalFridgeMinC, cfg.normalFridgeMaxC);
    controller_.post(bsw::Event{bsw::Signal::UpdateSetpoints, userFridgeSetpointC_, userFreezerSetpointC_, 0});
}

void RefrigeratorViewModel::adjustFreezerSetpoint(double deltaC) {
    const auto& cfg = controller_.config();
    userFreezerSetpointC_ = std::clamp(userFreezerSetpointC_ + deltaC, cfg.normalFreezerMinC, cfg.normalFreezerMaxC);
    controller_.post(bsw::Event{bsw::Signal::UpdateSetpoints, userFridgeSetpointC_, userFreezerSetpointC_, 0});
}

void RefrigeratorViewModel::applySnapshot(const app::RefrigeratorSnapshot& snapshot) {
    snapshot_ = snapshot;
    emit snapshotChanged();
}

}  // namespace fridge::vm
