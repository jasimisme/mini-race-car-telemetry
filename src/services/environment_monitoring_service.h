#pragma once

#include <stdint.h>

/**
 * @brief Validates GY-BMP280 ambient temperature (C) and barometric pressure (hPa).
 */
class EnvironmentMonitoringService {
public:
    struct Output {
        float ambient_temp_c = 0.0f;
        float pressure_hpa   = 0.0f;
        bool  ambient_valid  = false;
        bool  pressure_valid = false;
    };

    Output update(float ambient_temp_c,
                  float pressure_hpa,
                  bool ambient_sample_valid,
                  bool pressure_sample_valid);

    uint32_t consecutiveErrors() const { return consecutive_errors_; }

private:
    uint32_t consecutive_errors_ = 0;
};
