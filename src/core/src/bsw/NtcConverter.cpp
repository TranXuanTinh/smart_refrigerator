#include "fridge/bsw/NtcConverter.h"

#include <algorithm>
#include <cmath>

namespace fridge::bsw {

namespace {
constexpr double kAbsoluteZeroC = 273.15;
}  // namespace

NtcConverter::NtcConverter(NtcParams params)
    : params_(params) {}

NtcReading NtcConverter::adcToCelsius(uint16_t rawAdc) const {
    NtcReading result;
    result.rawAdc = rawAdc;

    if (rawAdc <= params_.shortThresholdAdc) {
        result.status = NtcStatus::ShortToGnd;
        result.tempC = NAN;
        return result;
    }
    if (rawAdc >= params_.openThresholdAdc) {
        result.status = NtcStatus::OpenCircuit;
        result.tempC = NAN;
        return result;
    }

    const double adcD = static_cast<double>(rawAdc);
    const double adcMaxD = static_cast<double>(params_.adcMax);
    const double rNtc = params_.rPullupOhm * (adcD / (adcMaxD - adcD));

    // Beta-parameter Steinhart-Hart simplification:
    //   1 / T = 1 / T25 + (1 / Beta) * ln(R_ntc / R25)
    const double invT = (1.0 / params_.t25K) + (1.0 / params_.betaK) * std::log(rNtc / params_.r25Ohm);
    result.status = NtcStatus::Ok;
    result.tempC = (1.0 / invT) - kAbsoluteZeroC;
    return result;
}

uint16_t NtcConverter::celsiusToAdc(double tempC) const {
    const double tempK = std::max(1.0, tempC + kAbsoluteZeroC);
    const double rNtc = params_.r25Ohm * std::exp(params_.betaK * ((1.0 / tempK) - (1.0 / params_.t25K)));
    const double adcD = static_cast<double>(params_.adcMax) * (rNtc / (params_.rPullupOhm + rNtc));
    const double clamped = std::clamp(std::round(adcD), 0.0, static_cast<double>(params_.adcMax));
    return static_cast<uint16_t>(clamped);
}

}  // namespace fridge::bsw
