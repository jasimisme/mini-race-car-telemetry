#include "tasks/spi_sensor_task.h"

#include <Arduino.h>
#include <esp_timer.h>

#include "common/telemetry_types.h"
#include "config/system_config.h"

namespace {
    constexpr uint32_t SPI_SENSOR_REINIT_INTERVAL_MS = 15000;
} // namespace

void spiSensorTaskFunction(void* pvParameters) {
    auto* ctx = static_cast<SpiSensorTaskContext*>(pvParameters);
    if (ctx == nullptr || ctx->spi_sample_queue == nullptr) {
        Serial.println("[SpiSensorTask] Invalid context, deleting task");
        vTaskDelete(nullptr);
        return;
    }

    TickType_t last_wake_tick = xTaskGetTickCount();
    const TickType_t period_ticks = pdMS_TO_TICKS(SystemConfig::SENSOR_SAMPLE_PERIOD_MS);
    uint32_t last_reinit_ms = millis();

    for (;;) {
        const uint32_t now_ms = millis();
        if (now_ms - last_reinit_ms >= SPI_SENSOR_REINIT_INTERVAL_MS) {
            last_reinit_ms = now_ms;
            if (ctx->bmp280 != nullptr && !ctx->bmp280->isReady()) {
                ctx->bmp280->begin();
            }
        }

        Telemetry::SpiSensorSample sample{};
        sample.monotonic_us = esp_timer_get_time();

        if (ctx->bmp280 != nullptr) {
            ctx->bmp280->read(sample.ambient_temp_c,
                              sample.pressure_hpa,
                              sample.ambient_valid,
                              sample.pressure_valid);
        }

        // Mailbox queue (length 1): always keep the latest SPI sensor reading
        xQueueOverwrite(ctx->spi_sample_queue, &sample);

        vTaskDelayUntil(&last_wake_tick, period_ticks);
    }
}
