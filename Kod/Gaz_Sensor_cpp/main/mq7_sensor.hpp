#pragma once

#include <memory>

#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_oneshot.h"

#include "sensor_queue.hpp"

// MQ-7 carbon monoxide (CO) sensor. Owns its ppm queue.
class Mq7Sensor {
public:
    Mq7Sensor(adc_oneshot_unit_handle_t adc, adc_cali_handle_t cali);

    // Takes one reading, converts it to ppm and pushes it to the queue.
    void sample();

    // Non-owning pointer for the display.
    SensorQueue* queue();

private:
    adc_oneshot_unit_handle_t adc_;
    adc_cali_handle_t cali_;
    std::unique_ptr<SensorQueue> queue_;
    volatile int lastRaw_;
    volatile int sampleCount_;
};
