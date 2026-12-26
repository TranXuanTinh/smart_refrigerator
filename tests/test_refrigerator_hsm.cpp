#include "fridge/app/RefrigeratorHsm.h"
#include "fridge/bsw/NtcConverter.h"
#include "fridge/services/SimulatedRefrigeratorHal.h"
#include "fridge/services/ThermalPlantSimulator.h"
#include "mocks/FakeClock.h"
#include "mocks/MockActuatorHal.h"
#include "mocks/MockSensorHal.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

using namespace fridge::app;
using namespace fridge::bsw;
using namespace fridge::hal;
using namespace fridge::testing;
using ::testing::NiceMock;
using ::testing::Return;

class RefrigeratorHsmTest : public ::testing::Test {
protected:
    void SetUp() override {
        ON_CALL(sensorHal_, readAdc(AdcChannel::FridgeNtc))
            .WillByDefault([this](AdcChannel) { return fridgeAdc_; });
        ON_CALL(sensorHal_, readAdc(AdcChannel::FreezerNtc))
            .WillByDefault([this](AdcChannel) { return freezerAdc_; });
        ON_CALL(sensorHal_, readAdc(AdcChannel::EvapNtc))
            .WillByDefault([this](AdcChannel) { return evapAdc_; });
        ON_CALL(sensorHal_, isDoorOpen())
            .WillByDefault([this]() { return doorOpen_; });

        ON_CALL(actuatorHal_, setCompressor).WillByDefault([this](bool on) { comp_ = on; });
        ON_CALL(actuatorHal_, setEvaporatorFan).WillByDefault([this](bool on) { fan_ = on; });
        ON_CALL(actuatorHal_, setDefrostHeater).WillByDefault([this](bool on) { heater_ = on; });
        ON_CALL(actuatorHal_, setBuzzer).WillByDefault([this](bool on) { buzzer_ = on; });

        setTemps(4.0, -18.0, -18.0);
        hsm_ = std::make_unique<RefrigeratorHsm>(sensorHal_, actuatorHal_, clock_, config_);
        hsm_->dispatchSync(Event{Signal::Init, 0.0, 0.0, clock_.nowMs()});
    }

    void setTemps(double fridgeC, double freezerC, double evapC) {
        fridgeAdc_ = ntc_.celsiusToAdc(fridgeC);
        freezerAdc_ = ntc_.celsiusToAdc(freezerC);
        evapAdc_ = ntc_.celsiusToAdc(evapC);
    }

    void tick(Milliseconds advanceMs = 0) {
        clock_.advanceMs(advanceMs);
        hsm_->dispatchSync(Event{Signal::Tick, 0.0, 0.0, clock_.nowMs()});
    }

    void send(Signal sig, double a = 0.0, double b = 0.0) {
        hsm_->dispatchSync(Event{sig, a, b, clock_.nowMs()});
    }

    NtcConverter ntc_;
    RefrigeratorConfig config_;
    FakeClock clock_{1000};
    NiceMock<MockSensorHal> sensorHal_;
    NiceMock<MockActuatorHal> actuatorHal_;
    std::unique_ptr<RefrigeratorHsm> hsm_;

    uint16_t fridgeAdc_{0};
    uint16_t freezerAdc_{0};
    uint16_t evapAdc_{0};
    bool doorOpen_{false};

    bool comp_{false};
    bool fan_{false};
    bool heater_{false};
    bool buzzer_{false};
};

