#pragma once

#include <stdint.h>

/**
 * @brief Validates solar panel surface temperature readings (C) from DS18B20.
 */
class TemperatureMonitoringService {
public:
    struct Output {
        float temperature_c = 0.0f;
        bool  valid         = false;
    };

    Output update(float temperature_c, bool sample_valid);

    uint32_t consecutiveErrors() const { return consecutive_errors_; }

private:
    uint32_t consecutive_errors_ = 0;
};
