#pragma once

#include "fridge/bsw/Event.h"

#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>

namespace fridge::bsw {

/// Thread-safe, bounded FIFO event queue inspired by QP Framework Active Object queues.
///
/// Embedded safety notes:
/// - Bounding capacity prevents unbounded heap growth under event storms.
/// - When full, push() rejects the new event and increments droppedCount()
///   so overload conditions remain observable via diagnostics instead of crashing.
/// - All methods are safe to call concurrently from multiple producer threads.
class EventQueue {
public:
    explicit EventQueue(std::size_t maxCapacity = 64);

    /// Enqueues an event if capacity remains and the queue is open.
    /// Returns false if dropped (queue full or closed).
    bool push(const Event& event);

    /// Blocks until an event is available or the queue is closed and drained.
    /// Returns false only when closed and empty (signals worker thread exit).
    bool popWait(Event& outEvent);

    /// Non-blocking pop. Returns false if no event is currently queued.
    bool tryPop(Event& outEvent);

    /// Marks the queue closed and wakes all blocked consumers so threads join cleanly.
    void close();

    /// Resets closed state (used primarily when restarting an ActiveObject).
    void reset();

    [[nodiscard]] std::size_t size() const;
    [[nodiscard]] std::size_t capacity() const { return maxCapacity_; }
    [[nodiscard]] std::size_t droppedCount() const;
    [[nodiscard]] bool isClosed() const;

private:
    const std::size_t maxCapacity_;
    mutable std::mutex mutex_;
    std::condition_variable cv_;
    std::deque<Event> queue_;
    std::size_t droppedCount_{0};
    bool closed_{false};
};

}  // namespace fridge::bsw
