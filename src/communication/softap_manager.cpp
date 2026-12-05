#include "communication/softap_manager.h"

#include <Arduino.h>
#include <WiFi.h>

bool SoftApManager::begin(const char* ssid,
                          const char* password,
                          const IPAddress& local_ip,
                          const IPAddress& subnet,
                          uint8_t channel,
                          uint8_t max_clients) {
    WiFi.mode(WIFI_AP);
    WiFi.setSleep(false);

    if (!WiFi.softAPConfig(local_ip, local_ip, subnet)) {
        Serial.println("[SoftAP] Failed to configure static AP IP");
        active_ = false;
        return false;
    }

    if (!WiFi.softAP(ssid, password, channel, 0, max_clients)) {
        Serial.println("[SoftAP] Failed to start SoftAP");
        active_ = false;
        return false;
    }

    active_ = true;
    Serial.printf("[SoftAP] Started SSID='%s' IP=%s\n",
                  ssid,
                  WiFi.softAPIP().toString().c_str());
    return true;
}

uint8_t SoftApManager::clientCount() const {
    if (!active_) {
        return 0;
    }
    return static_cast<uint8_t>(WiFi.softAPgetStationNum());
}

IPAddress SoftApManager::ipAddress() const {
    return WiFi.softAPIP();
}
