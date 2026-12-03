#include "tasks/monitoring_task.h"

#include <Arduino.h>
#include <esp_timer.h>
#include <stdio.h>
#include <time.h>

#include "config/system_config.h"

namespace {
    // Unix timestamp threshold (2023-11-14) to verify NTP wall-clock sync
    constexpr time_t   VALID_EPOCH_THRESHOLD    = 1700000000;
    constexpr uint32_t LCD_REINIT_INTERVAL_MS   = 15000;
    constexpr int64_t  MAILBOX_MAX_AGE_US       =
        3LL * static_cast<int64_t>(SystemConfig::SENSOR_SAMPLE_PERIOD_MS) * 1000LL;

    void updateLcdDisplay(Lcd1602Driver* lcd,
                          const Telemetry::ProcessedTelemetry& telemetry,
                          const Telemetry::SystemHealthStatus* health,
                          uint8_t page) {
        if (lcd == nullptr || !lcd->isReady()) {
            return;
        }

        char line0[17];
        char line1[17];

        if (page == 0) {
            if (telemetry.power_valid) {
                snprintf(line0, sizeof(line0), "V:%5.2fV I:%4.2fA",
                         telemetry.voltage_v, telemetry.current_a);
                if (telemetry.energy_wh < 10.0) {
                    snprintf(line1, sizeof(line1), "P:%4.1fW E:%4.2fWh",
                             telemetry.power_w, telemetry.energy_wh);
                } else {
                    snprintf(line1, sizeof(line1), "P:%4.1fW E:%4.1fWh",
                             telemetry.power_w, telemetry.energy_wh);
                }
            } else {
                snprintf(line0, sizeof(line0), "V: ERR   I: ERR ");
                snprintf(line1, sizeof(line1), "INA219 SENSOR?  ");
            }
        } else if (page == 1) {
            char t_str[8];
            char l_str[8];
            if (telemetry.temp_valid) {
                snprintf(t_str, sizeof(t_str), "%5.1fC", telemetry.temperature_c);
            } else {
                snprintf(t_str, sizeof(t_str), " ERR  ");
            }
            if (telemetry.light_valid) {
                snprintf(l_str, sizeof(l_str), "%5.0f", telemetry.light_lux);
            } else {
                snprintf(l_str, sizeof(l_str), " ERR ");
            }
            snprintf(line0, sizeof(line0), "T:%s L:%s", t_str, l_str);

            const bool wf = (health != nullptr) && health->wifi_connected.load();
            const bool mq = (health != nullptr) && health->mqtt_connected.load();
            const bool sd = (health != nullptr) && health->sd_available.load();
            snprintf(line1, sizeof(line1), "WF:%s MQ:%s SD:%s",
                     wf ? "1" : "0",
                     mq ? "1" : "0",
                     sd ? "1" : "0");
        } else {
            if (telemetry.ambient_valid) {
                snprintf(line0, sizeof(line0), "AmbT: %5.1f C   ", telemetry.ambient_temp_c);
            } else {
                snprintf(line0, sizeof(line0), "AmbT: ERR       ");
            }

            if (telemetry.pressure_valid) {
                snprintf(line1, sizeof(line1), "Pres: %6.1f hPa", telemetry.pressure_hpa);
            } else {
                snprintf(line1, sizeof(line1), "Pres: ERR       ");
            }
        }

        lcd->writeLines(line0, line1);
    }

