#include "lcd_display.hpp"

#include <cmath>
#include <cstdio>
#include <optional>

#include "esp_attr.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "config.hpp"

namespace {

DRAM_ATTR constexpr char kTag[] = "lcd";

// PCF8574T wiring: P0=RS, P1=RW, P2=E, P3=backlight, P4..P7=D4..D7.
// RW is never set: the display is write-only.
DRAM_ATTR constexpr std::uint8_t kRs = 0x01;
DRAM_ATTR constexpr std::uint8_t kEnable = 0x04;
DRAM_ATTR constexpr std::uint8_t kBacklight = 0x08;
DRAM_ATTR constexpr std::uint8_t kModeCommand = 0x00;
DRAM_ATTR constexpr std::uint8_t kModeData = kRs;

// HD44780 instructions.
DRAM_ATTR constexpr std::uint8_t kCmdClear = 0x01;
DRAM_ATTR constexpr std::uint8_t kCmdEntryIncrement = 0x06;
DRAM_ATTR constexpr std::uint8_t kCmdDisplayOff = 0x08;
DRAM_ATTR constexpr std::uint8_t kCmdDisplayOn = 0x0C;  // cursor and blink off
DRAM_ATTR constexpr std::uint8_t kCmdFunction4Bit2Line = 0x28;
DRAM_ATTR constexpr std::uint8_t kCmdSetCgram = 0x40;
DRAM_ATTR constexpr std::uint8_t kCmdSetDdram = 0x80;
DRAM_ATTR constexpr std::uint8_t kRowOffset[] = {0x00, 0x40};

// Reset nibbles, sent while the controller may still be in 8-bit mode.
DRAM_ATTR constexpr std::uint8_t kResetNibble = 0x30;
DRAM_ATTR constexpr std::uint8_t k4BitNibble = 0x20;

DRAM_ATTR constexpr std::uint32_t kPowerUpMs = 50;
DRAM_ATTR constexpr std::uint32_t kResetLongUs = 4500;
DRAM_ATTR constexpr std::uint32_t kResetShortUs = 150;
DRAM_ATTR constexpr std::uint32_t kClearUs = 2000;

// Set after the first logged I2C error, cleared at the start of each screen
// update, so a dead bus logs one line per refresh instead of one per transfer.
DRAM_ATTR volatile bool sErrorLogged = false;

// 5x8 glyphs for CGRAM slots 1..3, in the order of the LcdDisplay::kChar* codes.
DRAM_ATTR constexpr std::size_t kGlyphRows = 8;
DRAM_ATTR constexpr std::uint8_t kFirstGlyphSlot = 1;
DRAM_ATTR constexpr std::uint8_t kGlyphs[][kGlyphRows] = {
    {0x0A, 0x00, 0x11, 0x11, 0x11, 0x13, 0x0D, 0x00},  // ü
    {0x00, 0x00, 0x0C, 0x04, 0x04, 0x04, 0x0E, 0x00},  // ı
    {0x11, 0x0E, 0x0F, 0x11, 0x11, 0x0F, 0x01, 0x0E},  // ğ
};

}  // namespace

IRAM_ATTR LcdDisplay::LcdDisplay(i2c_master_dev_handle_t device) : device_(device) {}

IRAM_ATTR void LcdDisplay::init() {
    sErrorLogged = false;
    vTaskDelay(pdMS_TO_TICKS(kPowerUpMs));

    writeNibble(kResetNibble, kModeCommand);
    esp_rom_delay_us(kResetLongUs);
    writeNibble(kResetNibble, kModeCommand);
    esp_rom_delay_us(kResetShortUs);
    writeNibble(kResetNibble, kModeCommand);
    esp_rom_delay_us(kResetShortUs);
    writeNibble(k4BitNibble, kModeCommand);
    esp_rom_delay_us(kResetShortUs);

    command(kCmdFunction4Bit2Line);
    command(kCmdDisplayOff);
    loadCustomChars();
    command(kCmdClear);  // also points the address counter back to DDRAM
    esp_rom_delay_us(kClearUs);
    command(kCmdEntryIncrement);
    command(kCmdDisplayOn);
}

IRAM_ATTR void LcdDisplay::showWaiting() {
    sErrorLogged = false;
    writeRow(0, "L\001tfen");
    writeRow(1, "Bekleyiniz");
}

IRAM_ATTR void LcdDisplay::showReading(const char* label, SensorQueue* queue) {
    std::optional<float> latest;
    if (queue != nullptr) latest = queue->drainLatest();

    char line[kColumns + 1];
    if (latest) {
        std::snprintf(line, sizeof(line), "%d ppm", static_cast<int>(std::lround(*latest)));
    } else {
        std::snprintf(line, sizeof(line), "--- ppm");
    }

    sErrorLogged = false;
    writeRow(0, label);
    writeRow(1, line);
}

// Sends the upper four bits of value, latched by the falling edge of E.
// One I2C byte takes about 90 us at 100 kHz, which covers the E pulse width.
IRAM_ATTR void LcdDisplay::writeNibble(std::uint8_t value, std::uint8_t mode) {
    const std::uint8_t idle = static_cast<std::uint8_t>((value & 0xF0) | mode | kBacklight);
    const std::uint8_t frame[] = {idle, static_cast<std::uint8_t>(idle | kEnable), idle};
    transmit(frame, sizeof(frame));
}

IRAM_ATTR void LcdDisplay::writeByte(std::uint8_t value, std::uint8_t mode) {
    const std::uint8_t high = static_cast<std::uint8_t>((value & 0xF0) | mode | kBacklight);
    const std::uint8_t low = static_cast<std::uint8_t>(((value << 4) & 0xF0) | mode | kBacklight);
    // Both nibbles in one transaction. The bus time of the following bytes
    // exceeds the 37 us execution time of ordinary instructions.
    const std::uint8_t frame[] = {
        high, static_cast<std::uint8_t>(high | kEnable), high,
        low,  static_cast<std::uint8_t>(low | kEnable),  low,
    };
    transmit(frame, sizeof(frame));
}

IRAM_ATTR void LcdDisplay::command(std::uint8_t value) {
    writeByte(value, kModeCommand);
}

IRAM_ATTR void LcdDisplay::data(std::uint8_t value) {
    writeByte(value, kModeData);
}

IRAM_ATTR void LcdDisplay::loadCustomChars() {
    std::uint8_t slot = kFirstGlyphSlot;
    for (const auto& glyph : kGlyphs) {
        command(static_cast<std::uint8_t>(kCmdSetCgram | (slot * kGlyphRows)));
        for (const std::uint8_t bits : glyph) data(bits);
        ++slot;
    }
}

IRAM_ATTR void LcdDisplay::writeRow(std::size_t row, const char* text) {
    if (row >= kRows) return;
    if (text == nullptr) text = "";

    command(static_cast<std::uint8_t>(kCmdSetDdram | kRowOffset[row]));
    for (std::size_t column = 0; column < kColumns; ++column) {
        const char c = (*text != '\0') ? *text++ : ' ';
        data(static_cast<std::uint8_t>(c));
    }
}

IRAM_ATTR void LcdDisplay::transmit(const std::uint8_t* bytes, std::size_t length) {
    // The timeout argument is in milliseconds, not ticks.
    const esp_err_t err = i2c_master_transmit(device_, bytes, length, cfg::kI2cTimeoutMs);
    if (err != ESP_OK && !sErrorLogged) {
        sErrorLogged = true;
        ESP_LOGE(kTag, "I2C transmit failed: %s", esp_err_to_name(err));
    }
}
