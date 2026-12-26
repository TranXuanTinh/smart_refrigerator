#include "fridge/services/SimulatedRefrigeratorHal.h"

namespace fridge::services {

SimulatedRefrigeratorHal::SimulatedRefrigeratorHal(ThermalPlantSimulator& plant,
                                                   bsw::NtcParams ntcParams)
    : plant_(plant), ntcConverter_(ntcParams) {}

uint16_t SimulatedRefrigeratorHal::readAdc(hal::AdcChannel channel) const {
    const hal::SensorFaultInjection fault = plant_.sensorFault(channel);
    if (fault == hal::SensorFaultInjection::OpenCircuit) {
        return ntcConverter_.params().adcMax;  // 4095
    }
    if (fault == hal::SensorFaultInjection::ShortToGnd) {
        return 0;
    }

    return ntcConverter_.celsiusToAdc(plant_.trueTempC(channel));
}

bool SimulatedRefrigeratorHal::isDoorOpen() const {
    return plant_.isDoorOpen();
}

void SimulatedRefrigeratorHal::setCompressor(bool enabled) {
    plant_.setCompressor(enabled);
}

void SimulatedRefrigeratorHal::setEvaporatorFan(bool enabled) {
    plant_.setEvaporatorFan(enabled);
}

void SimulatedRefrigeratorHal::setDefrostHeater(bool enabled) {
    plant_.setDefrostHeater(enabled);
}

void SimulatedRefrigeratorHal::setBuzzer(bool enabled) {
    plant_.setBuzzer(enabled);
}

}  // namespace fridge::services
