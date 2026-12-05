#pragma once

#include <IPAddress.h>
#include <stdint.h>

/**
 * @brief Manages ESP32 Wi-Fi in SoftAP mode (local access point for laptop/Node-RED).
 */
class SoftApManager {
public:
    bool begin(const char* ssid,
               const char* password,
               const IPAddress& local_ip,
               const IPAddress& subnet,
               uint8_t channel = 1,
               uint8_t max_clients = 4);

    bool isActive() const { return active_; }
    uint8_t clientCount() const;
    IPAddress ipAddress() const;

private:
    bool active_ = false;
};
