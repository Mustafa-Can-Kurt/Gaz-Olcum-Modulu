#include "mq4_sensor.hpp"

#include <algorithm>
#include <cmath>

#include "esp_attr.h"
#include "esp_err.h"
#include "esp_log.h"

#include "config.hpp"

namespace {

DRAM_ATTR constexpr const char* kTag = "mq4";
// MQ-4 methane approximation: ppm = a * (Rs / R0) ^ b
DRAM_ATTR constexpr float kCurveA = 1012.7f;
DRAM_ATTR constexpr float kCurveB = -2.786f;
DRAM_ATTR constexpr int kLogEverySamples = 25;

}  // namespace

IRAM_ATTR Mq4Sensor::Mq4Sensor(adc_oneshot_unit_handle_t adc, adc_cali_handle_t cali)
    : adc_(adc), cali_(cali), queue_(std::make_unique<SensorQueue>())
{
    const adc_oneshot_chan_cfg_t channelConfig = {
        .atten = cfg::kAdcAtten,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc_, cfg::kMq4Channel, &channelConfig));
}

IRAM_ATTR void Mq4Sensor::sample()
{
    int raw = 0;
    esp_err_t err = adc_oneshot_read(adc_, cfg::kMq4Channel, &raw);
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
    const float ppm = std::clamp(kCurveA * std::pow(rs / cfg::kMq4R0Kohm, kCurveB),
                                 0.0f, cfg::kMaxPpm);
    queue_->push(ppm);

    const int count = samplesSinceLog_ + 1;
    if (count >= kLogEverySamples) {
        samplesSinceLog_ = 0;
        ESP_LOGI(kTag, "Rs = %.2f kOhm, ppm = %.1f", rs, ppm);
    } else {
        samplesSinceLog_ = count;
    }
}

IRAM_ATTR SensorQueue* Mq4Sensor::queue()
{
    return queue_.get();
}
