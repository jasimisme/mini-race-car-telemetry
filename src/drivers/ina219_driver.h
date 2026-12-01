#pragma once

#include <Adafruit_INA219.h>
#include <Wire.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#include "interfaces/sensor_interface.h"

/**
 * @brief Driver for INA219 I2C voltage/current sensor (0-26 V bus range).
 */
class Ina219Driver : public ISensor {
public:
    Ina219Driver(TwoWire& wire,
                 uint8_t address,
                 SemaphoreHandle_t i2c_mutex = nullptr);

    bool begin() override;
    bool isReady() const override { return ready_; }
    const char* name() const override { return "INA219"; }

    /**
     * @brief Read bus voltage (V) and current (A) with range & I2C validity checks.
     * @return true if I2C transactions succeeded and values are within valid bounds.
     */
    bool read(float& voltage_v, float& current_a);

private:
    TwoWire& wire_;
    uint8_t address_;
    SemaphoreHandle_t i2c_mutex_;
    Adafruit_INA219 ina219_;
    bool ready_ = false;
};
