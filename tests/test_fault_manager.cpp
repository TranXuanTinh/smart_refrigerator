#include "fridge/bsw/FaultManager.h"

#include <gtest/gtest.h>

using namespace fridge::bsw;

namespace {
NtcReading okReading(double tempC) {
    return NtcReading{NtcStatus::Ok, tempC, 2000};
}

NtcReading openReading() {
    return NtcReading{NtcStatus::OpenCircuit, 0.0, 4095};
}

NtcReading shortReading() {
    return NtcReading{NtcStatus::ShortToGnd, 0.0, 0};
}
}  // namespace

TEST(FaultManagerTest, DebouncesTransientSensorGlitches) {
    FaultManager fm;
    const auto normalFridge = okReading(4.0);
    const auto normalFreezer = okReading(-18.0);
    const auto normalEvap = okReading(-18.0);

    // 2 consecutive open readings must NOT latch fault (debounce = 3).
    fm.update(openReading(), normalFreezer, normalEvap, false, 100);
    fm.update(openReading(), normalFreezer, normalEvap, false, 200);
    EXPECT_FALSE(fm.isActive(FaultCode::FridgeNtcOpen));
    EXPECT_FALSE(fm.hasCriticalSensorFault());

    // A healthy sample resets the glitch counter.
    fm.update(normalFridge, normalFreezer, normalEvap, false, 300);
    fm.update(openReading(), normalFreezer, normalEvap, false, 400);
    EXPECT_FALSE(fm.isActive(FaultCode::FridgeNtcOpen));

    // 3 consecutive fault samples latch DTC.
    fm.update(openReading(), normalFreezer, normalEvap, false, 500);
    fm.update(openReading(), normalFreezer, normalEvap, false, 600);
    EXPECT_TRUE(fm.isActive(FaultCode::FridgeNtcOpen));
    EXPECT_TRUE(fm.hasCriticalSensorFault());

    // 3 healthy samples clear DTC.
    fm.update(normalFridge, normalFreezer, normalEvap, false, 700);
    fm.update(normalFridge, normalFreezer, normalEvap, false, 800);
    EXPECT_TRUE(fm.isActive(FaultCode::FridgeNtcOpen));
    fm.update(normalFridge, normalFreezer, normalEvap, false, 900);
    EXPECT_FALSE(fm.isActive(FaultCode::FridgeNtcOpen));
    EXPECT_FALSE(fm.hasAnyFault());
}

TEST(FaultManagerTest, EvapFaultIsNotCritical) {
    FaultManager fm;
    for (int i = 0; i < 3; ++i) {
        fm.update(okReading(4.0), okReading(-18.0), shortReading(), false, i * 100);
    }
    EXPECT_TRUE(fm.isActive(FaultCode::EvapNtcShort));
    EXPECT_TRUE(fm.hasEvapSensorFault());
    EXPECT_FALSE(fm.hasCriticalSensorFault());
    EXPECT_STREQ(faultCodeToString(FaultCode::EvapNtcShort), "DTC_06: Evaporator NTC Short to GND");
}

TEST(FaultManagerTest, OverTempRespectsGracePeriodAndDefrostSuppression) {
    FaultConfig cfg;
    cfg.overTempGraceMs = 10000;
    cfg.fridgeOverTempC = 12.0;
    cfg.overTempHysteresisC = 1.5;
    FaultManager fm(cfg);

    // Hot fridge during defrost must be suppressed.
    fm.update(okReading(15.0), okReading(-18.0), okReading(5.0), true, 0);
    fm.update(okReading(15.0), okReading(-18.0), okReading(5.0), true, 15000);
    EXPECT_FALSE(fm.isActive(FaultCode::FridgeOverTemp));

    // Outside defrost, grace timer starts and latches at 10 s.
    fm.update(okReading(15.0), okReading(-18.0), okReading(-15.0), false, 20000);
    EXPECT_FALSE(fm.isActive(FaultCode::FridgeOverTemp));
    fm.update(okReading(15.0), okReading(-18.0), okReading(-15.0), false, 29999);
    EXPECT_FALSE(fm.isActive(FaultCode::FridgeOverTemp));
    fm.update(okReading(15.0), okReading(-18.0), okReading(-15.0), false, 30000);
    EXPECT_TRUE(fm.isActive(FaultCode::FridgeOverTemp));

    // Must drop below (threshold - hysteresis) = 10.5 C to clear.
    fm.update(okReading(11.0), okReading(-18.0), okReading(-15.0), false, 31000);
    EXPECT_TRUE(fm.isActive(FaultCode::FridgeOverTemp));
    fm.update(okReading(10.4), okReading(-18.0), okReading(-15.0), false, 32000);
    EXPECT_FALSE(fm.isActive(FaultCode::FridgeOverTemp));
}
