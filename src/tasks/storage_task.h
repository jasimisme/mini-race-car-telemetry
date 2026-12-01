#pragma once

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

#include "common/telemetry_types.h"
#include "interfaces/storage_interface.h"

struct StorageTaskContext {
    QueueHandle_t                  storage_queue = nullptr;
    IStorage*                      storage       = nullptr;
    Telemetry::SystemHealthStatus* health        = nullptr;
};

void storageTaskFunction(void* pvParameters);
