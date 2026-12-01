#include "drivers/bh1750_driver.h"

#include <math.h>

#include "common/bus_lock.h"
#include "config/sensor_config.h"
#include "config/system_config.h"

Bh1750Driver::Bh1750Driver(TwoWire& wire,
                           uint8_t address,
                           SemaphoreHandle_t i2c_mutex)
    : wire_(wire),
      address_(address),
      i2c_mutex_(i2c_mutex),
      bh1750_(address) {}

bool Bh1750Driver::begin() {
    BusGuard lock(i2c_mutex_, pdMS_TO_TICKS(SystemConfig::BUS_MUTEX_TIMEOUT_MS));
    if (i2c_mutex_ != nullptr && !lock.isLocked()) {
        ready_ = false;
        return false;
    }

    ready_ = bh1750_.begin(BH1750::CONTINUOUS_HIGH_RES_MODE, address_, &wire_);
    return ready_;
}

bool Bh1750Driver::read(float& light_lux) {
    if (!ready_) {
        return false;
    }

    BusGuard lock(i2c_mutex_, pdMS_TO_TICKS(SystemConfig::BUS_MUTEX_TIMEOUT_MS));
    if (i2c_mutex_ != nullptr && !lock.isLocked()) {
        return false;
    }

    const float lux = bh1750_.readLightLevel();
    // BH1750 library returns -1 (not configured) or -2 (I2C read failure) on error
    if (!isfinite(lux) || lux < SensorConfig::LIGHT_VALID_MIN_LUX ||
        lux > SensorConfig::LIGHT_VALID_MAX_LUX) {
        return false;
    }

    light_lux = lux;
    return true;
}
