
import json
import math
import os
import time

import paho.mqtt.client as mqtt


# =====================================================
# MQTT CONFIGURATION (EMQX CLOUD SERVERLESS)
# =====================================================

MQTT_BROKER_HOST = "q6228290.ala.us-east-1.emqxsl.com"
MQTT_BROKER_PORT = 8883
MQTT_USE_TLS = True

MQTT_USERNAME = "esp32-solarpanel"
MQTT_PASSWORD = os.getenv("EMQX_PASSWORD")

# Unique Client ID for Python simulator
MQTT_CLIENT_ID = "python-solar-simulator"

MQTT_DATA_TOPIC = "solar-panel/monitoring/data"
MQTT_STATUS_TOPIC = "solar-panel/monitoring/status"

MQTT_KEEPALIVE = 60


# =====================================================
# SIMULATION CONFIGURATION
# =====================================================

PUBLISH_INTERVAL = 2.0

energy_wh = 0.0
start_time = time.monotonic()
last_energy_update = start_time


# =====================================================
# MQTT CALLBACKS
# =====================================================

def on_connect(client, userdata, flags, reason_code, properties):

    if reason_code.is_failure:
        print(f"[MQTT] Connection failed: {reason_code}")
        return

    print("[MQTT] Connected to EMQX Cloud")

    client.publish(
        MQTT_STATUS_TOPIC,
        payload="online",
        qos=1,
        retain=True
    )


def on_disconnect(client, userdata, disconnect_flags, reason_code, properties):
    print(f"[MQTT] Disconnected: {reason_code}")


# =====================================================
# GENERATE SIMULATED TELEMETRY
# =====================================================

def generate_telemetry():

    global energy_wh
    global last_energy_update

    elapsed = time.monotonic() - start_time

    # Simulate sensor measurements
    voltage = 18.0 + 1.5 * math.sin(elapsed / 10.0)
    current = 0.4 + 0.2 * math.sin(elapsed / 8.0)

    temperature = 32.0 + 5.0 * math.sin(elapsed / 20.0)
    ambient_temperature = 29.0 + 2.5 * math.sin(elapsed / 25.0)
    pressure = 1011.0 + 1.5 * math.sin(elapsed / 30.0)
    light = 10000.0 + 4000.0 * math.sin(elapsed / 12.0)

    # Calculate electrical power
    power = voltage * current

    # Calculate accumulated energy using actual elapsed time
    current_time = time.monotonic()
    delta_time = current_time - last_energy_update

    energy_wh += power * delta_time / 3600.0
    last_energy_update = current_time

    # Generate timestamps
    monotonic_us = time.monotonic_ns() // 1000
    epoch_sec = int(time.time())

    telemetry = {
        "monotonic_us": monotonic_us,
        "epoch_sec": epoch_sec,
        "time_synced": True,

        "voltage": round(voltage, 3),
        "current": round(current, 3),
        "power": round(power, 3),
        "energy": round(energy_wh, 6),

        "temperature": round(temperature, 2),
        "ambient_temperature": round(ambient_temperature, 2),
        "pressure": round(pressure, 2),
        "light_intensity": round(light, 2),

        "power_valid": True,
        "temp_valid": True,
        "ambient_valid": True,
        "pressure_valid": True,
        "light_valid": True
    }

    return telemetry


# =====================================================
# MAIN PROGRAM
# =====================================================

def main():

    if not MQTT_PASSWORD:
        raise ValueError(
            "EMQX_PASSWORD is not configured in PowerShell."
        )

    client = mqtt.Client(
        callback_api_version=mqtt.CallbackAPIVersion.VERSION2,
        client_id=MQTT_CLIENT_ID,
        protocol=mqtt.MQTTv311
    )

    # MQTT authentication
    client.username_pw_set(
        MQTT_USERNAME,
        MQTT_PASSWORD
    )

    # Enable TLS certificate verification
    if MQTT_USE_TLS:
        client.tls_set()

    # Last Will Testament
    client.will_set(
        MQTT_STATUS_TOPIC,
        payload="offline",
        qos=1,
        retain=True
    )

    client.on_connect = on_connect
    client.on_disconnect = on_disconnect

    print("[MQTT] Connecting to EMQX Cloud...")

    client.connect(
        MQTT_BROKER_HOST,
        MQTT_BROKER_PORT,
        keepalive=MQTT_KEEPALIVE
    )

    client.loop_start()

    try:

        while not client.is_connected():
            time.sleep(0.1)

        print("[SIMULATOR] Started")
        print(f"[MQTT] Data topic: {MQTT_DATA_TOPIC}")
        print(f"[MQTT] Status topic: {MQTT_STATUS_TOPIC}")

        while True:

            telemetry = generate_telemetry()
            payload = json.dumps(telemetry)

            result = client.publish(
                MQTT_DATA_TOPIC,
                payload=payload,
                qos=1
            )

            result.wait_for_publish()

            print("\n[TELEMETRY SENT]")
            print(json.dumps(telemetry, indent=4))

            time.sleep(PUBLISH_INTERVAL)

    except KeyboardInterrupt:
        print("\n[SIMULATOR] Stopping...")

    finally:

        if client.is_connected():

            client.publish(
                MQTT_STATUS_TOPIC,
                payload="offline",
                qos=1,
                retain=True
            ).wait_for_publish()

        client.disconnect()
        client.loop_stop()

        print("[SIMULATOR] Stopped")


if __name__ == "__main__":
    main()
