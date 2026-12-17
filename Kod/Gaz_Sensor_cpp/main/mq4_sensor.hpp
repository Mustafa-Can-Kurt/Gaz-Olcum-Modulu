#pragma once

#include <memory>

#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_oneshot.h"

#include "sensor_queue.hpp"

// MQ-4 methane sensor: reads its ADC channel and queues ppm values.
class Mq4Sensor {
public:
    // The ADC unit and calibration handles are owned by the caller.
    Mq4Sensor(adc_oneshot_unit_handle_t adc, adc_cali_handle_t cali);

    // Takes one reading, converts it to ppm and pushes it to the queue.
    void sample();

    // Non-owning pointer, valid for the lifetime of this object.
    SensorQueue* queue();

private:
    adc_oneshot_unit_handle_t adc_;
    adc_cali_handle_t cali_;
    std::unique_ptr<SensorQueue> queue_;
    volatile int lastRaw_ = 0;
    volatile int samplesSinceLog_ = 0;
};
