#pragma once

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

#include "drivers/bh1750_driver.h"
#include "drivers/ina219_driver.h"
#include "drivers/max31856_driver.h"

struct SensorTaskContext {
    Ina219Driver*   ina219           = nullptr;
    Bh1750Driver*   bh1750           = nullptr;
    Max31856Driver* max31856         = nullptr;
    QueueHandle_t   raw_sample_queue = nullptr;
};

void sensorTaskFunction(void* pvParameters);
