#include "SimulationControlViewModel.h"

#include <algorithm>
#include <cmath>

namespace fridge::vm {

SimulationControlViewModel::SimulationControlViewModel(services::ThermalPlantSimulator& plant,
                                                       services::ScaledClock& clock,
                                                       app::RefrigeratorHsm& controller,
                                                       QObject* parent)
    : QObject(parent),
      plant_(plant),
      clock_(clock),
      controller_(controller) {
    simTimer_.setInterval(100);  // 10 Hz simulation & controller tick rate
    connect(&simTimer_, &QTimer::timeout, this, &SimulationControlViewModel::onSimTick);
}

void SimulationControlViewModel::startSimulation() {
    lastVirtualMs_ = clock_.nowMs();
    simTimer_.start();
}

void SimulationControlViewModel::stopSimulation() {
    simTimer_.stop();
}

void SimulationControlViewModel::setAmbientTempC(double tempC) {
    if (std::abs(plant_.ambientTempC() - tempC) < 0.01) {
        return;
    }
    plant_.setAmbientTempC(tempC);
    emit controlChanged();
}

void SimulationControlViewModel::setDoorOpen(bool open) {
    if (plant_.isDoorOpen() == open) {
        return;
    }
    plant_.setDoorOpen(open);
    emit controlChanged();
}

void SimulationControlViewModel::setTimeScale(double scale) {
    const double clamped = std::clamp(scale, 1.0, 120.0);
    if (std::abs(clock_.timeScale() - clamped) < 0.01) {
        return;
    }
    clock_.setTimeScale(clamped);
    emit controlChanged();
}

int SimulationControlViewModel::fridgeFaultMode() const {
    return static_cast<int>(plant_.sensorFault(hal::AdcChannel::FridgeNtc));
}

void SimulationControlViewModel::setFridgeFaultMode(int mode) {
    plant_.setSensorFault(hal::AdcChannel::FridgeNtc, toFault(mode));
    emit controlChanged();
}

int SimulationControlViewModel::freezerFaultMode() const {
    return static_cast<int>(plant_.sensorFault(hal::AdcChannel::FreezerNtc));
}

void SimulationControlViewModel::setFreezerFaultMode(int mode) {
    plant_.setSensorFault(hal::AdcChannel::FreezerNtc, toFault(mode));
    emit controlChanged();
}

int SimulationControlViewModel::evapFaultMode() const {
    return static_cast<int>(plant_.sensorFault(hal::AdcChannel::EvapNtc));
}

void SimulationControlViewModel::setEvapFaultMode(int mode) {
    plant_.setSensorFault(hal::AdcChannel::EvapNtc, toFault(mode));
    emit controlChanged();
}

void SimulationControlViewModel::toggleDoor() {
    setDoorOpen(!doorOpen());
}

void SimulationControlViewModel::resetAllFaults() {
    plant_.resetAllFaults();
    emit controlChanged();
}

void SimulationControlViewModel::onSimTick() {
    const hal::Milliseconds nowMs = clock_.nowMs();
    const double dtSec = std::max(0.0, static_cast<double>(nowMs - lastVirtualMs_) / 1000.0);
    lastVirtualMs_ = nowMs;

    plant_.step(dtSec);
    controller_.post(bsw::Event{bsw::Signal::Tick, 0.0, 0.0, nowMs});
}

hal::SensorFaultInjection SimulationControlViewModel::toFault(int mode) {
    switch (mode) {
        case 1:  return hal::SensorFaultInjection::OpenCircuit;
        case 2:  return hal::SensorFaultInjection::ShortToGnd;
        default: return hal::SensorFaultInjection::None;
    }
}

}  // namespace fridge::vm