TEST_F(RefrigeratorHsmTest, NormalCoolingHysteresisAndDeadband) {
    // At setpoint (4C / -18C) on cold boot, compressor stays OFF.
    tick();
    EXPECT_EQ(hsm_->currentState(), HsmState::NormalCooling);
    EXPECT_FALSE(comp_);
    EXPECT_FALSE(fan_);

    // Warm fridge above upper band (4 + 1 = 5.0 C) -> compressor & fan turn ON.
    setTemps(5.2, -18.0, -18.0);
    tick(1000);
    EXPECT_TRUE(comp_);
    EXPECT_TRUE(fan_);

    // Inside deadband (4.0 C) -> stays ON.
    setTemps(4.0, -18.0, -18.0);
    tick(70000);
    EXPECT_TRUE(comp_);

    // Below lower band (4 - 1 = 3.0 C) -> turns OFF.
    setTemps(2.8, -19.8, -18.0);
    tick(1000);
    EXPECT_FALSE(comp_);
    EXPECT_FALSE(fan_);

    // Back inside deadband (4.5 C) -> stays OFF.
    setTemps(4.5, -18.0, -18.0);
    tick(1000);
    EXPECT_FALSE(comp_);
}

TEST_F(RefrigeratorHsmTest, CompressorAntiShortCycleBlocksImmediateRestart) {
    // Start cooling.
    setTemps(6.0, -18.0, -18.0);
    tick(1000);
    ASSERT_TRUE(comp_);

    // Cool below lower threshold after min ON time (60s) -> turns OFF.
    setTemps(2.5, -20.0, -18.0);
    tick(65000);
    ASSERT_FALSE(comp_);

    // Immediately demand cooling again -> must be blocked by 300s anti-short-cycle.
    setTemps(6.5, -14.0, -18.0);
    tick(1000);
    EXPECT_FALSE(comp_);
    EXPECT_TRUE(hsm_->getSnapshot().antiShortCycleBlocked);
    EXPECT_GT(hsm_->getSnapshot().antiShortCycleRemainingMs, 290000);

    // Still blocked at 299 s.
    tick(298000);
    EXPECT_FALSE(comp_);

    // Allowed at >= 300 s.
    tick(1000);
    EXPECT_TRUE(comp_);
    EXPECT_FALSE(hsm_->getSnapshot().antiShortCycleBlocked);
}

TEST_F(RefrigeratorHsmTest, MinimumCompressorOnTimePreventsChatter) {
    setTemps(6.0, -18.0, -18.0);
    tick(1000);
    ASSERT_TRUE(comp_);

    // Drop below setpoint only 10 seconds later -> must stay ON until 60 s elapses.
    setTemps(2.0, -20.0, -18.0);
    tick(10000);
    EXPECT_TRUE(comp_);

    tick(50000);
    EXPECT_FALSE(comp_);
}

TEST_F(RefrigeratorHsmTest, EcoModeUsesEnergySavingSetpoints) {
    send(Signal::SetEcoMode);
    EXPECT_EQ(hsm_->currentState(), HsmState::EcoMode);
    EXPECT_DOUBLE_EQ(hsm_->getSnapshot().fridgeSetpointC, 6.0);
    EXPECT_DOUBLE_EQ(hsm_->getSnapshot().freezerSetpointC, -16.0);

    // At 5.5 C (would cool in Normal mode upper band 5.0 C), Eco stays OFF (upper band 7.5 C).
    setTemps(5.5, -15.0, -18.0);
    tick(1000);
    EXPECT_FALSE(comp_);

    setTemps(7.6, -15.0, -18.0);
    tick(1000);
    EXPECT_TRUE(comp_);
}

TEST_F(RefrigeratorHsmTest, SuperFreezeHonorsSafetyFloorAndRestoresPreviousMode) {
    send(Signal::SetEcoMode);
    send(Signal::SetSuperFreezeMode);
    EXPECT_EQ(hsm_->currentState(), HsmState::SuperFreeze);

    // Forces compressor ON immediately even at normal setpoint.
    setTemps(4.0, -18.0, -18.0);
    tick(1000);
    EXPECT_TRUE(comp_);

    // Reaching -24 C safety floor pauses compressor without exiting SuperFreeze.
    setTemps(3.0, -24.5, -24.0);
    tick(65000);
    EXPECT_FALSE(comp_);
    EXPECT_EQ(hsm_->currentState(), HsmState::SuperFreeze);

    // After 6 h timeout, restores previous EcoMode.
    tick(config_.superFreezeDurationMs);
    EXPECT_EQ(hsm_->currentState(), HsmState::EcoMode);
}