    void logDiagnostics(const MonitoringTaskContext* ctx) {
        const UBaseType_t hwm_i2c = (ctx->task_handles && ctx->task_handles->i2c_sensor_task)
                                        ? uxTaskGetStackHighWaterMark(ctx->task_handles->i2c_sensor_task)
                                        : 0;
        const UBaseType_t hwm_spi = (ctx->task_handles && ctx->task_handles->spi_sensor_task)
                                        ? uxTaskGetStackHighWaterMark(ctx->task_handles->spi_sensor_task)
                                        : 0;
        const UBaseType_t hwm_1w  = (ctx->task_handles && ctx->task_handles->onewire_sensor_task)
                                        ? uxTaskGetStackHighWaterMark(ctx->task_handles->onewire_sensor_task)
                                        : 0;
        const UBaseType_t hwm_mon  = uxTaskGetStackHighWaterMark(nullptr);
        const UBaseType_t hwm_sd   = (ctx->task_handles && ctx->task_handles->storage_task)
                                         ? uxTaskGetStackHighWaterMark(ctx->task_handles->storage_task)
                                         : 0;
        const UBaseType_t hwm_comm = (ctx->task_handles && ctx->task_handles->comm_task)
                                         ? uxTaskGetStackHighWaterMark(ctx->task_handles->comm_task)
                                         : 0;

        const bool wf  = (ctx->health != nullptr) && ctx->health->wifi_connected.load();
        const bool mq  = (ctx->health != nullptr) && ctx->health->mqtt_connected.load();
        const bool sd  = (ctx->health != nullptr) && ctx->health->sd_available.load();
        const bool ntp = (ctx->health != nullptr) && ctx->health->ntp_synced.load();

        Serial.printf(
            "[Diag] Heap=%luB | StackMin(B) SI2C=%u SSPI=%u S1W=%u M=%u SD=%u C=%u | Err(P/L/T/E)=%lu/%lu/%lu/%lu | WF=%d MQ=%d SD=%d NTP=%d\n",
            static_cast<unsigned long>(ESP.getFreeHeap()),
            static_cast<unsigned int>(hwm_i2c),
            static_cast<unsigned int>(hwm_spi),
            static_cast<unsigned int>(hwm_1w),
            static_cast<unsigned int>(hwm_mon),
            static_cast<unsigned int>(hwm_sd),
            static_cast<unsigned int>(hwm_comm),
            static_cast<unsigned long>(ctx->power_service->consecutiveErrors()),
            static_cast<unsigned long>(ctx->light_service->consecutiveErrors()),
            static_cast<unsigned long>(ctx->temp_service->consecutiveErrors()),
            static_cast<unsigned long>(ctx->env_service->consecutiveErrors()),
            wf ? 1 : 0,
            mq ? 1 : 0,
            sd ? 1 : 0,
            ntp ? 1 : 0);
    }
} // namespace

