#pragma once

#include <memory>
#include <type_traits>

#include "driver/i2c_master.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_oneshot.h"

class Mq7Sensor;
class Mq4Sensor;
class Mq5Sensor;
class LcdDisplay;

// Owns every hardware object. Getters return non-owning raw addresses that stay
// valid as long as the DeviceContext lives.
class DeviceContext {
public:
    DeviceContext();
    ~DeviceContext();

    DeviceContext(const DeviceContext&) = delete;
    DeviceContext& operator=(const DeviceContext&) = delete;

    adc_oneshot_unit_handle_t adcUnit() const;
    adc_cali_handle_t adcCali() const;
    i2c_master_bus_handle_t i2cBus() const;
    i2c_master_dev_handle_t lcdDevice() const;
    Mq7Sensor* mq7() const;
    Mq4Sensor* mq4() const;
    Mq5Sensor* mq5() const;
    LcdDisplay* display() const;

private:
    struct AdcUnitDeleter {
        void operator()(adc_oneshot_unit_handle_t handle) const;
    };
    struct AdcCaliDeleter {
        void operator()(adc_cali_handle_t handle) const;
    };
    struct I2cBusDeleter {
        void operator()(i2c_master_bus_handle_t handle) const;
    };
    struct I2cDeviceDeleter {
        void operator()(i2c_master_dev_handle_t handle) const;
    };

    template <typename Handle, typename Deleter>
    using HandlePtr = std::unique_ptr<std::remove_pointer_t<Handle>, Deleter>;

    // Declared in construction-dependency order; destroyed in reverse.
    HandlePtr<adc_oneshot_unit_handle_t, AdcUnitDeleter> adcUnit_;
    HandlePtr<adc_cali_handle_t, AdcCaliDeleter> adcCali_;
    HandlePtr<i2c_master_bus_handle_t, I2cBusDeleter> i2cBus_;
    HandlePtr<i2c_master_dev_handle_t, I2cDeviceDeleter> lcdDevice_;
    std::unique_ptr<Mq7Sensor> mq7_;
    std::unique_ptr<Mq4Sensor> mq4_;
    std::unique_ptr<Mq5Sensor> mq5_;
    std::unique_ptr<LcdDisplay> display_;
};
