#include "services/temperature_monitoring_service.h"

#include <math.h>

#include "config/sensor_config.h"

TemperatureMonitoringService::Output TemperatureMonitoringService::update(
    float temperature_c,
    uint8_t fault_code,
    bool sample_valid) {
    Output out{};
    out.fault_code   = fault_code;
    last_fault_code_ = fault_code;

    const bool in_range =
        sample_valid &&
        (fault_code == 0) &&
        isfinite(temperature_c) &&
        (temperature_c >= SensorConfig::TEMP_VALID_MIN_C) &&
        (temperature_c <= SensorConfig::TEMP_VALID_MAX_C);

    if (!in_range) {
        ++consecutive_errors_;
        out.valid = false;
        return out;
    }

    consecutive_errors_ = 0;
    out.temperature_c = temperature_c;
    out.valid         = true;
    return out;
}
