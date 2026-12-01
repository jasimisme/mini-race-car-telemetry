#include "services/power_monitoring_service.h"

#include <math.h>

#include "config/sensor_config.h"

PowerMonitoringService::Output PowerMonitoringService::update(float voltage_v,
                                                              float current_a,
                                                              bool sample_valid,
                                                              int64_t monotonic_us) {
    Output out{};
    out.energy_wh = energy_wh_;

    const bool in_range =
        sample_valid &&
        isfinite(voltage_v) &&
        isfinite(current_a) &&
        (voltage_v >= SensorConfig::VOLTAGE_VALID_MIN_V) &&
        (voltage_v <= SensorConfig::VOLTAGE_VALID_MAX_V) &&
        (current_a >= SensorConfig::CURRENT_VALID_MIN_A) &&
        (current_a <= SensorConfig::CURRENT_VALID_MAX_A);

    if (!in_range) {
        ++consecutive_errors_;
        has_last_sample_ = false; // Do not integrate across invalid measurement gaps
        out.valid = false;
        return out;
    }

    consecutive_errors_ = 0;
    float power_w = voltage_v * current_a;
    if (power_w < 0.0f) {
        power_w = 0.0f;
    }

    if (has_last_sample_) {
        const int64_t delta_us = monotonic_us - last_monotonic_us_;
        if (delta_us > 0 && delta_us <= MAX_INTEGRATION_DT_US) {
            const double delta_hours = static_cast<double>(delta_us) / 3600000000.0;
            energy_wh_ += static_cast<double>(power_w) * delta_hours;
        }
    }

    last_monotonic_us_ = monotonic_us;
    has_last_sample_   = true;

    out.voltage_v = voltage_v;
    out.current_a = current_a;
    out.power_w   = power_w;
    out.energy_wh = energy_wh_;
    out.valid     = true;
    return out;
}

void PowerMonitoringService::resetEnergy() {
    energy_wh_       = 0.0;
    has_last_sample_ = false;
}
