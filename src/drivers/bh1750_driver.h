#pragma once

#include <BH1750.h>
#include <Wire.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#include "interfaces/sensor_interface.h"

/**
 * @brief Driver for BH1750 I2C ambient light sensor (illuminance in lux).
 */
class Bh1750Driver : public ISensor {
public:
    Bh1750Driver(TwoWire& wire,
                 uint8_t address,
                 SemaphoreHandle_t i2c_mutex = nullptr);

    bool begin() override;
    bool isReady() const override { return ready_; }
    const char* name() const override { return "BH1750"; }

    /**
     * @brief Read ambient illuminance in lux (no uncalibrated conversion to W/m^2).
     * @return true if reading succeeded and is within valid bounds.
     */
    bool read(float& light_lux);

private:
    TwoWire& wire_;
    uint8_t address_;
    SemaphoreHandle_t i2c_mutex_;
    BH1750 bh1750_;
    bool ready_ = false;
};
