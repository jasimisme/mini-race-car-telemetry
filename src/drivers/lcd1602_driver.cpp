#include "drivers/lcd1602_driver.h"

#include <string.h>

#include "common/bus_lock.h"
#include "config/system_config.h"

namespace {
    // PCF8574 -> HD44780 standard pin mapping: P0=RS, P1=RW, P2=EN, P3=BL, P4..P7=D4..D7
    constexpr uint8_t LCD_BIT_RS        = 0x01;
    constexpr uint8_t LCD_BIT_EN        = 0x04;
    constexpr uint8_t LCD_BIT_BACKLIGHT = 0x08;

    constexpr uint8_t LCD_CMD_CLEAR       = 0x01;
    constexpr uint8_t LCD_CMD_ENTRY_MODE  = 0x06; // Increment cursor, no shift
    constexpr uint8_t LCD_CMD_DISPLAY_ON  = 0x0C; // Display ON, cursor OFF, blink OFF
    constexpr uint8_t LCD_CMD_FUNC_4BIT   = 0x28; // 4-bit mode, 2 lines, 5x8 font
    constexpr uint8_t LCD_CMD_SET_DDRAM   = 0x80;
} // namespace

Lcd1602Driver::Lcd1602Driver(TwoWire& wire,
                             uint8_t address,
                             uint8_t cols,
                             uint8_t rows,
                             SemaphoreHandle_t i2c_mutex)
    : wire_(wire),
      address_(address),
      cols_(cols),
      rows_(rows),
      i2c_mutex_(i2c_mutex),
      backlight_mask_(LCD_BIT_BACKLIGHT) {}

bool Lcd1602Driver::begin() {
    BusGuard lock(i2c_mutex_, pdMS_TO_TICKS(SystemConfig::BUS_MUTEX_TIMEOUT_MS));
    if (i2c_mutex_ != nullptr && !lock.isLocked()) {
        ready_ = false;
        return false;
    }

    // Probe PCF8574 presence on I2C bus
    wire_.beginTransmission(address_);
    if (wire_.endTransmission() != 0) {
        ready_ = false;
        return false;
    }

    delay(50);
    if (!expanderWrite(backlight_mask_)) {
        ready_ = false;
        return false;
    }

    // HD44780 4-bit initialization sequence
    if (!write4Bits(0x30)) {
        ready_ = false;
        return false;
    }
    delayMicroseconds(4500);
    if (!write4Bits(0x30)) {
        ready_ = false;
        return false;
    }
    delayMicroseconds(4500);
    if (!write4Bits(0x30)) {
        ready_ = false;
        return false;
    }
    delayMicroseconds(150);
    if (!write4Bits(0x20)) {
        ready_ = false;
        return false;
    }

    if (!sendByte(LCD_CMD_FUNC_4BIT, 0) ||
        !sendByte(LCD_CMD_DISPLAY_ON, 0) ||
        !sendByte(LCD_CMD_CLEAR, 0)) {
        ready_ = false;
        return false;
    }
    delayMicroseconds(2000);

    if (!sendByte(LCD_CMD_ENTRY_MODE, 0)) {
        ready_ = false;
        return false;
    }

    ready_ = true;
    return true;
}

bool Lcd1602Driver::setBacklight(bool enabled) {
    backlight_mask_ = enabled ? LCD_BIT_BACKLIGHT : 0x00;
    if (!ready_) {
        return false;
    }

    BusGuard lock(i2c_mutex_, pdMS_TO_TICKS(SystemConfig::BUS_MUTEX_TIMEOUT_MS));
    if (i2c_mutex_ != nullptr && !lock.isLocked()) {
        return false;
    }
    return expanderWrite(backlight_mask_);
}

bool Lcd1602Driver::clear() {
    if (!ready_) {
        return false;
    }

    BusGuard lock(i2c_mutex_, pdMS_TO_TICKS(SystemConfig::BUS_MUTEX_TIMEOUT_MS));
    if (i2c_mutex_ != nullptr && !lock.isLocked()) {
        return false;
    }

    const bool ok = sendByte(LCD_CMD_CLEAR, 0);
    delayMicroseconds(2000);
    return ok;
}

bool Lcd1602Driver::writeLines(const char* line0, const char* line1) {
    if (!ready_) {
        return false;
    }

    BusGuard lock(i2c_mutex_, pdMS_TO_TICKS(SystemConfig::BUS_MUTEX_TIMEOUT_MS));
    if (i2c_mutex_ != nullptr && !lock.isLocked()) {
        return false;
    }

    const char* lines[2] = {
        (line0 != nullptr) ? line0 : "",
        (line1 != nullptr) ? line1 : ""
    };
    const uint8_t row_offsets[2] = {0x00, 0x40};
    const uint8_t max_rows = (rows_ < 2) ? rows_ : 2;

    for (uint8_t r = 0; r < max_rows; ++r) {
        if (!sendByte(LCD_CMD_SET_DDRAM | row_offsets[r], 0)) {
            return false;
        }
        const size_t len = strlen(lines[r]);
        for (uint8_t c = 0; c < cols_; ++c) {
            const uint8_t ch = (c < len) ? static_cast<uint8_t>(lines[r][c]) : ' ';
            if (!sendByte(ch, LCD_BIT_RS)) {
                return false;
            }
        }
    }
    return true;
}

bool Lcd1602Driver::write4Bits(uint8_t nibble_with_rs) {
    if (!expanderWrite(nibble_with_rs)) {
        return false;
    }
    return pulseEnable(nibble_with_rs);
}

bool Lcd1602Driver::sendByte(uint8_t value, uint8_t rs_bit) {
    const uint8_t high_nib = (value & 0xF0) | rs_bit;
    const uint8_t low_nib  = ((value << 4) & 0xF0) | rs_bit;
    return write4Bits(high_nib) && write4Bits(low_nib);
}

bool Lcd1602Driver::expanderWrite(uint8_t data) {
    wire_.beginTransmission(address_);
    wire_.write(data | backlight_mask_);
    return (wire_.endTransmission() == 0);
}

bool Lcd1602Driver::pulseEnable(uint8_t data) {
    if (!expanderWrite(data | LCD_BIT_EN)) {
        return false;
    }
    delayMicroseconds(1);
    if (!expanderWrite(data & ~LCD_BIT_EN)) {
        return false;
    }
    delayMicroseconds(50);
    return true;
}
