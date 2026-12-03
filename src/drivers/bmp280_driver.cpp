#include "drivers/bmp280_driver.h"

#include <math.h>

#include "common/bus_lock.h"
#include "config/sensor_config.h"
#include "config/system_config.h"

Bmp280Driver::Bmp280Driver(int8_t cs_pin,
                           SPIClass& spi,
                           SemaphoreHandle_t spi_mutex)
    : cs_pin_(cs_pin),
      spi_(spi),
      spi_mutex_(spi_mutex),
      bmp280_(cs_pin, &spi) {}

bool Bmp280Driver::begin() {
    pinMode(cs_pin_, OUTPUT);
    digitalWrite(cs_pin_, HIGH);

    BusGuard lock(spi_mutex_, pdMS_TO_TICKS(SystemConfig::BUS_MUTEX_TIMEOUT_MS));
    if (spi_mutex_ != nullptr && !lock.isLocked()) {
        ready_ = false;
        return false;
    }

    if (!bmp280_.begin()) {
        ready_ = false;
        return false;
    }

    // Normal mode with oversampling + IIR filter keeps readings smooth without blocking SPI
    bmp280_.setSampling(Adafruit_BMP280::MODE_NORMAL,
                        Adafruit_BMP280::SAMPLING_X2,
                        Adafruit_BMP280::SAMPLING_X16,
                        Adafruit_BMP280::FILTER_X16,
                        Adafruit_BMP280::STANDBY_MS_500);

    ready_ = true;
    return true;
}

bool Bmp280Driver::read(float& ambient_temp_c,
                        float& pressure_hpa,
                        bool& temp_valid,
                        bool& pressure_valid) {
    temp_valid     = false;
    pressure_valid = false;

    if (!ready_) {
        return false;
    }

    BusGuard lock(spi_mutex_, pdMS_TO_TICKS(SystemConfig::BUS_MUTEX_TIMEOUT_MS));
    if (spi_mutex_ != nullptr && !lock.isLocked()) {
        return false;
    }

    // Status register only uses bits 3 (measuring) and 0 (im_update);
    // 0xFF indicates a disconnected/floating SPI MISO line.
    const uint8_t status = bmp280_.getStatus();
    if ((status & 0xF6) != 0) {
        ready_ = false;
        return false;
    }

    const float temp_c     = bmp280_.readTemperature();
    const float press_pa   = bmp280_.readPressure();
    const float press_hpa  = press_pa / 100.0f;

    if (isfinite(temp_c) &&
        temp_c >= SensorConfig::AMBIENT_TEMP_VALID_MIN_C &&
        temp_c <= SensorConfig::AMBIENT_TEMP_VALID_MAX_C) {
        ambient_temp_c = temp_c;
        temp_valid     = true;
    }

    if (isfinite(press_hpa) &&
        press_hpa >= SensorConfig::PRESSURE_VALID_MIN_HPA &&
        press_hpa <= SensorConfig::PRESSURE_VALID_MAX_HPA) {
        pressure_hpa   = press_hpa;
        pressure_valid = true;
    }

    if (!temp_valid && !pressure_valid) {
        ready_ = false;
        return false;
    }

    return true;
}
