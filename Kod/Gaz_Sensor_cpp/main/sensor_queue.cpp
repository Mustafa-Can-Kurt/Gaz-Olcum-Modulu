#include "sensor_queue.hpp"

#include "config.hpp"
#include "esp_attr.h"

IRAM_ATTR SensorQueue::SensorQueue()
    : queue_(std::make_unique<std::queue<float>>()) {}

IRAM_ATTR void SensorQueue::push(float ppm) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (queue_->size() >= cfg::kQueueCapacity) {
        queue_->pop();
    }
    queue_->push(ppm);
}

IRAM_ATTR std::optional<float> SensorQueue::drainLatest() {
    std::lock_guard<std::mutex> lock(mutex_);
    std::optional<float> latest;
    while (!queue_->empty()) {
        latest = queue_->front();
        queue_->pop();
    }
    return latest;
}
