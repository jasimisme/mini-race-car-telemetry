#pragma once

#include <DallasTemperature.h>
#include <OneWire.h>
#include <stdint.h>

#include "interfaces/sensor_interface.h"

/**
 * @brief Non-blocking 1-Wire driver for DS18B20 panel surface temperature sensor.
 */
class Ds18b20Driver : public ISensor {
public:
    Ds18b20Driver(int8_t data_pin, uint8_t resolution_bits = 12);

    bool begin() override;
    bool isReady() const override { return ready_; }
    const char* name() const override { return "DS18B20"; }

    /**
     * @brief Read panel surface temperature (C) and trigger the next async conversion.
     * @param temperature_c Output temperature in degrees Celsius.
     * @return true if 1-Wire read succeeded and value is within valid range.
     */
    bool read(float& temperature_c);

private:
    uint32_t conversionDelayMs() const;

    int8_t            data_pin_;
    uint8_t           resolution_bits_;
    OneWire           one_wire_;
    DallasTemperature sensors_;
    DeviceAddress     device_addr_{};
    uint32_t          last_request_ms_    = 0;
    bool              conversion_pending_ = false;
    bool              ready_              = false;
};
