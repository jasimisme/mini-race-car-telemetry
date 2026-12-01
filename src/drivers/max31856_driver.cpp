#include "drivers/max31856_driver.h"

#include <math.h>

#include "common/bus_lock.h"
#include "config/sensor_config.h"
#include "config/system_config.h"

Max31856Driver::Max31856Driver(int8_t cs_pin,
                               SPIClass& spi,
                               SemaphoreHandle_t spi_mutex)
    : cs_pin_(cs_pin),
      spi_(spi),
      spi_mutex_(spi_mutex),
      max31856_(cs_pin, &spi) {}

bool Max31856Driver::begin() {
    pinMode(cs_pin_, OUTPUT);
    digitalWrite(cs_pin_, HIGH);

    BusGuard lock(spi_mutex_, pdMS_TO_TICKS(SystemConfig::BUS_MUTEX_TIMEOUT_MS));
    if (spi_mutex_ != nullptr && !lock.isLocked()) {
        ready_ = false;
        return false;
    }

    if (!max31856_.begin()) {
        ready_ = false;
        return false;
    }

    max31856_.setThermocoupleType(MAX31856_TCTYPE_K);
    max31856_.setNoiseFilter(MAX31856_NOISE_FILTER_50HZ);
    // Continuous conversion avoids 250 ms polling delays while holding the shared SPI mutex
    max31856_.setConversionMode(MAX31856_CONTINUOUS);

    // Verify SPI communication by reading back configured thermocouple type
    if (max31856_.getThermocoupleType() != MAX31856_TCTYPE_K) {
        ready_ = false;
        return false;
    }

    ready_ = true;
    return true;
}

bool Max31856Driver::read(float& temperature_c, uint8_t& fault_out) {
    if (!ready_) {
        fault_out = 0xFF;
        return false;
    }

    BusGuard lock(spi_mutex_, pdMS_TO_TICKS(SystemConfig::BUS_MUTEX_TIMEOUT_MS));
    if (spi_mutex_ != nullptr && !lock.isLocked()) {
        fault_out = 0xFF;
        return false;
    }

    fault_out = max31856_.readFault();
    const float tc = max31856_.readThermocoupleTemperature();

    if (fault_out != 0 || !isfinite(tc)) {
        return false;
    }
    if (tc < SensorConfig::TEMP_VALID_MIN_C || tc > SensorConfig::TEMP_VALID_MAX_C) {
        return false;
    }

    temperature_c = tc;
    return true;
}

bool Max31856Driver::readColdJunction(float& cj_temp_c) {
    if (!ready_) {
        return false;
    }

    BusGuard lock(spi_mutex_, pdMS_TO_TICKS(SystemConfig::BUS_MUTEX_TIMEOUT_MS));
    if (spi_mutex_ != nullptr && !lock.isLocked()) {
        return false;
    }

    const float cj = max31856_.readCJTemperature();
    if (!isfinite(cj)) {
        return false;
    }

    cj_temp_c = cj;
    return true;
}
