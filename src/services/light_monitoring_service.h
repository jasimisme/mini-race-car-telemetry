#pragma once

#include <stdint.h>

/**
 * @brief Validates ambient light illuminance readings in lux (BH1750).
 *
 * Note: Does not convert lux to solar irradiance (W/m^2) without a validated
 * calibration curve.
 */
class LightMonitoringService {
public:
    struct Output {
        float light_lux = 0.0f;
        bool  valid     = false;
    };

    Output update(float light_lux, bool sample_valid);
    uint32_t consecutiveErrors() const { return consecutive_errors_; }

private:
    uint32_t consecutive_errors_ = 0;
};