void monitoringTaskFunction(void* pvParameters) {
    auto* ctx = static_cast<MonitoringTaskContext*>(pvParameters);
    if (ctx == nullptr || ctx->i2c_sample_queue == nullptr ||
        ctx->spi_sample_queue == nullptr || ctx->onewire_sample_queue == nullptr ||
        ctx->power_service == nullptr || ctx->light_service == nullptr ||
        ctx->temp_service == nullptr || ctx->env_service == nullptr) {
        Serial.println("[MonitoringTask] Invalid context, deleting task");
        vTaskDelete(nullptr);
        return;
    }

    Telemetry::I2cSensorSample     i2c_raw{};
    Telemetry::SpiSensorSample     spi_raw{};
    Telemetry::OneWireSensorSample onewire_raw{};
    uint32_t last_sd_push_ms   = 0;
    uint32_t last_comm_push_ms = 0;
    uint32_t last_lcd_flip_ms  = millis();
    uint32_t last_lcd_retry_ms = millis();
    uint32_t last_diag_ms      = millis();
    uint8_t  lcd_page          = 0;

    for (;;) {
        if (xQueueReceive(ctx->i2c_sample_queue, &i2c_raw, portMAX_DELAY) != pdTRUE) {
            continue;
        }

        const int64_t now_us = esp_timer_get_time();

        const bool has_spi = (xQueuePeek(ctx->spi_sample_queue, &spi_raw, pdMS_TO_TICKS(50)) == pdTRUE);
        const bool spi_fresh = has_spi && ((now_us - spi_raw.monotonic_us) <= MAILBOX_MAX_AGE_US);

        const bool has_1w = (xQueuePeek(ctx->onewire_sample_queue, &onewire_raw, pdMS_TO_TICKS(50)) == pdTRUE);
        const bool onewire_fresh = has_1w && ((now_us - onewire_raw.monotonic_us) <= MAILBOX_MAX_AGE_US);

        const auto pwr = ctx->power_service->update(
            i2c_raw.voltage_v, i2c_raw.current_a, i2c_raw.power_valid, i2c_raw.monotonic_us);
        const auto lgt = ctx->light_service->update(i2c_raw.light_lux, i2c_raw.light_valid);
        const auto tmp = ctx->temp_service->update(
            onewire_fresh ? onewire_raw.temperature_c : 0.0f,
            onewire_fresh && onewire_raw.temp_valid);
        const auto env = ctx->env_service->update(
            spi_fresh ? spi_raw.ambient_temp_c : 0.0f,
            spi_fresh ? spi_raw.pressure_hpa : 0.0f,
            spi_fresh && spi_raw.ambient_valid,
            spi_fresh && spi_raw.pressure_valid);

        time_t now_epoch = 0;
        time(&now_epoch);
        const bool synced = (now_epoch >= VALID_EPOCH_THRESHOLD);
        if (ctx->health != nullptr) {
            ctx->health->ntp_synced.store(synced);
        }

        Telemetry::ProcessedTelemetry processed{};
        processed.monotonic_us   = i2c_raw.monotonic_us;
        processed.epoch_sec      = synced ? now_epoch : 0;
        processed.time_synced    = synced;
        processed.voltage_v      = pwr.voltage_v;
        processed.current_a      = pwr.current_a;
        processed.power_w        = pwr.power_w;
        processed.energy_wh      = pwr.energy_wh;
        processed.power_valid    = pwr.valid;
        processed.light_lux      = lgt.light_lux;
        processed.light_valid    = lgt.valid;
        processed.temperature_c  = tmp.temperature_c;
        processed.temp_valid     = tmp.valid;
        processed.ambient_temp_c = env.ambient_temp_c;
        processed.ambient_valid  = env.ambient_valid;
        processed.pressure_hpa   = env.pressure_hpa;
        processed.pressure_valid = env.pressure_valid;

        const uint32_t now_ms = millis();

        if (ctx->storage_queue != nullptr &&
            (now_ms - last_sd_push_ms >= SystemConfig::SD_LOG_INTERVAL_MS)) {
            last_sd_push_ms = now_ms;
            if (xQueueSend(ctx->storage_queue, &processed, 0) != pdTRUE) {
                Serial.println("[MonitoringTask] Warning: storage_queue full");
            }
        }

        if (ctx->comm_queue != nullptr &&
            (now_ms - last_comm_push_ms >= SystemConfig::MQTT_PUBLISH_INTERVAL_MS)) {
            last_comm_push_ms = now_ms;
            if (xQueueSend(ctx->comm_queue, &processed, 0) != pdTRUE) {
                Serial.println("[MonitoringTask] Warning: comm_queue full");
            }
        }

        if (ctx->lcd != nullptr) {
            if (!ctx->lcd->isReady() && (now_ms - last_lcd_retry_ms >= LCD_REINIT_INTERVAL_MS)) {
                last_lcd_retry_ms = now_ms;
                ctx->lcd->begin();
            }
            if (now_ms - last_lcd_flip_ms >= SystemConfig::LCD_PAGE_INTERVAL_MS) {
                last_lcd_flip_ms = now_ms;
                lcd_page = (lcd_page + 1) % 3;
            }
            updateLcdDisplay(ctx->lcd, processed, ctx->health, lcd_page);
        }

        if (now_ms - last_diag_ms >= SystemConfig::DIAGNOSTIC_LOG_INTERVAL_MS) {
            last_diag_ms = now_ms;
            logDiagnostics(ctx);
        }
    }
}
