#include "tasks/sensor_task.h"

#include <Arduino.h>
#include <esp_timer.h>

#include "common/telemetry_types.h"
#include "config/system_config.h"

namespace {
    constexpr uint32_t SENSOR_REINIT_INTERVAL_MS = 15000;
} // namespace

void sensorTaskFunction(void* pvParameters) {
    auto* ctx = static_cast<SensorTaskContext*>(pvParameters);
    if (ctx == nullptr || ctx->raw_sample_queue == nullptr) {
        Serial.println("[SensorTask] Invalid context, deleting task");
        vTaskDelete(nullptr);
        return;
    }

    TickType_t last_wake_tick = xTaskGetTickCount();
    const TickType_t period_ticks = pdMS_TO_TICKS(SystemConfig::SENSOR_SAMPLE_PERIOD_MS);
    uint32_t last_reinit_ms = millis();

    for (;;) {
        const uint32_t now_ms = millis();
        if (now_ms - last_reinit_ms >= SENSOR_REINIT_INTERVAL_MS) {
            last_reinit_ms = now_ms;
            if (ctx->ina219 != nullptr && !ctx->ina219->isReady()) {
                ctx->ina219->begin();
            }
            if (ctx->bh1750 != nullptr && !ctx->bh1750->isReady()) {
                ctx->bh1750->begin();
            }
            if (ctx->max31856 != nullptr && !ctx->max31856->isReady()) {
                ctx->max31856->begin();
            }
        }

        Telemetry::RawSensorSample sample{};
        sample.monotonic_us = esp_timer_get_time();

        if (ctx->ina219 != nullptr) {
            sample.power_valid = ctx->ina219->read(sample.voltage_v, sample.current_a);
        }
        if (ctx->bh1750 != nullptr) {
            sample.light_valid = ctx->bh1750->read(sample.light_lux);
        }
        if (ctx->max31856 != nullptr) {
            sample.temp_valid = ctx->max31856->read(sample.temperature_c, sample.max31856_fault);
        }

        if (xQueueSend(ctx->raw_sample_queue, &sample, pdMS_TO_TICKS(50)) != pdTRUE) {
            Serial.println("[SensorTask] Warning: raw_sample_queue full, dropping sample");
        }

        vTaskDelayUntil(&last_wake_tick, period_ticks);
    }
}
