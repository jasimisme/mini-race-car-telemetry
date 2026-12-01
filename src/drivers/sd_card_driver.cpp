#include "drivers/sd_card_driver.h"

#include "common/bus_lock.h"
#include "config/system_config.h"

SdCardDriver::SdCardDriver(int8_t cs_pin,
                           SPIClass& spi,
                           uint32_t spi_freq_hz,
                           SemaphoreHandle_t spi_mutex)
    : cs_pin_(cs_pin),
      spi_(spi),
      spi_freq_hz_(spi_freq_hz),
      spi_mutex_(spi_mutex) {}

bool SdCardDriver::begin() {
    pinMode(cs_pin_, OUTPUT);
    digitalWrite(cs_pin_, HIGH);

    BusGuard lock(spi_mutex_, pdMS_TO_TICKS(SystemConfig::BUS_MUTEX_TIMEOUT_MS));
    if (spi_mutex_ != nullptr && !lock.isLocked()) {
        available_ = false;
        return false;
    }

    if (available_) {
        SD.end();
        available_ = false;
    }

    if (!SD.begin(static_cast<uint8_t>(cs_pin_), spi_, spi_freq_hz_)) {
        SD.end();
        available_ = false;
        return false;
    }

    if (SD.cardType() == CARD_NONE) {
        SD.end();
        available_ = false;
        return false;
    }

    available_ = true;
    return true;
}

bool SdCardDriver::ensureHeader(const char* file_path, const char* header_line) {
    if (!available_ || file_path == nullptr || header_line == nullptr) {
        return false;
    }

    BusGuard lock(spi_mutex_, pdMS_TO_TICKS(SystemConfig::BUS_MUTEX_TIMEOUT_MS));
    if (spi_mutex_ != nullptr && !lock.isLocked()) {
        return false;
    }

    bool needs_header = !SD.exists(file_path);
    if (!needs_header) {
        File existing = SD.open(file_path, FILE_READ);
        if (!existing) {
            markUnavailableLocked();
            return false;
        }
        needs_header = (existing.size() == 0);
        existing.close();
    }

    if (!needs_header) {
        return true;
    }

    File file = SD.open(file_path, FILE_WRITE);
    if (!file) {
        markUnavailableLocked();
        return false;
    }

    const size_t written = file.println(header_line);
    file.flush();
    file.close();

    if (written == 0) {
        markUnavailableLocked();
        return false;
    }

    return true;
}

bool SdCardDriver::appendLine(const char* file_path, const char* line) {
    if (!available_ || file_path == nullptr || line == nullptr) {
        return false;
    }

    BusGuard lock(spi_mutex_, pdMS_TO_TICKS(SystemConfig::BUS_MUTEX_TIMEOUT_MS));
    if (spi_mutex_ != nullptr && !lock.isLocked()) {
        return false;
    }

    File file = SD.open(file_path, FILE_APPEND);
    if (!file) {
        markUnavailableLocked();
        return false;
    }

    const size_t written = file.println(line);
    file.flush();
    file.close();

    if (written == 0) {
        markUnavailableLocked();
        return false;
    }

    return true;
}

void SdCardDriver::end() {
    BusGuard lock(spi_mutex_, pdMS_TO_TICKS(SystemConfig::BUS_MUTEX_TIMEOUT_MS));
    if (spi_mutex_ != nullptr && !lock.isLocked()) {
        available_ = false;
        return;
    }
    markUnavailableLocked();
}

uint64_t SdCardDriver::totalBytes() {
    if (!available_) {
        return 0;
    }
    BusGuard lock(spi_mutex_, pdMS_TO_TICKS(SystemConfig::BUS_MUTEX_TIMEOUT_MS));
    if (spi_mutex_ != nullptr && !lock.isLocked()) {
        return 0;
    }
    return SD.totalBytes();
}

uint64_t SdCardDriver::usedBytes() {
    if (!available_) {
        return 0;
    }
    BusGuard lock(spi_mutex_, pdMS_TO_TICKS(SystemConfig::BUS_MUTEX_TIMEOUT_MS));
    if (spi_mutex_ != nullptr && !lock.isLocked()) {
        return 0;
    }
    return SD.usedBytes();
}

void SdCardDriver::markUnavailableLocked() {
    SD.end();
    available_ = false;
}
