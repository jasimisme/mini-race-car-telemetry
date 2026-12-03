#pragma once

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

#include "drivers/bmp280_driver.h"

struct SpiSensorTaskContext {
    Bmp280Driver* bmp280           = nullptr;
    QueueHandle_t spi_sample_queue = nullptr;
};

void spiSensorTaskFunction(void* pvParameters);
