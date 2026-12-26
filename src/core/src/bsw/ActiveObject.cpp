#include "fridge/bsw/ActiveObject.h"

namespace fridge::bsw {

ActiveObject::ActiveObject(std::size_t queueCapacity)
    : queue_(queueCapacity) {}

ActiveObject::~ActiveObject() {
    stop();
}

void ActiveObject::start() {
    bool expected = false;
    if (!running_.compare_exchange_strong(expected, true)) {
        return;
    }

    queue_.reset();
    queue_.push(Event{Signal::Init, 0.0, 0.0, 0});
    worker_ = std::thread(&ActiveObject::runLoop, this);
}

void ActiveObject::stop() {
    const bool wasRunning = running_.exchange(false);
    if (!wasRunning && !worker_.joinable()) {
        return;
    }

    // Wake the worker and allow it to exit immediately.
    queue_.close();
    if (worker_.joinable()) {
        worker_.join();
    }
}

bool ActiveObject::post(const Event& event) {
    return queue_.push(event);
}

void ActiveObject::dispatchSync(const Event& event) {
    dispatch(event);
}

void ActiveObject::runLoop() {
    Event event;
    while (queue_.popWait(event)) {
        if (event.signal == Signal::Shutdown) {
            dispatch(event);
            running_.store(false);
            break;
        }
        dispatch(event);
    }
    running_.store(false);
}

}  // namespace fridge::bsw
