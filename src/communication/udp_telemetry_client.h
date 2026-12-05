#pragma once

#include <IPAddress.h>
#include <WiFiUdp.h>
#include <stdint.h>

#include "common/telemetry_types.h"

/**
 * @brief Bidirectional UDP client for SoftAP telemetry broadcast (ESP32 -> Laptop)
 *        and JSON control command reception (Node-RED -> ESP32).
 */
class UdpTelemetryClient {
public:
    bool begin(const IPAddress& target_ip,
               uint16_t telemetry_port,
               uint16_t control_port);

    bool isReady() const { return ready_; }

    /**
     * @brief Serialize and send telemetry JSON packet to target_ip:telemetry_port.
     */
    bool sendTelemetry(const Telemetry::ProcessedTelemetry& telemetry);

    /**
     * @brief Poll incoming UDP packet on control_port and parse into ControlCommand.
     *        Sends a JSON ACK back to the sender/target on telemetry_port.
     * @return true if a valid ControlCommand was parsed.
     */
    bool receiveCommand(Telemetry::ControlCommand& cmd_out);

private:
    bool sendAck(const char* cmd_name, bool ok, const char* detail = nullptr);

    WiFiUDP   udp_;
    IPAddress target_ip_;
    IPAddress last_sender_ip_;
    bool      has_last_sender_ = false;
    uint16_t  telemetry_port_  = 5005;
    uint16_t  control_port_    = 5006;
    bool      ready_           = false;
};
