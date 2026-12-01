#include "tasks/communication_task.h"

#include <Arduino.h>

void communicationTaskFunction(void* pvParameters) {
    auto* ctx = static_cast<CommunicationTaskContext*>(pvParameters);
    if (ctx == nullptr || ctx->comm_queue == nullptr ||
        ctx->wifi_manager == nullptr || ctx->mqtt_client == nullptr) {
        Serial.println("[CommTask] Invalid context, deleting task");
        vTaskDelete(nullptr);
        return;
    }

    Telemetry::ProcessedTelemetry telemetry{};

    for (;;) {
        const bool wifi_ok = ctx->wifi_manager->loop();
        const bool mqtt_ok = ctx->mqtt_client->loop(wifi_ok);

        if (ctx->health != nullptr) {
            ctx->health->wifi_connected.store(wifi_ok);
            ctx->health->mqtt_connected.store(mqtt_ok);
        }

        if (xQueueReceive(ctx->comm_queue, &telemetry, pdMS_TO_TICKS(100)) == pdTRUE) {
            if (mqtt_ok) {
                if (!ctx->mqtt_client->publishTelemetry(telemetry)) {
                    Serial.println("[CommTask] MQTT publish failed");
                }
            }
        }
    }
}
