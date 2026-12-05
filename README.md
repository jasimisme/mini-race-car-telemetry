# Smart Solar Panel Monitoring System

Sistem pemantauan panel surya berbasis IoT menggunakan **ESP32-S3 N16R8**, FreeRTOS, MicroSD CSV logging, LCD 1602 I²C, MQTT (HiveMQ), dan Dashboard Node-RED.

## Spesifikasi Perangkat Keras

- **MCU:** ESP32-S3 N16R8 (Dual-core 240 MHz, 16 MB Flash, 8 MB OPI PSRAM, Serial via UART)
- **Tegangan & Arus:** INA219 (I²C, rentang bus `0–26 V`, shunt standar `0.1 Ω`) — terhubung langsung ke panel surya ($V_{oc} = 22.5\text{ V}$, $I_{sc} = 0.59\text{ A}$) tanpa charge controller
- **Cahaya Ambient:** BH1750 (I²C, satuan `lux`, tanpa konversi tak terkalibrasi ke $\text{W/m}^2$)
- **Suhu Permukaan Panel:** DS18B20 (1-Wire pada `GPIO 4` dengan resistor pull-up `4.7 kΩ` ke `3.3 V`)
- **Suhu Lingkungan & Tekanan Udara:** GY-BMP280 (SPI1 / `FSPI`)
- **Penyimpanan Lokal:** Modul MicroSD **HW-203** (SPI2 / `HSPI` terpisah, format CSV)
- **Layar Lokal:** LCD 1602 (16×2) dengan modul I²C PCF8574 (3 halaman bergilir: Daya, Suhu Panel & Cahaya + Status, serta Suhu Lingkungan & Tekanan)
- **Dashboard:** Node-RED Dashboard (terpisah di folder `dashboard/`, menerima data dari HiveMQ)

## Pinout GPIO (ESP32-S3 N16R8)

| Bus | Sinyal | GPIO | Perangkat Terhubung |
|---|---|---|---|
| I²C | SDA | `GPIO 8` | INA219 (`0x40`), BH1750 (`0x23`), LCD 1602 I²C (`0x27`) |
| I²C | SCL | `GPIO 9` | INA219 (`0x40`), BH1750 (`0x23`), LCD 1602 I²C (`0x27`) |
| 1-Wire | DATA | `GPIO 4` | DS18B20 (+ pull-up `4.7 kΩ` ke `3.3 V`) |
| SPI1 (`FSPI`) | SCK | `GPIO 12` | GY-BMP280 (`SCL`) |
| SPI1 (`FSPI`) | MISO | `GPIO 13` | GY-BMP280 (`SDO`) |
| SPI1 (`FSPI`) | MOSI | `GPIO 11` | GY-BMP280 (`SDA`) |
| SPI1 (`FSPI`) | CS | `GPIO 14` | GY-BMP280 (`CSB`) |
| SPI2 (`HSPI`) | SCK | `GPIO 15` | HW-203 MicroSD (`SCK`) |
| SPI2 (`HSPI`) | MOSI | `GPIO 16` | HW-203 MicroSD (`MOSI`) |
| SPI2 (`HSPI`) | MISO | `GPIO 17` | HW-203 MicroSD (`MISO`) |
| SPI2 (`HSPI`) | CS | `GPIO 10` | HW-203 MicroSD (`CS`) |

## Catatan Keselamatan Kelistrikan

1. **Jangan sambungkan panel surya langsung ke input daya ESP32-S3.** Gunakan suplai terregulasi (USB 5 V / regulator terpisah).
2. **INA219 (`0–26 V`):** Pasang pada sisi positif (*high-side*: `Panel+ → IN+ → IN- → Beban+`), dan hubungkan `Panel-` ke **Common GND** bersama `GND` ESP32-S3. `VCC` modul INA219 tetap dari **`3.3 V`** ESP32-S3.
3. **DS18B20 (1-Wire):** Pastikan memasang resistor **pull-up `4.7 kΩ`** antara pin `DATA` (`GPIO 4`) dan `3.3 V` (beberapa modul probe sudah menyertakan pull-up, namun untuk sensor bare TO-92 wajib dipasang eksternal). DS18B20 memakai protokol 1-Wire, bukan I²C.
4. **GY-BMP280 (SPI1 / `FSPI`):** Pastikan suplai modul berasal dari **`3.3 V`** ESP32-S3 (jangan 5 V jika modul tidak memiliki regulator/level-shifter). Sambungkan `SCL→GPIO 12`, `SDA→GPIO 11`, `SDO→GPIO 13`, dan `CSB→GPIO 14`.
5. **HW-203 MicroSD (SPI2 / `HSPI`):**
   - Hubungkan **`VCC` HW-203 ke `5 V`** ESP32-S3 (karena modul HW-203 memiliki regulator onboard AMS1117-3.3; jika diberi 3.3 V tegangannya bisa turun di bawah batas kerja kartu SD). Level sinyal IO modul ini tetap `3.3 V` karena buffer 74LVC125A disuplai dari output regulator 3.3 V tersebut.
   - HW-203 dipisahkan ke bus **SPI2 (`HSPI`)** (`GPIO 15/16/17/10`) karena buffer `MISO` 74LVC125A pada HW-203 mengikat pin $\overline{\text{OE}}$ langsung ke `GND`, sehingga tidak pernah men-tri-state jalur `MISO` saat `CS = HIGH`. Pemisahan bus memastikan **GY-BMP280** dan **HW-203** berjalan bersamaan tanpa konflik MISO dan tanpa modifikasi solder pada modul HW-203.
