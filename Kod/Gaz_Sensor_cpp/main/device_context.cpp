#include "device_context.hpp"

#include <cstdint>

#include "esp_adc/adc_cali_scheme.h"
#include "esp_attr.h"
#include "esp_err.h"

#include "config.hpp"
#include "lcd_display.hpp"
#include "mq7_sensor.hpp"
#include "mq4_sensor.hpp"
#include "mq5_sensor.hpp"

namespace {

DRAM_ATTR constexpr std::uint32_t kDefaultVrefMv = 1100;  // used only without eFuse calibration
DRAM_ATTR constexpr std::uint8_t kI2cGlitchIgnoreCount = 7;
DRAM_ATTR constexpr i2c_port_num_t kI2cPortAuto = -1;

}  // namespace

IRAM_ATTR void DeviceContext::AdcUnitDeleter::operator()(adc_oneshot_unit_handle_t handle) const {
    ESP_ERROR_CHECK(adc_oneshot_del_unit(handle));
}

IRAM_ATTR void DeviceContext::AdcCaliDeleter::operator()(adc_cali_handle_t handle) const {
    ESP_ERROR_CHECK(adc_cali_delete_scheme_line_fitting(handle));
}

IRAM_ATTR void DeviceContext::I2cBusDeleter::operator()(i2c_master_bus_handle_t handle) const {
    ESP_ERROR_CHECK(i2c_del_master_bus(handle));
}

IRAM_ATTR void DeviceContext::I2cDeviceDeleter::operator()(i2c_master_dev_handle_t handle) const {
    ESP_ERROR_CHECK(i2c_master_bus_rm_device(handle));
}

IRAM_ATTR DeviceContext::DeviceContext() {
    adc_oneshot_unit_init_cfg_t unitConfig{};
    unitConfig.unit_id = ADC_UNIT_1;
    adc_oneshot_unit_handle_t unit = nullptr;
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unitConfig, &unit));
    adcUnit_.reset(unit);

    adc_cali_line_fitting_config_t caliConfig{};
    caliConfig.unit_id = ADC_UNIT_1;
    caliConfig.atten = cfg::kAdcAtten;
    caliConfig.bitwidth = ADC_BITWIDTH_DEFAULT;
    caliConfig.default_vref = kDefaultVrefMv;
    adc_cali_handle_t cali = nullptr;
    ESP_ERROR_CHECK(adc_cali_create_scheme_line_fitting(&caliConfig, &cali));
    adcCali_.reset(cali);

    i2c_master_bus_config_t busConfig{};
    busConfig.i2c_port = kI2cPortAuto;
    busConfig.sda_io_num = cfg::kSdaPin;
    busConfig.scl_io_num = cfg::kSclPin;
    busConfig.clk_source = I2C_CLK_SRC_DEFAULT;
    busConfig.glitch_ignore_cnt = kI2cGlitchIgnoreCount;
    busConfig.flags.enable_internal_pullup = 1;
    i2c_master_bus_handle_t bus = nullptr;
    ESP_ERROR_CHECK(i2c_new_master_bus(&busConfig, &bus));
    i2cBus_.reset(bus);

    i2c_device_config_t deviceConfig{};
    deviceConfig.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    deviceConfig.device_address = cfg::kLcdAddress;
    deviceConfig.scl_speed_hz = cfg::kI2cHz;
    i2c_master_dev_handle_t device = nullptr;
    ESP_ERROR_CHECK(i2c_master_bus_add_device(i2cBus(), &deviceConfig, &device));
    lcdDevice_.reset(device);

    mq7_ = std::make_unique<Mq7Sensor>(adcUnit(), adcCali());
    mq4_ = std::make_unique<Mq4Sensor>(adcUnit(), adcCali());
    mq5_ = std::make_unique<Mq5Sensor>(adcUnit(), adcCali());
    display_ = std::make_unique<LcdDisplay>(lcdDevice());
}

// Defined here, where the sensor and display types are complete.
IRAM_ATTR DeviceContext::~DeviceContext() {}

IRAM_ATTR adc_oneshot_unit_handle_t DeviceContext::adcUnit() const {
    return adcUnit_.get();
}

IRAM_ATTR adc_cali_handle_t DeviceContext::adcCali() const {
    return adcCali_.get();
}

IRAM_ATTR i2c_master_bus_handle_t DeviceContext::i2cBus() const {
    return i2cBus_.get();
}

IRAM_ATTR i2c_master_dev_handle_t DeviceContext::lcdDevice() const {
    return lcdDevice_.get();
}

IRAM_ATTR Mq7Sensor* DeviceContext::mq7() const {
    return mq7_.get();
}

IRAM_ATTR Mq4Sensor* DeviceContext::mq4() const {
    return mq4_.get();
}

IRAM_ATTR Mq5Sensor* DeviceContext::mq5() const {
    return mq5_.get();
}

IRAM_ATTR LcdDisplay* DeviceContext::display() const {
    return display_.get();
}
