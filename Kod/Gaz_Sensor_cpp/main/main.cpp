// Memory placement
// ----------------
//  - Functions: IRAM, via IRAM_ATTR on their definitions.
//  - Objects and queues: heap, which is internal DRAM.
//  - Static data (globals, constant arrays, screen labels): DRAM, via DRAM_ATTR.
//  - ESP-IDF and libstdc++ internals: remain in flash.

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <memory>

#include "esp_attr.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "config.hpp"
#include "device_context.hpp"
#include "lcd_display.hpp"
#include "mq7_sensor.hpp"
#include "mq4_sensor.hpp"
#include "mq5_sensor.hpp"
#include "sensor_queue.hpp"

namespace {

DRAM_ATTR constexpr std::uint32_t kSamplingStackBytes = 4096;
DRAM_ATTR constexpr UBaseType_t kSamplingPriority = 5;
DRAM_ATTR constexpr TickType_t kSamplePeriodTicks = pdMS_TO_TICKS(cfg::kSamplePeriodMs);
DRAM_ATTR constexpr TickType_t kPollTicks = pdMS_TO_TICKS(20);
DRAM_ATTR constexpr std::size_t kScreenCount = 3;

// Bytes \001, \002, \003 are the custom LCD glyphs for u-umlaut, dotless i, soft g.
DRAM_ATTR const char kMq7Label[] = "CO:";
DRAM_ATTR const char kMq4Label[] = "Metan Gaz\002:";
DRAM_ATTR const char kMq5Label[] = "Yan\002c\002 Gaz:";
DRAM_ATTR const char* const kLabels[kScreenCount] = {kMq7Label, kMq4Label, kMq5Label};

}  // namespace

static DRAM_ATTR std::unique_ptr<DeviceContext> gDevices;
static DRAM_ATTR volatile std::size_t gScreenIndex = 0;
static DRAM_ATTR volatile std::int64_t gPhaseStartUs = 0;  // start of warm-up or current screen

static IRAM_ATTR void samplingTask(void* arg) {
    const DeviceContext* devices = static_cast<const DeviceContext*>(arg);
    TickType_t lastWake = xTaskGetTickCount();
    while (true) {
        devices->mq7()->sample();
        devices->mq4()->sample();
        devices->mq5()->sample();
        xTaskDelayUntil(&lastWake, kSamplePeriodTicks);
    }
}

// Sleeps, feeding the watchdog, until durationUs has passed since gPhaseStartUs.
static IRAM_ATTR void waitForPhaseEnd(std::int64_t durationUs) {
    while (esp_timer_get_time() - gPhaseStartUs < durationUs) {
        vTaskDelay(kPollTicks);
    }
}

extern "C" IRAM_ATTR void app_main(void) {
    gDevices = std::make_unique<DeviceContext>();

    if (xTaskCreate(samplingTask, "sampling", kSamplingStackBytes, gDevices.get(),
                    kSamplingPriority, nullptr) != pdPASS) {
        abort();
    }

    LcdDisplay* display = gDevices->display();
    display->init();

    display->showWaiting();
    gPhaseStartUs = esp_timer_get_time();
    waitForPhaseEnd(cfg::kWarmupUs);

    SensorQueue* const queues[kScreenCount] = {
        gDevices->mq7()->queue(),
        gDevices->mq4()->queue(),
        gDevices->mq5()->queue(),
    };

    gPhaseStartUs = esp_timer_get_time();
    while (true) {
        const std::size_t index = gScreenIndex;
        display->showReading(kLabels[index], queues[index]);
        waitForPhaseEnd(cfg::kScreenPeriodUs);
        // Advance by the period, not to "now", so the screen timing does not drift.
        gPhaseStartUs = gPhaseStartUs + cfg::kScreenPeriodUs;
        // After an overrun, resync so that the following screens do not fire back to back.
        if (esp_timer_get_time() - gPhaseStartUs >= cfg::kScreenPeriodUs) {
            gPhaseStartUs = esp_timer_get_time();
        }
        gScreenIndex = (index + 1) % kScreenCount;
    }
}
