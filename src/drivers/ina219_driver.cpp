#include "drivers/ina219_driver.h"

#include <math.h>

#include "common/bus_lock.h"
#include "config/sensor_config.h"
#include "config/system_config.h"

Ina219Driver::Ina219Driver(TwoWire& wire,
                           uint8_t address,
                           SemaphoreHandle_t i2c_mutex)
    : wire_(wire),
      address_(address),
      i2c_mutex_(i2c_mutex),
      ina219_(address) {}

bool Ina219Driver::begin() {
    BusGuard lock(i2c_mutex_, pdMS_TO_TICKS(SystemConfig::BUS_MUTEX_TIMEOUT_MS));
    if (i2c_mutex_ != nullptr && !lock.isLocked()) {
        ready_ = false;
        return false;
    }

    if (!ina219_.begin(&wire_)) {
        ready_ = false;
        return false;
    }

    // 32 V / 1 A calibration provides 40 uA LSB resolution (fits Voc=22.5V, Isc=0.59A)
    ina219_.setCalibration_32V_1A();
    ready_ = ina219_.success();
    return ready_;
}

bool Ina219Driver::read(float& voltage_v, float& current_a) {
    if (!ready_) {
        return false;
    }

    BusGuard lock(i2c_mutex_, pdMS_TO_TICKS(SystemConfig::BUS_MUTEX_TIMEOUT_MS));
    if (i2c_mutex_ != nullptr && !lock.isLocked()) {
        return false;
    }

    const float v = ina219_.getBusVoltage_V();
    if (!ina219_.success() || !isfinite(v)) {
        return false;
    }

    const float current_ma = ina219_.getCurrent_mA();
    if (!ina219_.success() || !isfinite(current_ma)) {
        return false;
    }

    float i = current_ma / 1000.0f;

    if (v < SensorConfig::VOLTAGE_VALID_MIN_V || v > SensorConfig::VOLTAGE_VALID_MAX_V) {
        return false;
    }
    if (i < SensorConfig::CURRENT_VALID_MIN_A || i > SensorConfig::CURRENT_VALID_MAX_A) {
        return false;
    }

    // Clamp negligible negative ADC zero-offset when no current flows
    if (i < 0.0f && i > -0.005f) {
        i = 0.0f;
    }

    voltage_v = v;
    current_a = i;
    return true;
}
