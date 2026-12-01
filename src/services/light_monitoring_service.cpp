#include "services/light_monitoring_service.h"

#include <math.h>

#include "config/sensor_config.h"

LightMonitoringService::Output LightMonitoringService::update(float light_lux,
                                                              bool sample_valid) {
    Output out{};

    const bool in_range =
        sample_valid &&
        isfinite(light_lux) &&
        (light_lux >= SensorConfig::LIGHT_VALID_MIN_LUX) &&
        (light_lux <= SensorConfig::LIGHT_VALID_MAX_LUX);

    if (!in_range) {
        ++consecutive_errors_;
        out.valid = false;
        return out;
    }

    consecutive_errors_ = 0;
    out.light_lux = light_lux;
    out.valid     = true;
    return out;
}
