#include "tasks/communication_task.h"

#include <Arduino.h>

void communicationTaskFunction(void* pvParameters) {
    auto* ctx = static_cast<CommunicationTaskContext*>(pvParameters);
    if (ctx == nullptr || ctx->comm_queue == nullptr ||
        ctx->softap_manager == nullptr || ctx->udp_client == nullptr) {
        Serial.println("[CommTask] Invalid context, deleting task");
        vTaskDelete(nullptr);
        return;
    }

    Telemetry::ProcessedTelemetry telemetry{};
    Telemetry::ControlCommand     cmd{};

    for (;;) {
        const bool    ap_ok      = ctx->softap_manager->isActive();
        const uint8_t ap_clients = ctx->softap_manager->clientCount();
        const bool    udp_ok     = ctx->udp_client->isReady();

        if (ctx->health != nullptr) {
            ctx->health->ap_active.store(ap_ok);
            ctx->health->ap_clients.store(ap_clients);
            ctx->health->udp_ready.store(udp_ok);
        }

        // Poll incoming UDP control packets frequently without blocking telemetry
        while (udp_ok && ctx->udp_client->receiveCommand(cmd)) {
            if (ctx->control_queue != nullptr) {
                if (xQueueSend(ctx->control_queue, &cmd, 0) != pdTRUE) {
                    Serial.println("[CommTask] Warning: control_queue full");
                }
            }
        }

        if (xQueueReceive(ctx->comm_queue, &telemetry, pdMS_TO_TICKS(50)) == pdTRUE) {
            if (ap_ok && udp_ok && ap_clients > 0) {
                if (!ctx->udp_client->sendTelemetry(telemetry)) {
                    Serial.println("[CommTask] UDP telemetry send failed");
                }
            }
        }
    }
}
