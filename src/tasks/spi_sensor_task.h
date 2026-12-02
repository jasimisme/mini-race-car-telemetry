#pragma once

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

#include "drivers/max31856_driver.h"

struct SpiSensorTaskContext {
    Max31856Driver* max31856         = nullptr;
    QueueHandle_t   spi_sample_queue = nullptr;
};

void spiSensorTaskFunction(void* pvParameters);
