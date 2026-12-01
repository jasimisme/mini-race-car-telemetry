#pragma once

#include <stdint.h>

/**
 * @brief Validates solar panel surface temperature readings (C) and tracks
 *        MAX31856 thermocouple fault diagnostics.
 */
class TemperatureMonitoringService {
public:
    struct Output {
        float   temperature_c = 0.0f;
        uint8_t fault_code    = 0;
        bool    valid         = false;
    };

    Output update(float temperature_c, uint8_t fault_code, bool sample_valid);

    uint8_t lastFaultCode() const { return last_fault_code_; }
    uint32_t consecutiveErrors() const { return consecutive_errors_; }

private:
    uint8_t  last_fault_code_    = 0;
    uint32_t consecutive_errors_ = 0;
};
