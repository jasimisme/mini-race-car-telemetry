#pragma once

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>

#include "common/telemetry_types.h"
#include "drivers/lcd1602_driver.h"
#include "services/environment_monitoring_service.h"
#include "services/light_monitoring_service.h"
#include "services/power_monitoring_service.h"
#include "services/temperature_monitoring_service.h"

struct TaskHandleGroup {
    TaskHandle_t i2c_sensor_task     = nullptr;
    TaskHandle_t spi_sensor_task     = nullptr;
    TaskHandle_t onewire_sensor_task = nullptr;
    TaskHandle_t monitoring_task     = nullptr;
    TaskHandle_t storage_task        = nullptr;
    TaskHandle_t comm_task           = nullptr;
};

struct MonitoringTaskContext {
    QueueHandle_t                  i2c_sample_queue     = nullptr;
    QueueHandle_t                  spi_sample_queue     = nullptr;
    QueueHandle_t                  onewire_sample_queue = nullptr;
    QueueHandle_t                  storage_queue        = nullptr;
    QueueHandle_t                  comm_queue           = nullptr;
    QueueHandle_t                  control_queue        = nullptr;
    PowerMonitoringService*        power_service        = nullptr;
    LightMonitoringService*        light_service        = nullptr;
    TemperatureMonitoringService*  temp_service         = nullptr;
    EnvironmentMonitoringService*  env_service          = nullptr;
    Lcd1602Driver*                 lcd                  = nullptr;
    Telemetry::SystemHealthStatus* health               = nullptr;
    TaskHandleGroup*               task_handles         = nullptr;
};

void monitoringTaskFunction(void* pvParameters);