TEST_F(RefrigeratorHsmTest, AutoDefrostTriggeredByRuntimeAndTerminatedByEvapTemp) {
    // Run compressor until runtime hits 8 h.
    setTemps(6.0, -15.0, -18.0);
    tick(1000);
    ASSERT_TRUE(comp_);

    tick(config_.defrostIntervalRuntimeMs);
    EXPECT_EQ(hsm_->currentState(), HsmState::DefrostHeating);
    EXPECT_FALSE(comp_);
    EXPECT_FALSE(fan_);
    EXPECT_TRUE(heater_);

    // Evaporator warms to +8.0 C -> transitions to DripDrain (all actuators OFF).
    setTemps(6.0, -15.0, 8.2);
    tick(5000);
    EXPECT_EQ(hsm_->currentState(), HsmState::DefrostDrip);
    EXPECT_FALSE(heater_);
    EXPECT_FALSE(comp_);
    EXPECT_FALSE(fan_);

    // After 5 min drip pause -> resumes NormalCooling and resets runtime accumulator.
    tick(config_.defrostDripMs);
    EXPECT_EQ(hsm_->currentState(), HsmState::NormalCooling);
    EXPECT_EQ(hsm_->getSnapshot().accumulatedCompressorMs, 0);
}

TEST_F(RefrigeratorHsmTest, EvapFaultDegradesDefrostToBackupTimeout) {
    // Inject open circuit on Evaporator NTC (3 debounced samples).
    evapAdc_ = 4095;
    tick(100);
    tick(100);
    tick(100);
    EXPECT_EQ(hsm_->currentState(), HsmState::NormalCooling);  // NOT FaultSafeMode!
    EXPECT_FALSE(hsm_->getSnapshot().hasCriticalFault);

    // Force defrost; since evap NTC is faulted, heating relies on 30-min backup timer.
    send(Signal::ForceDefrost);
    EXPECT_EQ(hsm_->currentState(), HsmState::DefrostHeating);
    EXPECT_TRUE(heater_);

    tick(config_.defrostMaxHeatingMs - 1000);
    EXPECT_EQ(hsm_->currentState(), HsmState::DefrostHeating);

    tick(1000);
    EXPECT_EQ(hsm_->currentState(), HsmState::DefrostDrip);
    EXPECT_FALSE(heater_);
}

TEST_F(RefrigeratorHsmTest, DoorOpenPausesFanAndTriggersBuzzerAfter60Seconds) {
    // Start compressor & fan.
    setTemps(6.0, -15.0, -18.0);
    tick(1000);
    ASSERT_TRUE(comp_);
    ASSERT_TRUE(fan_);

    // Open door: debounce requires 50 ms.
    doorOpen_ = true;
    tick(20);
    EXPECT_EQ(hsm_->currentDoorState(), DoorState::Closed);
    tick(50);
    EXPECT_EQ(hsm_->currentDoorState(), DoorState::OpenGrace);
    EXPECT_FALSE(fan_);     // Fan immediately paused!
    EXPECT_FALSE(buzzer_);  // Still within 60 s grace period.

    // At 59 s: no alarm yet.
    tick(59000);
    EXPECT_EQ(hsm_->currentDoorState(), DoorState::OpenGrace);
    EXPECT_FALSE(buzzer_);

    // At 60 s: buzzer alarm activates.
    tick(1000);
    EXPECT_EQ(hsm_->currentDoorState(), DoorState::OpenAlarm);
    EXPECT_TRUE(buzzer_);

    // Closing door cancels alarm and restores fan.
    doorOpen_ = false;
    tick(10);
    tick(50);
    EXPECT_EQ(hsm_->currentDoorState(), DoorState::Closed);
    EXPECT_FALSE(buzzer_);
    EXPECT_TRUE(fan_);
}

