#pragma once

#include <stdint.h>

/**
 * @brief Processes voltage/current samples into electrical power (W) and
 *        accumulated solar energy (Wh) using monotonic elapsed time.
 */
class PowerMonitoringService {
public:
    struct Output {
        float  voltage_v = 0.0f;
        float  current_a = 0.0f;
        float  power_w   = 0.0f;
        double energy_wh = 0.0;
        bool   valid     = false;
    };

    /**
     * @brief Update power and integrate energy for a new measurement sample.
     * @param voltage_v Measured bus voltage (V).
     * @param current_a Measured current (A).
     * @param sample_valid Hardware driver validity flag.
     * @param monotonic_us Monotonic timestamp from esp_timer_get_time().
     */
    Output update(float voltage_v,
                  float current_a,
                  bool sample_valid,
                  int64_t monotonic_us);

    void resetEnergy();
    double energyWh() const { return energy_wh_; }
    uint32_t consecutiveErrors() const { return consecutive_errors_; }

private:
    static constexpr int64_t MAX_INTEGRATION_DT_US = 10LL * 1000000LL; // 10 s guard

    double   energy_wh_          = 0.0;
    int64_t  last_monotonic_us_  = 0;
    bool     has_last_sample_    = false;
    uint32_t consecutive_errors_ = 0;
};
