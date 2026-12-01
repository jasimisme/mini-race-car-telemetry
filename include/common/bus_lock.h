#pragma once

#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

/**
 * @brief RAII guard for FreeRTOS mutexes protecting shared hardware buses (SPI / I2C).
 *
 * Ensures the mutex is always released on scope exit, preventing bus deadlocks
 * on early error returns.
 */
class BusGuard {
public:
    BusGuard(SemaphoreHandle_t mutex, TickType_t timeout_ticks)
        : mutex_(mutex), acquired_(false) {
        if (mutex_ != nullptr) {
            acquired_ = (xSemaphoreTake(mutex_, timeout_ticks) == pdTRUE);
        }
    }

    ~BusGuard() {
        if (acquired_ && mutex_ != nullptr) {
            xSemaphoreGive(mutex_);
        }
    }

    BusGuard(const BusGuard&) = delete;
    BusGuard& operator=(const BusGuard&) = delete;

    bool isLocked() const { return acquired_; }

private:
    SemaphoreHandle_t mutex_;
    bool acquired_;
};
