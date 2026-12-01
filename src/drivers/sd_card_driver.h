#pragma once

#include <SD.h>
#include <SPI.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <stdint.h>

/**
 * @brief Low-level SPI MicroSD card driver with shared-SPI mutex synchronization.
 */
class SdCardDriver {
public:
    SdCardDriver(int8_t cs_pin,
                 SPIClass& spi,
                 uint32_t spi_freq_hz,
                 SemaphoreHandle_t spi_mutex = nullptr);

    /**
     * @brief Mount SD card over SPI and verify card presence.
     * @return true if card mounted successfully.
     */
    bool begin();

    /**
     * @brief Check if card is currently mounted and healthy.
     */
    bool isAvailable() const { return available_; }

    /**
     * @brief Ensure target file exists and has a header if newly created or empty.
     */
    bool ensureHeader(const char* file_path, const char* header_line);

    /**
     * @brief Append one line (newline added automatically) and flush to SD card.
     * @return true if write succeeded; marks card unavailable on I/O failure.
     */
    bool appendLine(const char* file_path, const char* line);

    /**
     * @brief Unmount SD filesystem cleanly.
     */
    void end();

    uint64_t totalBytes();
    uint64_t usedBytes();

private:
    void markUnavailableLocked();

    int8_t cs_pin_;
    SPIClass& spi_;
    uint32_t spi_freq_hz_;
    SemaphoreHandle_t spi_mutex_;
    bool available_ = false;
};
