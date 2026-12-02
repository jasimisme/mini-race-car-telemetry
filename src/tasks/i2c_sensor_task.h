#pragma once

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

#include "drivers/bh1750_driver.h"
#include "drivers/ina219_driver.h"

struct I2cSensorTaskContext {
    Ina219Driver* ina219           = nullptr;
    Bh1750Driver* bh1750           = nullptr;
    QueueHandle_t i2c_sample_queue = nullptr;
};

void i2cSensorTaskFunction(void* pvParameters);
