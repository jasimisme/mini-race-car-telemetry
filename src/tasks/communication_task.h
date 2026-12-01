#pragma once

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

#include "common/telemetry_types.h"
#include "communication/mqtt_client.h"
#include "communication/wifi_manager.h"

struct CommunicationTaskContext {
    QueueHandle_t                  comm_queue   = nullptr;
    WifiManager*                   wifi_manager = nullptr;
    MqttClient*                    mqtt_client  = nullptr;
    Telemetry::SystemHealthStatus* health       = nullptr;
};

void communicationTaskFunction(void* pvParameters);
