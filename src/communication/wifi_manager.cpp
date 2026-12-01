#include "communication/wifi_manager.h"

#include <Arduino.h>
#include <WiFi.h>
#include <string.h>
#include <time.h>

#include "config/system_config.h"

void WifiManager::begin(const char* ssid, const char* password) {
    ssid_     = ssid;
    password_ = password;
    configured_ = !isPlaceholderCredentials();

    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(false);

    if (!configured_) {
        Serial.println("[WiFi] Placeholder/empty SSID — offline mode (create include/config/secrets.h)");
        return;
    }

    Serial.printf("[WiFi] Connecting to SSID: %s\n", ssid_);
    WiFi.begin(ssid_, password_);
    last_attempt_ms_ = millis();
}

bool WifiManager::loop() {
    if (!configured_) {
        return false;
    }

    const bool connected = (WiFi.status() == WL_CONNECTED);

    if (connected && !was_connected_) {
        was_connected_ = true;
        Serial.printf("[WiFi] Connected! IP=%s, RSSI=%d dBm\n",
                      WiFi.localIP().toString().c_str(),
                      WiFi.RSSI());
        if (!ntp_configured_) {
            configTime(SystemConfig::NTP_GMT_OFFSET_SEC,
                       SystemConfig::NTP_DAYLIGHT_OFFSET_SEC,
                       SystemConfig::NTP_SERVER_PRIMARY,
                       SystemConfig::NTP_SERVER_SECONDARY);
            ntp_configured_ = true;
            Serial.println("[WiFi] SNTP time sync requested");
        }
    } else if (!connected && was_connected_) {
        was_connected_ = false;
        Serial.println("[WiFi] Disconnected from AP");
    }

    if (!connected) {
        const uint32_t now_ms = millis();
        if (now_ms - last_attempt_ms_ >= SystemConfig::WIFI_RECONNECT_INTERVAL_MS) {
            last_attempt_ms_ = now_ms;
            Serial.println("[WiFi] Attempting reconnect...");
            WiFi.disconnect(false);
            WiFi.begin(ssid_, password_);
        }
    }

    return connected;
}

bool WifiManager::isConnected() const {
    return configured_ && (WiFi.status() == WL_CONNECTED);
}

int32_t WifiManager::rssi() const {
    return isConnected() ? WiFi.RSSI() : 0;
}

bool WifiManager::isPlaceholderCredentials() const {
    if (ssid_ == nullptr || ssid_[0] == '\0') {
        return true;
    }
    return (strcmp(ssid_, "YOUR_WIFI_SSID") == 0);
}
