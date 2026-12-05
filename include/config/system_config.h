#pragma once

#include <Arduino.h>
#include <freertos/FreeRTOS.h>

namespace SystemConfig {

    // Serial Console
    constexpr uint32_t SERIAL_BAUD_RATE = 115200;

    // -------------------------------------------------------------------------
    // Sampling, Logging & Telemetry Intervals (milliseconds)
    // -------------------------------------------------------------------------
    constexpr uint32_t SENSOR_SAMPLE_PERIOD_MS    = 1000;  // Acquire sensors every 1 s
    constexpr uint32_t SD_LOG_INTERVAL_MS         = 5000;  // Persist CSV record every 5 s
    constexpr uint32_t MQTT_PUBLISH_INTERVAL_MS   = 5000;  // Publish MQTT JSON every 5 s
    constexpr uint32_t LCD_PAGE_INTERVAL_MS       = 3000;  // Cycle 16x2 LCD pages every 3 s
    constexpr uint32_t SD_RETRY_INTERVAL_MS       = 10000; // Retry SD remount every 10 s on error
    constexpr uint32_t DIAGNOSTIC_LOG_INTERVAL_MS = 30000; // Print stack/health diagnostics every 30 s

    // -------------------------------------------------------------------------
    // FreeRTOS Task Priorities (higher number = higher priority)
    // -------------------------------------------------------------------------
    constexpr UBaseType_t I2C_SENSOR_TASK_PRIORITY     = 3;
    constexpr UBaseType_t SPI_SENSOR_TASK_PRIORITY     = 2;
    constexpr UBaseType_t ONEWIRE_SENSOR_TASK_PRIORITY = 2;
    constexpr UBaseType_t MONITORING_TASK_PRIORITY     = 2;
    constexpr UBaseType_t STORAGE_TASK_PRIORITY        = 1;
    constexpr UBaseType_t COMM_TASK_PRIORITY           = 1;

    // -------------------------------------------------------------------------
    // FreeRTOS Task Stack Sizes (in BYTES — ESP-IDF/Arduino xTaskCreate uses bytes)
    // -------------------------------------------------------------------------
    constexpr uint32_t I2C_SENSOR_TASK_STACK_BYTES     = 4096;
    constexpr uint32_t SPI_SENSOR_TASK_STACK_BYTES     = 4096;
    constexpr uint32_t ONEWIRE_SENSOR_TASK_STACK_BYTES = 4096;
    constexpr uint32_t MONITORING_TASK_STACK_BYTES     = 4096;
    constexpr uint32_t STORAGE_TASK_STACK_BYTES        = 6144;
    constexpr uint32_t COMM_TASK_STACK_BYTES           = 10240; // Extra stack for mbedTLS (MQTT over TLS)

    // Core Affinity:
    //   Core 0: Wi-Fi/MQTT communication + FSPI (GY-BMP280) + HSPI (HW-203 MicroSD)
    //   Core 1: I2C sensors (INA219, BH1750) + 1-Wire (DS18B20) + monitoring/LCD
    constexpr BaseType_t I2C_SENSOR_TASK_CORE     = 1;
    constexpr BaseType_t SPI_SENSOR_TASK_CORE     = 0;
    constexpr BaseType_t ONEWIRE_SENSOR_TASK_CORE = 1;
    constexpr BaseType_t MONITORING_TASK_CORE     = 1;
    constexpr BaseType_t STORAGE_TASK_CORE        = 0;
    constexpr BaseType_t COMM_TASK_CORE           = 0;

    // -------------------------------------------------------------------------
    // FreeRTOS Queue Depths & Synchronization Timeouts
    // -------------------------------------------------------------------------
    constexpr UBaseType_t I2C_SAMPLE_QUEUE_LENGTH     = 8;
    constexpr UBaseType_t SPI_SAMPLE_QUEUE_LENGTH     = 1; // Latest SPI sample mailbox (xQueueOverwrite)
    constexpr UBaseType_t ONEWIRE_SAMPLE_QUEUE_LENGTH = 1; // Latest 1-Wire sample mailbox (xQueueOverwrite)
    constexpr UBaseType_t STORAGE_QUEUE_LENGTH        = 16;
    constexpr UBaseType_t COMM_QUEUE_LENGTH           = 8;
    constexpr uint32_t    BUS_MUTEX_TIMEOUT_MS        = 250;

    // -------------------------------------------------------------------------
    // NTP Time Synchronization (Wi-Fi RTC)
    // -------------------------------------------------------------------------
    constexpr const char* NTP_SERVER_PRIMARY     = "pool.ntp.org";
    constexpr const char* NTP_SERVER_SECONDARY   = "time.nist.gov";
    constexpr long        NTP_GMT_OFFSET_SEC     = 7L * 3600L; // UTC+7 (WIB)
    constexpr int         NTP_DAYLIGHT_OFFSET_SEC = 0;

    // -------------------------------------------------------------------------
    // Wi-Fi & MQTT Communication Settings
    // -------------------------------------------------------------------------
    constexpr const char* MQTT_DATA_TOPIC            = "solar-panel/monitoring/data";
    constexpr const char* MQTT_STATUS_TOPIC          = "solar-panel/monitoring/status";
    constexpr const char* MQTT_STATUS_ONLINE         = "online";
    constexpr const char* MQTT_STATUS_OFFLINE        = "offline";
    constexpr uint16_t    MQTT_BUFFER_SIZE           = 512;
    constexpr uint32_t    WIFI_RECONNECT_INTERVAL_MS = 5000;
    constexpr uint32_t    MQTT_RECONNECT_INTERVAL_MS = 5000;

} // namespace SystemConfig
