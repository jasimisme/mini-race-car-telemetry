#include "services/environment_monitoring_service.h"

#include <math.h>

#include "config/sensor_config.h"

EnvironmentMonitoringService::Output EnvironmentMonitoringService::update(
    float ambient_temp_c,
    float pressure_hpa,
    bool ambient_sample_valid,
    bool pressure_sample_valid) {
    Output out{};

    const bool temp_ok =
        ambient_sample_valid &&
        isfinite(ambient_temp_c) &&
        (ambient_temp_c >= SensorConfig::AMBIENT_TEMP_VALID_MIN_C) &&
        (ambient_temp_c <= SensorConfig::AMBIENT_TEMP_VALID_MAX_C);

    const bool press_ok =
        pressure_sample_valid &&
        isfinite(pressure_hpa) &&
        (pressure_hpa >= SensorConfig::PRESSURE_VALID_MIN_HPA) &&
        (pressure_hpa <= SensorConfig::PRESSURE_VALID_MAX_HPA);

    if (temp_ok) {
        out.ambient_temp_c = ambient_temp_c;
        out.ambient_valid  = true;
    }

    if (press_ok) {
        out.pressure_hpa   = pressure_hpa;
        out.pressure_valid = true;
    }

    if (!temp_ok || !press_ok) {
        ++consecutive_errors_;
    } else {
        consecutive_errors_ = 0;
    }

    return out;
}
