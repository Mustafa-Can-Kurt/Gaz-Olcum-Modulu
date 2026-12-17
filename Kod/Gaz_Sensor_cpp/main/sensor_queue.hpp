#pragma once

#include <memory>
#include <mutex>
#include <optional>
#include <queue>

// Thread-safe ppm queue: one per sensor, owned by that sensor class.
// Capacity is cfg::kQueueCapacity; when full, the oldest sample is dropped.
class SensorQueue {
public:
    SensorQueue();

    void push(float ppm);

    // Empties the queue and returns the newest sample, or nullopt if empty.
    std::optional<float> drainLatest();

private:
    std::unique_ptr<std::queue<float>> queue_;
    std::mutex mutex_;
};
