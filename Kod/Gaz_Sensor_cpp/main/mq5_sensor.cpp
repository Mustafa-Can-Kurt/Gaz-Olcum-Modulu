#include "mq5_sensor.hpp"

#include <algorithm>
#include <cmath>

#include "esp_attr.h"
#include "esp_err.h"
#include "esp_log.h"

#include "config.hpp"

namespace {

DRAM_ATTR constexpr const char* kTag = "mq5";

// MQ-5 LPG / natural gas approximation: ppm = a * (Rs / R0) ^ b
DRAM_ATTR constexpr float kCurveA = 80.897f;
DRAM_ATTR constexpr float kCurveB = -2.431f;

DRAM_ATTR constexpr int kLogEverySamples = 25;

}  // namespace

IRAM_ATTR Mq5Sensor::Mq5Sensor(adc_oneshot_unit_handle_t adc, adc_cali_handle_t cali)
    : adc_(adc), cali_(cali), queue_(std::make_unique<SensorQueue>()) {
    adc_oneshot_chan_cfg_t channelConfig = {};
    channelConfig.atten = cfg::kAdcAtten;
    channelConfig.bitwidth = ADC_BITWIDTH_DEFAULT;
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc_, cfg::kMq5Channel, &channelConfig));
}

IRAM_ATTR void Mq5Sensor::sample() {
    int raw = 0;
    esp_err_t err = adc_oneshot_read(adc_, cfg::kMq5Channel, &raw);
    if (err != ESP_OK) {
        ESP_LOGW(kTag, "ADC read failed: %s", esp_err_to_name(err));
        return;
    }
    lastRaw_ = raw;

    int millivolts = 0;
    err = adc_cali_raw_to_voltage(cali_, raw, &millivolts);
    if (err != ESP_OK) {
        ESP_LOGW(kTag, "ADC calibration failed: %s", esp_err_to_name(err));
        return;
    }

    const float rs = cfg::rsKohm(millivolts);
    const float ppm = std::clamp(kCurveA * std::pow(rs / cfg::kMq5R0Kohm, kCurveB),
                                 0.0f, cfg::kMaxPpm);
    queue_->push(ppm);

    sampleCount_ = sampleCount_ + 1;
    if (sampleCount_ >= kLogEverySamples) {
        sampleCount_ = 0;
        ESP_LOGI(kTag, "Rs=%.2f kOhm, ppm=%.1f", rs, ppm);
    }
}

IRAM_ATTR SensorQueue* Mq5Sensor::queue() {
    return queue_.get();
}
