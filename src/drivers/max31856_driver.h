#pragma once

#include <Adafruit_MAX31856.h>
#include <SPI.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#include "interfaces/sensor_interface.h"

/**
 * @brief Driver for MAX31856 SPI thermocouple-to-digital converter (Type-K).
 */
class Max31856Driver : public ISensor {
public:
    Max31856Driver(int8_t cs_pin,
                   SPIClass& spi,
                   SemaphoreHandle_t spi_mutex = nullptr);

    bool begin() override;
    bool isReady() const override { return ready_; }
    const char* name() const override { return "MAX31856"; }

    /**
     * @brief Read panel surface temperature (C) and hardware fault register.
     * @param temperature_c Output thermocouple temperature in degrees Celsius.
     * @param fault_out Raw MAX31856 fault status byte (0 = no fault).
     * @return true if SPI read succeeded, fault register is 0, and value is in range.
     */
    bool read(float& temperature_c, uint8_t& fault_out);

    /**
     * @brief Read internal cold-junction temperature (C) for diagnostics.
     */
    bool readColdJunction(float& cj_temp_c);

private:
    int8_t cs_pin_;
    SPIClass& spi_;
    SemaphoreHandle_t spi_mutex_;
    Adafruit_MAX31856 max31856_;
    bool ready_ = false;
};
