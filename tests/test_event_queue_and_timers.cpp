#include "fridge/bsw/ActiveObject.h"
#include "fridge/bsw/EventQueue.h"
#include "fridge/bsw/TimerService.h"

#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <thread>
#include <vector>

using namespace fridge::bsw;

TEST(EventQueueTest, PreservesFifoOrdering) {
    EventQueue queue(4);
    EXPECT_TRUE(queue.push(Event{Signal::SetNormalMode, 1.0, 0.0, 10}));
    EXPECT_TRUE(queue.push(Event{Signal::SetEcoMode, 2.0, 0.0, 20}));
    EXPECT_TRUE(queue.push(Event{Signal::ForceDefrost, 3.0, 0.0, 30}));
    EXPECT_EQ(queue.size(), 3u);

    Event out;
    ASSERT_TRUE(queue.tryPop(out));
    EXPECT_EQ(out.signal, Signal::SetNormalMode);
    ASSERT_TRUE(queue.tryPop(out));
    EXPECT_EQ(out.signal, Signal::SetEcoMode);
    ASSERT_TRUE(queue.tryPop(out));
    EXPECT_EQ(out.signal, Signal::ForceDefrost);
    EXPECT_FALSE(queue.tryPop(out));
}

TEST(EventQueueTest, DropsEventsWhenBoundedCapacityReached) {
    EventQueue queue(2);
    EXPECT_TRUE(queue.push(Event{Signal::Tick, 0.0, 0.0, 1}));
    EXPECT_TRUE(queue.push(Event{Signal::Tick, 0.0, 0.0, 2}));
    EXPECT_FALSE(queue.push(Event{Signal::Tick, 0.0, 0.0, 3}));
    EXPECT_EQ(queue.size(), 2u);
    EXPECT_EQ(queue.droppedCount(), 1u);
}

TEST(EventQueueTest, CloseUnblocksWaitingConsumer) {
    EventQueue queue(4);
    std::atomic<bool> returned{false};

    std::thread consumer([&] {
        Event e;
        const bool ok = queue.popWait(e);
        EXPECT_FALSE(ok);
        returned.store(true);
    });

    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    queue.close();
    consumer.join();
    EXPECT_TRUE(returned.load());
    EXPECT_FALSE(queue.push(Event{Signal::Tick, 0.0, 0.0, 1}));
}

TEST(TimerServiceTest, OneShotFiresOnceAndTracksRemainingMs) {
    TimerService timers;
    timers.startOneShot(TimerId::DoorOpenAlarm, 60000, Signal::DoorAlarmTimeout, 1000);
    EXPECT_TRUE(timers.isActive(TimerId::DoorOpenAlarm));
    EXPECT_EQ(timers.remainingMs(TimerId::DoorOpenAlarm, 11000), 50000);

    EXPECT_TRUE(timers.processTick(60999).empty());
    const auto expired = timers.processTick(61000);
    ASSERT_EQ(expired.size(), 1u);
    EXPECT_EQ(expired[0].signal, Signal::DoorAlarmTimeout);
    EXPECT_FALSE(timers.isActive(TimerId::DoorOpenAlarm));

    // Must not fire again
    EXPECT_TRUE(timers.processTick(70000).empty());
}

TEST(TimerServiceTest, CancelPreventsExpiryAndPeriodicRepeats) {
    TimerService timers;
    timers.startOneShot(TimerId::SuperFreeze, 5000, Signal::SuperFreezeTimeout, 0);
    timers.cancel(TimerId::SuperFreeze);
    EXPECT_FALSE(timers.isActive(TimerId::SuperFreeze));
    EXPECT_TRUE(timers.processTick(10000).empty());

    timers.startPeriodic(TimerId::SafeModeDuty, 1000, Signal::SafeModeDutyTimeout, 0);
    ASSERT_EQ(timers.processTick(1000).size(), 1u);
    EXPECT_TRUE(timers.isActive(TimerId::SafeModeDuty));
    ASSERT_EQ(timers.processTick(2000).size(), 1u);
    timers.cancelAll();
    EXPECT_FALSE(timers.isActive(TimerId::SafeModeDuty));
}

namespace {
class RecordingActiveObject final : public ActiveObject {
public:
    std::atomic<int> initCount{0};
    std::atomic<int> tickCount{0};

protected:
    void dispatch(const Event& event) override {
        if (event.signal == Signal::Init) {
            ++initCount;
        } else if (event.signal == Signal::Tick) {
            ++tickCount;
        }
    }
};
}  // namespace

TEST(ActiveObjectTest, DispatchesPostedEventsOnDedicatedThread) {
    RecordingActiveObject ao;
    ao.start();
    EXPECT_TRUE(ao.isRunning());

    for (int i = 0; i < 10; ++i) {
        EXPECT_TRUE(ao.post(Event{Signal::Tick, 0.0, 0.0, i}));
    }

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    while (ao.tickCount.load() < 10 && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }

    ao.stop();
    EXPECT_FALSE(ao.isRunning());
    EXPECT_EQ(ao.initCount.load(), 1);
    EXPECT_EQ(ao.tickCount.load(), 10);
}