TEST_F(RefrigeratorHsmTest, CriticalSensorFaultEntersFaultSafeModeAndRecovers) {
    // Start compressor first.
    setTemps(6.0, -15.0, -18.0);
    tick(1000);
    ASSERT_TRUE(comp_);

    // Short-to-GND on Fridge NTC (3 samples).
    fridgeAdc_ = 0;
    tick(100);
    tick(100);
    tick(100);
    EXPECT_EQ(hsm_->currentState(), HsmState::FaultSafeOff);
    EXPECT_FALSE(comp_);
    EXPECT_FALSE(heater_);
    EXPECT_TRUE(hsm_->getSnapshot().hasCriticalFault);

    // After 30 min OFF window, limp-home duty enters FaultSafeOn (15 min ON).
    tick(config_.safeModeOffMs);
    EXPECT_EQ(hsm_->currentState(), HsmState::FaultSafeOn);
    EXPECT_TRUE(comp_);
    EXPECT_TRUE(fan_);

    // After 15 min ON window, returns to FaultSafeOff.
    tick(config_.safeModeOnMs);
    EXPECT_EQ(hsm_->currentState(), HsmState::FaultSafeOff);
    EXPECT_FALSE(comp_);

    // Restore valid NTC reading (3 healthy samples) -> recovers to NormalCooling.
    fridgeAdc_ = ntc_.celsiusToAdc(4.5);
    tick(100);
    tick(100);
    tick(100);
    EXPECT_EQ(hsm_->currentState(), HsmState::NormalCooling);
    EXPECT_FALSE(hsm_->getSnapshot().hasCriticalFault);
}

TEST_F(RefrigeratorHsmTest, FaultSafeOnHonorsAntiShortCycleGuard) {
    // Configure safeModeOffMs shorter than minCompressorOffMs to verify safety priority.
    RefrigeratorConfig tightCfg;
    tightCfg.safeModeOffMs = 60000;
    tightCfg.minCompressorOffMs = 300000;
    hsm_ = std::make_unique<RefrigeratorHsm>(sensorHal_, actuatorHal_, clock_, tightCfg);
    hsm_->dispatchSync(Event{Signal::Init, 0.0, 0.0, clock_.nowMs()});

    setTemps(6.0, -15.0, -18.0);
    tick(1000);
    ASSERT_TRUE(comp_);

    // Enter FaultSafeOff (compressor stops now; 300s ASC starts).
    freezerAdc_ = 4095;
    tick(100);
    tick(100);
    tick(100);
    ASSERT_EQ(hsm_->currentState(), HsmState::FaultSafeOff);
    ASSERT_FALSE(comp_);

    // At 60 s, safeModeOffMs elapsed, but ASC still blocks restart!
    tick(60000);
    EXPECT_EQ(hsm_->currentState(), HsmState::FaultSafeOff);
    EXPECT_FALSE(comp_);

    // At 300 s, ASC expires and transitions into FaultSafeOn.
    tick(240000);
    EXPECT_EQ(hsm_->currentState(), HsmState::FaultSafeOn);
    EXPECT_TRUE(comp_);
}

TEST(RefrigeratorIntegrationTest, ClosedLoopThermalPlantCoolsToSetpoint) {
    fridge::services::ThermalPlantSimulator plant;
    fridge::services::SimulatedRefrigeratorHal simHal(plant);
    FakeClock clock(0);
    RefrigeratorHsm hsm(simHal, simHal, clock);

    hsm.dispatchSync(Event{Signal::Init, 0.0, 0.0, 0});
    // Initial fridge=6C, freezer=-14C -> should cool down below 4C and -18C.
    for (int i = 0; i < 600; ++i) {
        plant.step(1.0);
        clock.advanceMs(1000);
        hsm.dispatchSync(Event{Signal::Tick, 0.0, 0.0, clock.nowMs()});
    }

    EXPECT_LE(plant.trueTempC(AdcChannel::FridgeNtc), 4.5);
    EXPECT_LE(plant.trueTempC(AdcChannel::FreezerNtc), -16.5);
    EXPECT_FALSE(hsm.getSnapshot().hasCriticalFault);
}
