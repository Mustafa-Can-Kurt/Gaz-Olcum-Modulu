#pragma once

#include <cstddef>
#include <cstdint>

#include "driver/i2c_master.h"

#include "sensor_queue.hpp"

// 16x2 HD44780 behind a PCF8574T I2C backpack (4-bit mode).
class LcdDisplay {
public:
    // Turkish letters stored in CGRAM. Use these bytes inside labels, written as
    // octal escapes (never \x, which absorbs following hex letters):
    //   "L\001tfen" -> "Lütfen"
    // Slot 0 is unused because '\0' terminates a C string.
    static constexpr char kCharUUmlaut = '\001';   // ü
    static constexpr char kCharDotlessI = '\002';  // ı
    static constexpr char kCharGBreve = '\003';    // ğ

    // The device handle is owned by the caller.
    explicit LcdDisplay(i2c_master_dev_handle_t device);

    // HD44780 4-bit init sequence, loads the custom characters and clears.
    void init();

    // Row 0 "Lütfen", row 1 "Bekleyiniz".
    void showWaiting();

    // Row 0 = label, row 1 = "<int> ppm" with the newest queued sample,
    // or "--- ppm" if the queue is empty. Drains the queue.
    void showReading(const char* label, SensorQueue* queue);

private:
    static constexpr std::size_t kColumns = 16;
    static constexpr std::size_t kRows = 2;

    void writeNibble(std::uint8_t value, std::uint8_t mode);
    void writeByte(std::uint8_t value, std::uint8_t mode);
    void command(std::uint8_t value);
    void data(std::uint8_t value);
    void loadCustomChars();
    void writeRow(std::size_t row, const char* text);  // pads to kColumns
    void transmit(const std::uint8_t* bytes, std::size_t length);

    i2c_master_dev_handle_t device_;
};
