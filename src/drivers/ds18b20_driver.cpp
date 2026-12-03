#include "drivers/ds18b20_driver.h"

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <math.h>

#include "config/sensor_config.h"

Ds18b20Driver::Ds18b20Driver(int8_t data_pin, uint8_t resolution_bits)
    : data_pin_(data_pin),
      resolution_bits_(resolution_bits),
      one_wire_(data_pin),
      sensors_(&one_wire_) {}

uint32_t Ds18b20Driver::conversionDelayMs() const {
    switch (resolution_bits_) {
        case 9:
            return 95;
        case 10:
            return 190;
        case 11:
            return 375;
        case 12:
        default:
            return 750;
    }
}

bool Ds18b20Driver::begin() {
    pinMode(data_pin_, INPUT_PULLUP);
    sensors_.begin();

    if (sensors_.getDeviceCount() == 0 || !sensors_.getAddress(device_addr_, 0)) {
        ready_              = false;
        conversion_pending_ = false;
        return false;
    }

    sensors_.setResolution(device_addr_, resolution_bits_);
    sensors_.setWaitForConversion(false);

    sensors_.requestTemperaturesByAddress(device_addr_);
    last_request_ms_    = millis();
    conversion_pending_ = true;
    ready_              = true;
    return true;
}

bool Ds18b20Driver::read(float& temperature_c) {
    if (!ready_) {
        return false;
    }

    if (!conversion_pending_) {
        sensors_.requestTemperaturesByAddress(device_addr_);
        last_request_ms_    = millis();
        conversion_pending_ = true;
    }

    const uint32_t required_ms = conversionDelayMs();
    const uint32_t elapsed_ms  = millis() - last_request_ms_;
    if (elapsed_ms < required_ms) {
        vTaskDelay(pdMS_TO_TICKS(required_ms - elapsed_ms));
    }

    const float temp_c = sensors_.getTempC(device_addr_);

    // Start next conversion immediately so it completes during the 1 s sampling sleep
    sensors_.requestTemperaturesByAddress(device_addr_);
    last_request_ms_    = millis();
    conversion_pending_ = true;

    if (temp_c <= DEVICE_DISCONNECTED_C || !isfinite(temp_c)) {
        ready_              = false;
        conversion_pending_ = false;
        return false;
    }

    if (temp_c < SensorConfig::TEMP_VALID_MIN_C ||
        temp_c > SensorConfig::TEMP_VALID_MAX_C) {
        return false;
    }

    temperature_c = temp_c;
    return true;
}
