#include "tasks/onewire_sensor_task.h"

#include <Arduino.h>
#include <esp_timer.h>

#include "common/telemetry_types.h"
#include "config/system_config.h"

namespace {
    constexpr uint32_t ONEWIRE_REINIT_INTERVAL_MS = 15000;
} // namespace

void oneWireSensorTaskFunction(void* pvParameters) {
    auto* ctx = static_cast<OneWireSensorTaskContext*>(pvParameters);
    if (ctx == nullptr || ctx->onewire_sample_queue == nullptr) {
        Serial.println("[OneWireTask] Invalid context, deleting task");
        vTaskDelete(nullptr);
        return;
    }

    TickType_t last_wake_tick = xTaskGetTickCount();
    const TickType_t period_ticks = pdMS_TO_TICKS(SystemConfig::SENSOR_SAMPLE_PERIOD_MS);
    uint32_t last_reinit_ms = millis();

    for (;;) {
        const uint32_t now_ms = millis();
        if (now_ms - last_reinit_ms >= ONEWIRE_REINIT_INTERVAL_MS) {
            last_reinit_ms = now_ms;
            if (ctx->ds18b20 != nullptr && !ctx->ds18b20->isReady()) {
                ctx->ds18b20->begin();
            }
        }

        Telemetry::OneWireSensorSample sample{};
        sample.monotonic_us = esp_timer_get_time();

        if (ctx->ds18b20 != nullptr) {
            sample.temp_valid = ctx->ds18b20->read(sample.temperature_c);
        }

        // Mailbox queue (length 1): always keep the latest 1-Wire sensor reading
        xQueueOverwrite(ctx->onewire_sample_queue, &sample);

        vTaskDelayUntil(&last_wake_tick, period_ticks);
    }
}
