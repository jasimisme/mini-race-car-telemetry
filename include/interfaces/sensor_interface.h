#pragma once

/**
 * @brief Minimal interface for hardware sensor drivers.
 */
class ISensor {
public:
    virtual ~ISensor() = default;

    /**
     * @brief Initialize the sensor hardware and verify communication.
     * @return true if initialization succeeded.
     */
    virtual bool begin() = 0;

    /**
     * @brief Check whether the sensor is initialized and ready for reads.
     */
    virtual bool isReady() const = 0;

    /**
     * @brief Human-readable sensor identifier for logging and diagnostics.
     */
    virtual const char* name() const = 0;
};
