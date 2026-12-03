#pragma once

#include <Adafruit_BMP280.h>
#include <SPI.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#include "interfaces/sensor_interface.h"

/**
 * @brief Driver for GY-BMP280 SPI barometric pressure & ambient temperature sensor.
 */
class Bmp280Driver : public ISensor {
public:
    Bmp280Driver(int8_t cs_pin,
                 SPIClass& spi,
                 SemaphoreHandle_t spi_mutex = nullptr);

    bool begin() override;
    bool isReady() const override { return ready_; }
    const char* name() const override { return "GY-BMP280"; }

    /**
     * @brief Read ambient temperature (C) and barometric pressure (hPa).
     * @param ambient_temp_c Output ambient temperature in degrees Celsius.
     * @param pressure_hpa Output barometric pressure in hectopascals (hPa).
     * @param temp_valid Output flag indicating temperature validity.
     * @param pressure_valid Output flag indicating pressure validity.
     * @return true if SPI read succeeded and at least one metric is valid.
     */
    bool read(float& ambient_temp_c,
              float& pressure_hpa,
              bool& temp_valid,
              bool& pressure_valid);

private:
    int8_t cs_pin_;
    SPIClass& spi_;
    SemaphoreHandle_t spi_mutex_;
    Adafruit_BMP280 bmp280_;
    bool ready_ = false;
};
