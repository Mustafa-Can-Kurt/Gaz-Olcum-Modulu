#pragma once

#include <cstddef>
#include <cstdint>

#include "driver/gpio.h"
#include "hal/adc_types.h"

namespace cfg {

// ADC1 channels. Classic ESP32: GPIO34 = CH6 (MQ4), GPIO33 = CH5 (MQ5), GPIO32 = CH4 (MQ7).
inline constexpr adc_channel_t kMq4Channel = ADC_CHANNEL_6;
inline constexpr adc_channel_t kMq5Channel = ADC_CHANNEL_5;
inline constexpr adc_channel_t kMq7Channel = ADC_CHANNEL_4;
inline constexpr adc_atten_t kAdcAtten = ADC_ATTEN_DB_12;

// PCF8574T on I2C. GPIO6-11 are wired to the SPI flash and must not be used.
inline constexpr gpio_num_t kSdaPin = GPIO_NUM_21;
inline constexpr gpio_num_t kSclPin = GPIO_NUM_22;
inline constexpr std::uint16_t kLcdAddress = 0x27;
inline constexpr std::uint32_t kI2cHz = 100000;
inline constexpr int kI2cTimeoutMs = 100;

// Analog front end: AO -- 10k --+-- ADC pin, and 20k from the ADC pin to GND.
inline constexpr float kDividerRatio = 20.0f / (10.0f + 20.0f);  // Vadc / Vao
inline constexpr float kSensorSupplyV = 5.0f;

// Load resistor on the MQ module and fixed clean-air R0, both in kOhm.
// Calibrate: read "Rs" from the serial log in clean air, then
// R0 = Rs / clean-air ratio (MQ7 27.5, MQ4 4.4, MQ5 6.5).
inline constexpr float kRlKohm = 10.0f;
inline constexpr float kMq7R0Kohm = 10.0f;
inline constexpr float kMq4R0Kohm = 10.0f;
inline constexpr float kMq5R0Kohm = 10.0f;

inline constexpr float kMaxPpm = 99999.0f;

inline constexpr std::size_t kQueueCapacity = 64;  // oldest sample is dropped
inline constexpr std::uint32_t kSamplePeriodMs = 200;
inline constexpr std::int64_t kWarmupUs = 10LL * 1000 * 1000;
inline constexpr std::int64_t kScreenPeriodUs = 1000 * 1000;

// Sensor resistance from the voltage measured at the ADC pin.
// always_inline keeps the code inside the IRAM callers instead of a flash copy.
[[gnu::always_inline]] inline constexpr float rsKohm(int adcMillivolts) {
    float vao = (static_cast<float>(adcMillivolts) / 1000.0f) / kDividerRatio;
    if (vao < 0.01f) vao = 0.01f;
    if (vao > kSensorSupplyV - 0.01f) vao = kSensorSupplyV - 0.01f;
    return kRlKohm * (kSensorSupplyV - vao) / vao;
}

}  // namespace cfg
