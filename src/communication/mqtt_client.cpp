#include "communication/mqtt_client.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <math.h>
#include <string.h>
#include <time.h>

#include "config/system_config.h"

namespace {
    constexpr time_t VALID_EPOCH_THRESHOLD = 1700000000;

    double roundTo(double value, uint8_t decimals) {
        const double factor = pow(10.0, decimals);
        return round(value * factor) / factor;
    }

    bool isPlaceholderHost(const char* host) {
        if (host == nullptr || host[0] == '\0') {
            return true;
        }
        return (strncmp(host, "YOUR_CLUSTER", 12) == 0);
    }
} // namespace

MqttClient::MqttClient() : mqtt_(plain_client_) {}

void MqttClient::begin(const char* broker_host,
                       uint16_t broker_port,
                       const char* client_id,
                       const char* username,
                       const char* password,
                       bool use_tls,
                       const char* root_ca) {
    broker_host_ = broker_host;
    broker_port_ = broker_port;
    client_id_   = (client_id != nullptr && client_id[0] != '\0')
                       ? client_id
                       : "esp32s3-solar-monitor";
    username_    = username;
    password_    = password;
    use_tls_     = use_tls;
    root_ca_     = root_ca;

    configured_ = !isPlaceholderHost(broker_host_);
    if (!configured_) {
        Serial.println("[MQTT] Placeholder/empty broker host — MQTT disabled");
        return;
    }

    if (use_tls_) {
        if (root_ca_ != nullptr && root_ca_[0] != '\0') {
            secure_client_.setCACert(root_ca_);
        } else {
            secure_client_.setInsecure();
            Serial.println("[MQTT] Warning: TLS enabled without Root CA (insecure test mode)");
        }
        secure_client_.setHandshakeTimeout(5);
        mqtt_.setClient(secure_client_);
    } else {
        mqtt_.setClient(plain_client_);
    }

    mqtt_.setServer(broker_host_, broker_port_);
    mqtt_.setBufferSize(SystemConfig::MQTT_BUFFER_SIZE);
    mqtt_.setSocketTimeout(2);
}

bool MqttClient::loop(bool wifi_connected) {
    if (!configured_) {
        return false;
    }

    if (!wifi_connected) {
        if (mqtt_.connected()) {
            mqtt_.disconnect();
        }
        return false;
    }

    if (mqtt_.connected()) {
        mqtt_.loop();
        return true;
    }

    // X.509 certificate validation requires valid wall-clock time from NTP
    if (use_tls_ && root_ca_ != nullptr && root_ca_[0] != '\0') {
        time_t now_epoch = 0;
        time(&now_epoch);
        if (now_epoch < VALID_EPOCH_THRESHOLD) {
            return false;
        }
    }

    const uint32_t now_ms = millis();
    if (now_ms - last_attempt_ms_ >= SystemConfig::MQTT_RECONNECT_INTERVAL_MS) {
        last_attempt_ms_ = now_ms;
        return attemptConnect();
    }

    return false;
}

bool MqttClient::isConnected() {
    return configured_ && mqtt_.connected();
}

bool MqttClient::attemptConnect() {
    Serial.printf("[MQTT] Connecting to %s:%u (%s)...\n",
                  broker_host_,
                  broker_port_,
                  use_tls_ ? "TLS" : "TCP");

    const bool has_auth = (username_ != nullptr && username_[0] != '\0');
    bool connected = false;

    if (has_auth) {
        connected = mqtt_.connect(
            client_id_,
            username_,
            (password_ != nullptr) ? password_ : "",
            SystemConfig::MQTT_STATUS_TOPIC,
            1,
            true,
            SystemConfig::MQTT_STATUS_OFFLINE);
    } else {
        connected = mqtt_.connect(
            client_id_,
            SystemConfig::MQTT_STATUS_TOPIC,
            1,
            true,
            SystemConfig::MQTT_STATUS_OFFLINE);
    }

    if (connected) {
        Serial.println("[MQTT] Connected to broker");
        mqtt_.publish(SystemConfig::MQTT_STATUS_TOPIC,
                      SystemConfig::MQTT_STATUS_ONLINE,
                      true);
        return true;
    }

    Serial.printf("[MQTT] Connect failed, rc=%d\n", mqtt_.state());
    return false;
}

bool MqttClient::publishTelemetry(const Telemetry::ProcessedTelemetry& telemetry) {
    if (!isConnected()) {
        return false;
    }

    JsonDocument doc;

    if (telemetry.power_valid) {
        doc["voltage"] = roundTo(telemetry.voltage_v, 3);
        doc["current"] = roundTo(telemetry.current_a, 4);
        doc["power"]   = roundTo(telemetry.power_w, 3);
    } else {
        doc["voltage"] = nullptr;
        doc["current"] = nullptr;
        doc["power"]   = nullptr;
    }

    doc["energy"] = roundTo(telemetry.energy_wh, 6);

    if (telemetry.temp_valid) {
        doc["temperature"] = roundTo(telemetry.temperature_c, 2);
    } else {
        doc["temperature"] = nullptr;
    }

    if (telemetry.ambient_valid) {
        doc["ambient_temperature"] = roundTo(telemetry.ambient_temp_c, 2);
    } else {
        doc["ambient_temperature"] = nullptr;
    }

    if (telemetry.pressure_valid) {
        doc["pressure"] = roundTo(telemetry.pressure_hpa, 2);
    } else {
        doc["pressure"] = nullptr;
    }

    if (telemetry.light_valid) {
        doc["light_intensity"] = roundTo(telemetry.light_lux, 1);
    } else {
        doc["light_intensity"] = nullptr;
    }

    char payload[SystemConfig::MQTT_BUFFER_SIZE];
    const size_t len = serializeJson(doc, payload, sizeof(payload));
    if (len == 0 || len >= sizeof(payload)) {
        return false;
    }

    return mqtt_.publish(SystemConfig::MQTT_DATA_TOPIC, payload, false);
}
