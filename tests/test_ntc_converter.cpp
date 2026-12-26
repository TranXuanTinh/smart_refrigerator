#include "fridge/bsw/NtcConverter.h"

#include <gtest/gtest.h>

#include <cmath>

using fridge::bsw::NtcConverter;
using fridge::bsw::NtcReading;
using fridge::bsw::NtcStatus;

TEST(NtcConverterTest, MidScaleCorrespondsTo25C) {
    NtcConverter conv;
    const uint16_t adc = conv.celsiusToAdc(25.0);
    EXPECT_NEAR(adc, 2048, 1);

    const NtcReading reading = conv.adcToCelsius(adc);
    EXPECT_EQ(reading.status, NtcStatus::Ok);
    EXPECT_NEAR(reading.tempC, 25.0, 0.05);
}

TEST(NtcConverterTest, RoundTripAcrossOperatingRange) {
    NtcConverter conv;
    constexpr double kTemps[] = {-24.0, -20.0, -18.0, -16.0, 0.0, 2.0, 4.0, 8.0, 25.0, 40.0};

    for (double targetC : kTemps) {
        const uint16_t adc = conv.celsiusToAdc(targetC);
        const NtcReading reading = conv.adcToCelsius(adc);
        ASSERT_EQ(reading.status, NtcStatus::Ok) << "Unexpected fault at " << targetC << " C";
        EXPECT_NEAR(reading.tempC, targetC, 0.25) << "Round-trip error at " << targetC << " C";
    }
}

TEST(NtcConverterTest, MonotonicInverseRelationshipWithAdc) {
    NtcConverter conv;
    double prevTemp = conv.adcToCelsius(1000).tempC;
    for (uint16_t adc = 1200; adc <= 3800; adc += 200) {
        const NtcReading r = conv.adcToCelsius(adc);
        ASSERT_EQ(r.status, NtcStatus::Ok);
        // For low-side NTC divider, higher ADC means higher resistance and lower temperature.
        EXPECT_LT(r.tempC, prevTemp);
        prevTemp = r.tempC;
    }
}

TEST(NtcConverterTest, DetectsShortToGndBoundary) {
    NtcConverter conv;
    EXPECT_EQ(conv.adcToCelsius(0).status, NtcStatus::ShortToGnd);
    EXPECT_TRUE(std::isnan(conv.adcToCelsius(0).tempC));
    EXPECT_EQ(conv.adcToCelsius(40).status, NtcStatus::ShortToGnd);
    EXPECT_EQ(conv.adcToCelsius(41).status, NtcStatus::Ok);
}

TEST(NtcConverterTest, DetectsOpenCircuitBoundary) {
    NtcConverter conv;
    EXPECT_EQ(conv.adcToCelsius(4095).status, NtcStatus::OpenCircuit);
    EXPECT_TRUE(std::isnan(conv.adcToCelsius(4095).tempC));
    EXPECT_EQ(conv.adcToCelsius(4055).status, NtcStatus::OpenCircuit);
    EXPECT_EQ(conv.adcToCelsius(4054).status, NtcStatus::Ok);
}
