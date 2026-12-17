#pragma once

#include <memory>

#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_oneshot.h"

#include "sensor_queue.hpp"

// MQ-5 gas sensor (LPG / natural gas) on cfg::kMq5Channel.
class Mq5Sensor {
public:
    // Configures the ADC channel. The adc and cali handles are not owned.
    Mq5Sensor(adc_oneshot_unit_handle_t adc, adc_cali_handle_t cali);

    // Takes one reading, converts it to ppm and pushes it to the queue.
    void sample();

    // Non-owning address for the display.
    SensorQueue* queue();

private:
    adc_oneshot_unit_handle_t adc_;
    adc_cali_handle_t cali_;
    std::unique_ptr<SensorQueue> queue_;
    volatile int lastRaw_ = 0;
    int sampleCount_ = 0;  // samples since the last Rs log
};
