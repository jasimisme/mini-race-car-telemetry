# Node-RED Dashboard Integration (SoftAP + UDP)

Komponen dashboard ini berjalan di laptop Anda dan berkomunikasi langsung secara lokal dengan **ESP32-S3 SoftAP** melalui protokol **UDP** (tanpa router Wi-Fi dan tanpa broker MQTT).

## Prasyarat

1. **Node.js & Node-RED** terpasang di laptop Anda (`npm install -g --unsafe-perm node-red`).
2. Di Node-RED **Manage Palette → Install**, pasang `node-red-dashboard`.

## Langkah Koneksi & Import

1. Sambungkan Wi-Fi laptop ke SoftAP milik ESP32-S3:
   - **SSID:** `PV-Smart-Monitor`
   - **Password:** `solar1234`
   - **IP ESP32:** `192.168.4.1` (laptop akan mendapat IP `192.168.4.2` secara otomatis)
   - *(Pastikan Windows Firewall mengizinkan Node.js / Node-RED menerima paket UDP di port `5005` pada jaringan Private/Public).*
2. Buka editor Node-RED (`http://localhost:1880`).
3. Pilih menu **Import → select a file to import**, lalu pilih `dashboard/node-red-flow.json`.
4. Klik **Deploy** (tidak perlu konfigurasi broker/TLS lagi — node `UDP Telemetry Receiver (:5005)` dan `UDP Control Sender (192.168.4.1:5006)` sudah siap pakai).
5. Buka dashboard di `http://localhost:1880/ui`.

## Daftar Elemen yang Ditampilkan

- **System Status (SoftAP UDP):** Status koneksi UDP (`ONLINE` / `OFFLINE` jika >15 detik tidak ada paket), jumlah client SoftAP, status LCD, status SD logging, interval kirim, & waktu update terakhir.
- **Remote Control (Node-RED → ESP32 UDP `:5006`):**
  - **LCD Backlight:** Switch ON/OFF lampu latar LCD 1602.
  - **MicroSD Logging:** Switch ON/OFF (pause/resume) pencatatan CSV ke kartu MicroSD HW-203.
  - **Send Interval:** Dropdown pengubah interval kirim UDP (`1s`, `2s`, `5s`, `10s`, `30s`).
  - **Reset Energy (0 Wh):** Tombol untuk mereset akumulasi energi `Wh` ke `0`.
  - **Sync Laptop Clock → ESP32:** Tombol untuk mengirim waktu jam laptop (Unix epoch) ke RTC ESP32 agar timestamp CSV di MicroSD sesuai jam lokal.
  - **ESP32 Command ACK:** Menampilkan konfirmasi balasan dari ESP32 setiap perintah dikirim.
- **Electrical Parameters (INA219):** Gauge Tegangan (`0–26 V`), Arus (`0–1 A`), Daya (`0–15 W`), dan Akumulasi Energi (`Wh`).
- **Environmental Parameters:**
  - **Panel Temp (DS18B20):** Gauge suhu permukaan panel (`°C`) dari field `temperature`.
  - **Ambient Temp (BMP280):** Gauge suhu lingkungan (`°C`) dari field `ambient_temperature`.
  - **Pressure (BMP280):** Gauge tekanan udara (`900–1100 hPa`) dari field `pressure`.
  - **Ambient Illuminance (BH1750):** Gauge intensitas cahaya (`0–65535 lux`) dari field `light_intensity`.
- **Historical Measurements:** Grafik historis V/I/W, Energi (`Wh`), perbandingan Suhu Panel vs Lingkungan (`°C`), Cahaya (`lux`), dan Tekanan Udara (`hPa`).
