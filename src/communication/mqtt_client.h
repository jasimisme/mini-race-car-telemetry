#pragma once

#include <PubSubClient.h>
#include <WiFiClient.h>
#include <WiFiClientSecure.h>
#include <stdint.h>

#include "common/telemetry_types.h"

/**
 * @brief MQTT client wrapper supporting both plain TCP (1883) and TLS (8883, e.g. HiveMQ Cloud),
 *        with JSON serialization, automatic reconnect, and LWT online/offline status.
 */
class MqttClient {
public:
    MqttClient();

    void begin(const char* broker_host,
               uint16_t broker_port,
               const char* client_id,
               const char* username = nullptr,
               const char* password = nullptr,
               bool use_tls = false,
               const char* root_ca = nullptr);

    /**
     * @brief Service MQTT keepalives and reconnect when Wi-Fi is available.
     * @return true if MQTT client is currently connected to the broker.
     */
    bool loop(bool wifi_connected);

    bool isConnected();
    bool publishTelemetry(const Telemetry::ProcessedTelemetry& telemetry);

private:
    bool attemptConnect();

    WiFiClient       plain_client_;
    WiFiClientSecure secure_client_;
    PubSubClient     mqtt_;

    const char* broker_host_ = nullptr;
    uint16_t    broker_port_ = 1883;
    const char* client_id_   = nullptr;
    const char* username_    = nullptr;
    const char* password_    = nullptr;
    const char* root_ca_     = nullptr;
    bool        use_tls_     = false;
    bool        configured_  = false;
    uint32_t    last_attempt_ms_ = 0;
};
