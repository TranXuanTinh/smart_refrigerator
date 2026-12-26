#include "fridge/bsw/EventQueue.h"

namespace fridge::bsw {

EventQueue::EventQueue(std::size_t maxCapacity)
    : maxCapacity_(maxCapacity > 0 ? maxCapacity : 1) {}

bool EventQueue::push(const Event& event) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (closed_) {
            return false;
        }
        if (queue_.size() >= maxCapacity_) {
            ++droppedCount_;
            return false;
        }
        queue_.push_back(event);
    }
    cv_.notify_one();
    return true;
}

bool EventQueue::popWait(Event& outEvent) {
    std::unique_lock<std::mutex> lock(mutex_);
    cv_.wait(lock, [this] { return closed_ || !queue_.empty(); });

    if (queue_.empty()) {
        return false;
    }

    outEvent = queue_.front();
    queue_.pop_front();
    return true;
}

bool EventQueue::tryPop(Event& outEvent) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (queue_.empty()) {
        return false;
    }

    outEvent = queue_.front();
    queue_.pop_front();
    return true;
}

void EventQueue::close() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        closed_ = true;
    }
    cv_.notify_all();
}

void EventQueue::reset() {
    std::lock_guard<std::mutex> lock(mutex_);
    queue_.clear();
    droppedCount_ = 0;
    closed_ = false;
}

std::size_t EventQueue::size() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return queue_.size();
}

std::size_t EventQueue::droppedCount() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return droppedCount_;
}

bool EventQueue::isClosed() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return closed_;
}

}  // namespace fridge::bsw
