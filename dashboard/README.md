# Node-RED Dashboard Integration

Komponen dashboard ini berjalan terpisah dari firmware ESP32-S3 dan menerima data real-time melalui broker MQTT (HiveMQ).

## Prasyarat

1. **Node.js & Node-RED** terpasang di PC/server Anda (`npm install -g --unsafe-perm node-red`).
2. Di Node-RED **Manage Palette → Install**, pasang `node-red-dashboard`.

## Langkah Import & Konfigurasi

1. Buka editor Node-RED (`http://localhost:1880`).
2. Pilih menu **Import → select a file to import**, lalu pilih `dashboard/node-red-flow.json`.
3. Buka salah satu node MQTT (`Telemetry Data`), lalu klik ikon pensil pada **Server (`HiveMQ Cloud Broker`)**:
   - **Jika memakai HiveMQ Cloud:**
     - Server: `<cluster-id>.s1.eu.hivemq.cloud`
     - Port: `8883`
     - Centang **Enable secure (SSL/TLS) connection**
     - Tab **Security**: masukkan **Username** dan **Password** cluster HiveMQ Cloud Anda.
   - **Jika memakai HiveMQ Public (`broker.hivemq.com`):**
     - Server: `broker.hivemq.com`, Port: `1883`, matikan TLS, kosongkan username/password.
4. Klik **Deploy**.
5. Buka dashboard di `http://localhost:1880/ui`.

## Daftar Elemen yang Ditampilkan

- **System Status:** Status konektivitas ESP32 (`ONLINE` / `OFFLINE` dari topik LWT `solar-panel/monitoring/status`) & waktu update terakhir.
- **Electrical Parameters (INA219):** Gauge Tegangan (`0–26 V`), Arus (`0–1 A`), Daya (`0–15 W`), dan Akumulasi Energi (`Wh`).
- **Environmental Parameters:**
  - **Panel Temp (DS18B20):** Gauge suhu permukaan panel (`°C`) dari field MQTT `temperature`.
  - **Ambient Temp (BMP280):** Gauge suhu lingkungan (`°C`) dari field MQTT `ambient_temperature`.
  - **Pressure (BMP280):** Gauge tekanan udara (`900–1100 hPa`) dari field MQTT `pressure`.
  - **Ambient Illuminance (BH1750):** Gauge intensitas cahaya (`0–65535 lux`) dari field MQTT `light_intensity`.
- **Historical Measurements:** Grafik historis V/I/W, Energi (`Wh`), perbandingan Suhu Panel vs Lingkungan (`°C`), Cahaya (`lux`), dan Tekanan Udara (`hPa`).
