#pragma once

#include <Arduino.h>

namespace SensorConfig {

    // -------------------------------------------------------------------------
    // I2C Bus Pin Mapping (ESP32-S3 N16R8) - Shared by INA219 and BH1750
    // -------------------------------------------------------------------------
    constexpr int8_t I2C_SDA_PIN  = 8;
    constexpr int8_t I2C_SCL_PIN  = 9;
    constexpr uint32_t I2C_FREQ_HZ = 100000; // 100 kHz standard mode for reliable bus integrity

    // I2C 7-bit Slave Addresses
    constexpr uint8_t INA219_I2C_ADDR = 0x40; // Default (A0=GND, A1=GND)
    constexpr uint8_t BH1750_I2C_ADDR = 0x23; // Default (ADDR=LOW)
    constexpr uint8_t LCD_I2C_ADDR    = 0x27; // PCF8574 default (0x27 or 0x3F)

    // LCD 1602 Geometry
    constexpr uint8_t LCD_COLS = 16;
    constexpr uint8_t LCD_ROWS = 2;

    // -------------------------------------------------------------------------
    // SPI Bus Pin Mapping (ESP32-S3 N16R8) - Shared by MAX31856 and MicroSD
    // Note: GPIO 26-37 are reserved for Flash and Octal PSRAM on N16R8 modules.
    // -------------------------------------------------------------------------
    constexpr int8_t SPI_SCK_PIN      = 12;
    constexpr int8_t SPI_MISO_PIN     = 13;
    constexpr int8_t SPI_MOSI_PIN     = 11;
    constexpr int8_t MAX31856_CS_PIN  = 14;
    constexpr int8_t SD_CS_PIN        = 10;

    // SPI Clock Speeds (conservative for jumper wiring; increase after bench verification)
    constexpr uint32_t MAX31856_SPI_FREQ_HZ = 1000000; // 1 MHz (MAX31856 uses SPI Mode 1 or 3)
    constexpr uint32_t SD_SPI_FREQ_HZ       = 4000000; // 4 MHz (MicroSD uses SPI Mode 0)

    // -------------------------------------------------------------------------
    // INA219 Electrical & Calibration Limits
    // Panel: Voc = 22.5 V, Isc = 0.59 A | INA219 Bus Max: 26 V
    // -------------------------------------------------------------------------
    constexpr float INA219_SHUNT_OHMS       = 0.1f;  // Standard R100 onboard shunt
    constexpr float VOLTAGE_VALID_MIN_V     = -0.5f; // Allow small ADC zero-offset
    constexpr float VOLTAGE_VALID_MAX_V     = 26.5f; // INA219 max bus range is 26 V
    constexpr float CURRENT_VALID_MIN_A     = -0.2f; // Allow small reverse leakage/offset
    constexpr float CURRENT_VALID_MAX_A     = 3.2f;  // Max measurable with 0.1 ohm shunt

    // -------------------------------------------------------------------------
    // BH1750 Ambient Light Limits (illuminance in lux, NOT W/m^2)
    // -------------------------------------------------------------------------
    constexpr float LIGHT_VALID_MIN_LUX     = 0.0f;
    constexpr float LIGHT_VALID_MAX_LUX     = 65535.0f;

    // -------------------------------------------------------------------------
    // MAX31856 + Type-K Thermocouple Limits
    // -------------------------------------------------------------------------
    constexpr float TEMP_VALID_MIN_C        = -40.0f;
    constexpr float TEMP_VALID_MAX_C        = 150.0f;

    // -------------------------------------------------------------------------
    // MicroSD CSV Storage Configuration
    // -------------------------------------------------------------------------
    constexpr const char* SD_CSV_FILE_PATH  = "/solar_monitoring.csv";

} // namespace SensorConfig
