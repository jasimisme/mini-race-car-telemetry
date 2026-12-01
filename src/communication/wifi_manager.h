#pragma once

#include <stdint.h>

/**
 * @brief Non-blocking Wi-Fi Station manager with automatic reconnect and NTP sync.
 */
class WifiManager {
public:
    void begin(const char* ssid, const char* password);

    /**
     * @brief Service Wi-Fi state machine and trigger NTP once connected.
     * @return true when Wi-Fi is connected (WL_CONNECTED).
     */
    bool loop();

    bool isConfigured() const { return configured_; }
    bool isConnected() const;
    int32_t rssi() const;

private:
    bool isPlaceholderCredentials() const;

    const char* ssid_     = nullptr;
    const char* password_ = nullptr;
    bool        configured_      = false;
    bool        was_connected_   = false;
    bool        ntp_configured_  = false;
    uint32_t    last_attempt_ms_ = 0;
};
