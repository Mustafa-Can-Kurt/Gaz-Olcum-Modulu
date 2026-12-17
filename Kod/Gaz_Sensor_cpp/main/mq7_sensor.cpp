#include "mq7_sensor.hpp"

#include <algorithm>
#include <cmath>

#include "esp_attr.h"
#include "esp_err.h"
#include "esp_log.h"

#include "config.hpp"

namespace {

DRAM_ATTR constexpr char kTag[] = "mq7";

// MQ-7 carbon monoxide (CO) approximation: ppm = a * (Rs / R0) ^ b
DRAM_ATTR constexpr float kCurveA = 99.042f;
DRAM_ATTR constexpr float kCurveB = -1.518f;

DRAM_ATTR constexpr int kLogEverySamples = 25;

}  // namespace

IRAM_ATTR Mq7Sensor::Mq7Sensor(adc_oneshot_unit_handle_t adc, adc_cali_handle_t cali)
    : adc_(adc),
      cali_(cali),
      queue_(std::make_unique<SensorQueue>()),
      lastRaw_(0),
      sampleCount_(0) {
    adc_oneshot_chan_cfg_t channelConfig = {};
    channelConfig.atten = cfg::kAdcAtten;
    channelConfig.bitwidth = ADC_BITWIDTH_DEFAULT;
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc_, cfg::kMq7Channel, &channelConfig));
}

void IRAM_ATTR Mq7Sensor::sample() {
    int raw = 0;
    esp_err_t err = adc_oneshot_read(adc_, cfg::kMq7Channel, &raw);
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
    const float ppm = std::clamp(kCurveA * std::pow(rs / cfg::kMq7R0Kohm, kCurveB),
                                 0.0f, cfg::kMaxPpm);
    queue_->push(ppm);

    const int count = sampleCount_ + 1;
    if (count >= kLogEverySamples) {
        sampleCount_ = 0;
        ESP_LOGI(kTag, "Rs = %.2f kOhm, ppm = %.0f", rs, ppm);
    } else {
        sampleCount_ = count;
    }
}

IRAM_ATTR SensorQueue* Mq7Sensor::queue() {
    return queue_.get();
}
