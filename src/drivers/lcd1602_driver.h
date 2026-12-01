#pragma once

#include <Wire.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <stdint.h>

/**
 * @brief Lightweight I2C driver for LCD 1602 (PCF8574 backpack) over shared TwoWire.
 *
 * Never calls Wire.begin() so existing GPIO 8/9 pin configuration is preserved.
 * Protects all I2C transfers with the shared I2C FreeRTOS mutex.
 */
class Lcd1602Driver {
public:
    Lcd1602Driver(TwoWire& wire,
                  uint8_t address,
                  uint8_t cols = 16,
                  uint8_t rows = 2,
                  SemaphoreHandle_t i2c_mutex = nullptr);

    bool begin();
    bool isReady() const { return ready_; }

    bool setBacklight(bool enabled);
    bool clear();

    /**
     * @brief Write both lines padded/truncated to 16 chars to avoid screen flicker.
     */
    bool writeLines(const char* line0, const char* line1);

private:
    bool write4Bits(uint8_t nibble_with_rs);
    bool sendByte(uint8_t value, uint8_t rs_bit);
    bool expanderWrite(uint8_t data);
    bool pulseEnable(uint8_t data);

    TwoWire& wire_;
    uint8_t address_;
    uint8_t cols_;
    uint8_t rows_;
    SemaphoreHandle_t i2c_mutex_;
    uint8_t backlight_mask_;
    bool ready_ = false;
};
