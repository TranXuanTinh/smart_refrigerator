#pragma once

#include "fridge/bsw/Event.h"
#include "fridge/bsw/EventQueue.h"

#include <atomic>
#include <cstddef>
#include <thread>

namespace fridge::bsw {

/// Base class implementing the Active Object pattern (inspired by QP Framework).
///
/// Key concurrency guarantees:
/// - Each ActiveObject owns one private EventQueue and one dedicated worker thread.
/// - Run-to-Completion (RTC): dispatch() executes sequentially on the worker thread,
///   eliminating race conditions inside derived state machines without coarse locking.
/// - For deterministic headless unit tests, callers may invoke dispatchSync() directly
///   without calling start().
class ActiveObject {
public:
    explicit ActiveObject(std::size_t queueCapacity = 64);
    virtual ~ActiveObject();

    ActiveObject(const ActiveObject&) = delete;
    ActiveObject& operator=(const ActiveObject&) = delete;
    ActiveObject(ActiveObject&&) = delete;
    ActiveObject& operator=(ActiveObject&&) = delete;

    /// Spawns the event-dispatch worker thread and enqueues Signal::Init.
    void start();

    /// Signals shutdown, wakes the worker thread, and joins it cleanly.
    void stop();

    /// Asynchronously posts an event from any producer thread (non-blocking).
    bool post(const Event& event);

    /// Synchronously executes dispatch() on the caller's thread (intended for unit tests
    /// where no worker thread is running).
    void dispatchSync(const Event& event);

    [[nodiscard]] bool isRunning() const { return running_.load(); }
    [[nodiscard]] std::size_t queueSize() const { return queue_.size(); }
    [[nodiscard]] std::size_t droppedEvents() const { return queue_.droppedCount(); }

protected:
    /// Subclasses implement RTC event handling here.
    virtual void dispatch(const Event& event) = 0;

private:
    void runLoop();

    EventQueue queue_;
    std::thread worker_;
    std::atomic<bool> running_{false};
};

}  // namespace fridge::bsw
