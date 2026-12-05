#pragma once

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

#include "common/telemetry_types.h"
#include "communication/softap_manager.h"
#include "communication/udp_telemetry_client.h"

struct CommunicationTaskContext {
    QueueHandle_t                  comm_queue     = nullptr;
    QueueHandle_t                  control_queue  = nullptr;
    SoftApManager*                 softap_manager = nullptr;
    UdpTelemetryClient*            udp_client     = nullptr;
    Telemetry::SystemHealthStatus* health         = nullptr;
};

void communicationTaskFunction(void* pvParameters);
