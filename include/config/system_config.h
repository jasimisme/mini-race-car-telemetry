#pragma once

#include <Arduino.h>
#include <freertos/FreeRTOS.h>

namespace SystemConfig {

    // Serial Console
    constexpr uint32_t SERIAL_BAUD_RATE = 115200;

    // -------------------------------------------------------------------------
    // Sampling, Logging & Telemetry Intervals (milliseconds)
    // -------------------------------------------------------------------------
    constexpr uint32_t SENSOR_SAMPLE_PERIOD_MS      = 1000;  // Acquire sensors every 1 s
    constexpr uint32_t SD_LOG_INTERVAL_MS           = 5000;  // Persist CSV record every 5 s
    constexpr uint32_t UDP_PUBLISH_INTERVAL_MS      = 2000;  // Default UDP telemetry interval (2 s)
    constexpr uint32_t UDP_MIN_PUBLISH_INTERVAL_MS  = 1000;  // Lower clamp for remote interval command
    constexpr uint32_t UDP_MAX_PUBLISH_INTERVAL_MS  = 60000; // Upper clamp for remote interval command
    constexpr uint32_t LCD_PAGE_INTERVAL_MS         = 3000;  // Cycle 16x2 LCD pages every 3 s
    constexpr uint32_t SD_RETRY_INTERVAL_MS         = 10000; // Retry SD remount every 10 s on error
    constexpr uint32_t DIAGNOSTIC_LOG_INTERVAL_MS   = 30000; // Print stack/health diagnostics every 30 s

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
    constexpr uint32_t COMM_TASK_STACK_BYTES           = 6144; // UDP + ArduinoJson (no TLS needed)

    // Core Affinity:
    //   Core 0: Wi-Fi SoftAP / UDP communication + FSPI (GY-BMP280) + HSPI (HW-203 MicroSD)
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
    constexpr UBaseType_t CONTROL_QUEUE_LENGTH        = 8;
    constexpr uint32_t    BUS_MUTEX_TIMEOUT_MS        = 250;

    // -------------------------------------------------------------------------
    // Wi-Fi SoftAP & Local UDP Telemetry/Control Settings
    // -------------------------------------------------------------------------
    constexpr const char* SOFTAP_SSID           = "PV-Smart-Monitor";
    constexpr const char* SOFTAP_PASSWORD       = "solar1234"; // Minimum 8 chars for WPA2-PSK
    constexpr uint8_t     SOFTAP_CHANNEL        = 1;
    constexpr uint8_t     SOFTAP_MAX_CLIENTS    = 4;
    constexpr uint8_t     SOFTAP_IP[4]          = {192, 168, 4, 1};
    constexpr uint8_t     SOFTAP_SUBNET[4]      = {255, 255, 255, 0};
    constexpr uint8_t     UDP_BROADCAST_IP[4]   = {192, 168, 4, 255};
    constexpr uint16_t    UDP_TELEMETRY_PORT    = 5005; // ESP32 -> Laptop (Node-RED udp in)
    constexpr uint16_t    UDP_CONTROL_PORT      = 5006; // Laptop (Node-RED udp out) -> ESP32
    constexpr uint16_t    UDP_JSON_BUFFER_SIZE  = 512;

} // namespace SystemConfig
