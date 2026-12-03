#pragma once

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

#include "drivers/ds18b20_driver.h"

struct OneWireSensorTaskContext {
    Ds18b20Driver* ds18b20              = nullptr;
    QueueHandle_t  onewire_sample_queue = nullptr;
};

void oneWireSensorTaskFunction(void* pvParameters);
