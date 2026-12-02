#pragma once

#include <atomic>
#include <stdint.h>
#include <time.h>

namespace Telemetry {

    /**
     * @brief Raw I2C sensor measurements acquired periodically by I2cSensorTask.
     */
    struct I2cSensorSample {
        int64_t monotonic_us = 0;     // Monotonic timestamp from esp_timer_get_time()
        float   voltage_v    = 0.0f;  // INA219 bus voltage (V)
        float   current_a    = 0.0f;  // INA219 current (A)
        float   light_lux    = 0.0f;  // BH1750 illuminance (lux)
        bool    power_valid  = false; // True if INA219 reading is valid
        bool    light_valid  = false; // True if BH1750 reading is valid
    };

    /**
     * @brief Raw SPI sensor measurement acquired periodically by SpiSensorTask.
     */
    struct SpiSensorSample {
        int64_t monotonic_us   = 0;     // Monotonic timestamp from esp_timer_get_time()
        float   temperature_c  = 0.0f;  // MAX31856 thermocouple temperature (C)
        bool    temp_valid     = false; // True if MAX31856 reading is valid & fault-free
        uint8_t max31856_fault = 0;     // Raw MAX31856 fault register for diagnostics
    };

    /**
     * @brief Processed telemetry produced by Monitoring Task for Storage and MQTT.
     */
    struct ProcessedTelemetry {
        int64_t monotonic_us  = 0;     // Monotonic timestamp (us)
        time_t  epoch_sec     = 0;     // Wall-clock Unix epoch (0 if NTP not synced)
        bool    time_synced   = false; // True when system time is synced via NTP
        float   voltage_v     = 0.0f;  // Solar panel voltage (V)
        float   current_a     = 0.0f;  // Solar panel current (A)
        float   power_w       = 0.0f;  // Instantaneous electrical power P = V * I (W)
        double  energy_wh     = 0.0;   // Accumulated energy E = sum(P * dt_hours) (Wh)
        float   temperature_c = 0.0f;  // Panel surface temperature (C)
        float   light_lux     = 0.0f;  // Ambient light intensity (lux)
        bool    power_valid   = false;
        bool    temp_valid    = false;
        bool    light_valid   = false;
    };

    /**
     * @brief Lock-free shared status flags updated by tasks and shown on LCD/Serial.
     */
    struct SystemHealthStatus {
        std::atomic<bool> wifi_connected{false};
        std::atomic<bool> mqtt_connected{false};
        std::atomic<bool> sd_available{false};
        std::atomic<bool> ntp_synced{false};
    };

} // namespace Telemetry