6. **LCD 1602 I²C (`5 V` vs `3.3 V`):** Jika LCD memakai `VCC 5 V`, pasang **I²C Logic Level Shifter (`3.3 V ↔ 5 V`)** antara ESP32-S3 (`GPIO 8/9`) dan backpack PCF8574 agar jalur I²C tidak tertarik ke `5 V`.

## Integrasi Dashboard Node-RED (DS18B20 & GY-BMP280)

Flow [dashboard/node-red-flow.json](dashboard/node-red-flow.json) sudah diperbarui untuk memproses payload JSON MQTT dari sensor baru:
- **DS18B20 (`temperature`):** Ditampilkan pada gauge **Panel Temp (DS18B20)** (`°C`) dan digabungkan pada grafik **Temperature History (°C)**.
- **GY-BMP280 (`ambient_temperature` & `pressure`):** Ditampilkan pada gauge **Ambient Temp (BMP280)** (`°C`), gauge **Pressure (BMP280)** (`hPa`), seri kedua pada grafik **Temperature History (°C)**, serta grafik **Barometric Pressure (hPa)**.
- **BH1750 (`light_intensity`) & INA219 (`voltage`, `current`, `power`, `energy`):** Tetap tampil pada gauge & grafik historis masing-masing.
- Lihat panduan lengkap import & konfigurasi broker di [dashboard/README.md](dashboard/README.md).

## Struktur Direktori

```text
├── include/
│   ├── common/          # Struct telemetri & BusGuard mutex RAII
│   ├── config/          # system_config.h, sensor_config.h, secrets.h.example
│   └── interfaces/      # ISensor, IStorage
├── src/
│   ├── app/             # app.cpp (inisialisasi bus, queue, & FreeRTOS tasks)
│   ├── communication/   # wifi_manager.cpp (STA + NTP), mqtt_client.cpp (TCP/TLS)
│   ├── drivers/         # ina219, bh1750, bmp280, ds18b20, lcd1602, sd_card
│   ├── services/        # power, light, temperature, environment, data_logger (CSV)
│   ├── tasks/           # i2c_sensor_task, spi_sensor_task, onewire_sensor_task, monitoring_task, storage_task, communication_task
│   └── main.cpp
├── test/                # Unit test Unity untuk service pemrosesan
├── dashboard/           # Flow Node-RED Dashboard (terpisah dari firmware)
└── platformio.ini
```

## Cara Build, Upload, & Uji

1. Salin `include/config/secrets.h.example` menjadi `include/config/secrets.h` lalu isi SSID Wi-Fi, password, host broker HiveMQ, port (`8883` TLS atau `1883` TCP), dan kredensial MQTT.
2. Build firmware:
   ```bash
   pio run
   ```
3. Upload via port **UART** & buka Serial Monitor (`115200` baud):
   ```bash
   pio run -t upload -t monitor
   ```
4. Jalankan unit test pada board ESP32-S3:
   ```bash
   pio test
   ```
5. Import `dashboard/node-red-flow.json` ke Node-RED sesuai panduan di [dashboard/README.md](dashboard/README.md).

## Checklist Pengujian Keandalan (Fase 9)

- [ ] **Sensor Fault:** Lepas salah satu sensor (INA219 / BH1750 / DS18B20 / GY-BMP280) → Serial/LCD menampilkan `ERR`, sensor lain & RTOS tetap berjalan normal, field MQTT mengirim `null` dan CSV mencatat `NaN`.
- [ ] **MicroSD Unavailable:** Cabut kartu MicroSD dari modul HW-203 saat sistem berjalan → `StorageTask` tidak crash, LCD halaman 2 menampilkan `SD:0`, dan ketika kartu dipasang ulang sistem otomatis remount dalam ~10 detik.
- [ ] **Wi-Fi / HiveMQ Dropout:** Matikan hotspot/Wi-Fi → topik LWT `solar-panel/monitoring/status` berubah ke `offline` di Node-RED, logging MicroSD tetap berjalan setiap 5 detik, dan setelah Wi-Fi aktif kembali sistem reconnect & sync NTP otomatis.
- [ ] **Diagnostik Stack & Memori:** Pantau log `[Diag]` di Serial setiap 30 detik; pastikan sisa stack minimum (`StackMin`) seluruh task tetap aman jauh di atas `0` dan `Heap` stabil.
