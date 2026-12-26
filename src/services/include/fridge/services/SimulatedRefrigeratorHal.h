#pragma once

#include "fridge/bsw/NtcConverter.h"
#include "fridge/hal/IActuatorHal.h"
#include "fridge/hal/ISensorHal.h"
#include "fridge/services/ThermalPlantSimulator.h"

namespace fridge::services {

/// Concrete HAL adapter bridging RefrigeratorHsm to ThermalPlantSimulator.
class SimulatedRefrigeratorHal final : public hal::ISensorHal, public hal::IActuatorHal {
public:
    explicit SimulatedRefrigeratorHal(ThermalPlantSimulator& plant,
                                      bsw::NtcParams ntcParams = {});

    // ISensorHal
    [[nodiscard]] uint16_t readAdc(hal::AdcChannel channel) const override;
    [[nodiscard]] bool isDoorOpen() const override;

    // IActuatorHal
    void setCompressor(bool enabled) override;
    void setEvaporatorFan(bool enabled) override;
    void setDefrostHeater(bool enabled) override;
    void setBuzzer(bool enabled) override;

private:
    ThermalPlantSimulator& plant_;
    bsw::NtcConverter ntcConverter_;
};

}  // namespace fridge::services
