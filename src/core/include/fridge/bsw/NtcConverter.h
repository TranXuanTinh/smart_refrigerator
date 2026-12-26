#pragma once

#include <cstdint>

namespace fridge::bsw {

/// Electrical parameters for a 10 kOhm NTC thermistor in a low-side divider:
///   V_ref --[R_pullup]--+--[NTC]-- GND
///                       |
///                      ADC
///   V_adc = V_ref * R_ntc / (R_pullup + R_ntc)
///
/// Cold temperatures increase R_ntc (ADC approaches 4095).
/// Disconnected wire (open circuit) pulls ADC to 4095; short-to-GND pulls ADC to 0.
struct NtcParams {
    double rPullupOhm{10000.0};
    double r25Ohm{10000.0};
    double betaK{3950.0};
    double t25K{298.15};  // 25.0 C in Kelvin
    uint16_t adcMax{4095};
    uint16_t shortThresholdAdc{40};   // <= 40 indicates short-to-GND
    uint16_t openThresholdAdc{4055};  // >= 4055 indicates open-circuit
};

enum class NtcStatus : uint8_t {
    Ok = 0,
    ShortToGnd = 1,
    OpenCircuit = 2
};

struct NtcReading {
    NtcStatus status{NtcStatus::Ok};
    double tempC{0.0};
    uint16_t rawAdc{0};
};

/// Pure C++17 NTC Thermistor conversion utility (Beta-parameter model).
class NtcConverter {
public:
    explicit NtcConverter(NtcParams params = {});

    /// Converts a 12-bit raw ADC value to temperature in Celsius with rail-fault checks.
    [[nodiscard]] NtcReading adcToCelsius(uint16_t rawAdc) const;

    /// Inverse conversion used by the simulator and unit tests to synthesize ADC counts.
    [[nodiscard]] uint16_t celsiusToAdc(double tempC) const;

    [[nodiscard]] const NtcParams& params() const { return params_; }

private:
    NtcParams params_;
};

}  // namespace fridge::bsw
