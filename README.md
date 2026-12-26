# 🌡️ ESP32 Smart Environment Monitor

> **Sistem Monitoring Suhu & Kelembapan Real-Time Berbasis IoT (ESP32 • DHT11 • MQTT • Node-RED)**

<p align="center">
  <img src="https://img.shields.io/badge/Hardware-ESP32%20%7C%20DHT11-blue?style=for-the-badge&logo=espressif&logoColor=white" alt="Hardware">
  <img src="https://img.shields.io/badge/Protocol-MQTT%20(HiveMQ)-orange?style=for-the-badge&logo=mqtt&logoColor=white" alt="Protocol">
  <img src="https://img.shields.io/badge/Backend-Node--RED-red?style=for-the-badge&logo=nodered&logoColor=white" alt="Backend">
  <img src="https://img.shields.io/badge/Local_Server-HTTP%20WebServer-green?style=for-the-badge" alt="Local Server">
  <img src="https://img.shields.io/badge/Data_Format-JSON-lightgrey?style=for-the-badge" alt="JSON">
</p>

---

## 📌 Tentang Proyek

**ESP32 Smart Environment Monitor** adalah alat pemantau suhu dan kelembapan udara berbasis Internet of Things (IoT). Menggunakan mikrokontroler **ESP32** dan sensor **DHT11**, alat ini membaca kondisi lingkungan setiap **2 detik** dan mengirimkannya melalui dua jalur sekaligus:

1. **MQTT Telemetry (HiveMQ Broker)** — Mengirim data JSON ke cloud broker untuk diolah dan ditampilkan pada **Dashboard Node-RED** yang modern dan interaktif.
2. **Local HTTP Web Server** — ESP32 menyediakan halaman web lokal (auto-refresh tanpa kedip) serta endpoint API `/data` yang bisa diakses langsung lewat browser di jaringan Wi-Fi yang sama.

---

## 🖼️ Tampilan Aplikasi & Alur Node-RED

### 1. Tampilan Dashboard Monitoring (Node-RED UI)

Dashboard utama menampilkan suhu udara, kelembapan (RH), indeks kenyamanan (_Terasa Seperti / Heat Index_), titik embun (_Dew Point_), jumlah paket MQTT, meteran (_gauge_), serta grafik tren real-time.

![Dashboard ESP32 Smart Environment Monitor](./Screenshot%202026-12-23%20120725.png)

### 2. Alur Sistem di Node-RED (Flow Canvas)

Alur Node-RED yang menerima data MQTT dari ESP32, melakukan kalkulasi analitik (Min/Max/Rata-rata, _Heat Index_, _Dew Point_), menyalurkan data ke dashboard, serta menyediakan generator data simulasi.

![Node-RED Flow Monitoring ESP32 DHT11](./Screenshot%202026-12-23%20120546.png)

---

## 🚀 Fitur Utama

- **Pemantauan Real-Time (Interval 2 Detik):** Membaca suhu (°C) dan kelembapan (% RH) secara terus-menerus.
- **Analitik Lingkungan Otomatis:** Menampilkan nilai Minimum, Rata-rata, Maksimum, _Heat Index_ (Terasa Seperti), dan _Dew Point_ (Titik Embun).
- **Akses Ganda (Dual Interface):** Dapat dipantau lewat **Dashboard Node-RED** maupun **Web Server Lokal ESP32**.
- **Auto-Reconnect (Non-Blocking):** Otomatis menyambung ulang jika koneksi Wi-Fi atau MQTT terputus tanpa membuat alat macet.
- **Mode Simulasi & Kontrol Dashboard:** Dilengkapi tombol **Simulasi Data**, **Reset**, dan **Fullscreen** langsung di tampilan dashboard.

---

## 🔌 Skema Rangkaian (Wiring)

### Komponen yang Dibutuhkan

- 1x **ESP32 DevKit V1**
- 1x **Sensor DHT11**
- Kabel Jumper secukupnya
- Kabel Micro-USB (untuk daya dan upload program)

### Koneksi Pin DHT11 ke ESP32

| Pin Sensor DHT11 | Pin ESP32         | Fungsi                      |
| :--------------- | :---------------- | :-------------------------- |
| **VCC (+)**      | **3V3** (atau 5V) | Sumber daya positif         |
| **GND (-)**      | **GND**           | Ground                      |
| **DATA (OUT)**   | **GPIO 4**        | Jalur data pembacaan sensor |

---

## 🛠️ Cara Instalasi (Setup Awal)

### 1. Upload Kode ke ESP32 (Arduino IDE)

1. Pastikan board **ESP32** sudah terpasang di Arduino IDE.
2. Instal library berikut melalui **Sketch > Include Library > Manage Libraries**:
   - `DHT sensor library` (by Adafruit)
   - `Adafruit Unified Sensor`
   - `PubSubClient` (by Nick O'Leary)
3. Buka file `sketch_dec16a.ino`, lalu sesuaikan Wi-Fi Anda:
   ```cpp
   const char* ssid = "Infinix HOT 60 Pro+"; // Ganti dengan nama Wi-Fi/Hotspot Anda
   const char* password = "28282828";         // Ganti dengan password Wi-Fi Anda
   ```
4. Pilih board **DOIT ESP32 DEVKIT V1** dan port COM yang sesuai, lalu klik **Upload**.

### 2. Menjalankan Node-RED

1. Buka Terminal / Command Prompt, lalu jalankan perintah:
   ```bash
   node-red
   ```
2. Buka editor Node-RED di browser: `http://localhost:1880`.
3. Pastikan node **MQTT In** berlangganan (_subscribe_) ke broker `broker.hivemq.com` (port `1883`) pada topik:
   ```text
   iot/kuliah/mrazzan/esp32/dht11
   ```
4. Klik tombol **Deploy** di pojok kanan atas.

---

## 📖 Cara Pemakaian Alat & Aplikasi

### A. Menyalakan Alat

1. Nyalakan Wi-Fi / Hotspot HP sesuai SSID dan password yang sudah diatur di kode ESP32.
2. Sambungkan kabel USB ESP32 ke laptop, charger HP, atau power bank.
3. ESP32 akan otomatis terhubung ke Wi-Fi dan MQTT Broker (`broker.hivemq.com`).
4. _(Opsional)_ Buka **Serial Monitor** di Arduino IDE (baudrate `115200`) untuk melihat alamat IP ESP32 dan log pengiriman data sensor setiap 2 detik.

### B. Memantau Melalui Dashboard Node-RED

1. Pastikan Node-RED sedang berjalan di laptop/komputer Anda.
2. Buka browser dan akses halaman dashboard:
   ```text
   http://localhost:1880/ui
   ```
3. **Membaca Informasi di Dashboard:**
   - **Header Atas:** Menampilkan status `LIVE • MQTT`, jenis sensor (`DHT11 GPIO 4`), alamat IP ESP32, waktu update terakhir, dan total paket data masuk.
   - **4 Kartu KPI:** Menampilkan suhu udara terkini, kelembapan (RH), suhu "Terasa Seperti" (_Heat Index_) beserta titik embun (_Dew Point_), dan status telemetri MQTT.
   - **Meteran & Grafik Tren:** Memantau perubahan suhu (skala 0°C–50°C) dan kelembapan (skala 0%–100% RH) secara visual dari waktu ke waktu.
4. **Menggunakan Tombol Kontrol di Pojok Kanan Atas:**
   - **⚡ Simulasi Data:** Tekan tombol ini jika ingin menguji tampilan dashboard menggunakan data acak yang realistis tanpa harus menyalakan alat ESP32.
   - **↺ Reset:** Tekan untuk mereset statistik (Min, Rata-rata, Max) dan membersihkan riwayat grafik.
   - **⛶ Fullscreen:** Tekan untuk menampilkan dashboard dalam mode layar penuh.

### C. Memantau Melalui Web Server Lokal ESP32 (Tanpa Node-RED)

1. Hubungkan HP atau laptop ke jaringan Wi-Fi/Hotspot yang sama dengan ESP32.
2. Buka browser dan ketik alamat IP ESP32 yang muncul di Serial Monitor atau Header Dashboard (contoh: `http://10.221.215.65`).
3. Halaman monitoring lokal akan terbuka dan memperbarui angka suhu & kelembapan secara otomatis setiap 2 detik.
4. Untuk melihat data mentah dalam format JSON, buka: `http://<IP_ESP32>/data`.

---

## 📊 Contoh Format Data JSON

Data yang dikirim oleh ESP32 ke MQTT dan endpoint `/data` berbentuk JSON seperti berikut:

```json
{
  "temperature": 26.1,
  "humidity": 40.0,
  "valid": true,
  "mqtt": true,
  "ip": "10.221.215.65"
}
```

---

## ⚠️ Troubleshooting (Solusi Masalah Umum)

- **Muncul "Gagal Baca DHT11":** Periksa kembali kabel pada **GPIO 4**, **3V3**, dan **GND**. Pastikan tidak ada kabel yang longgar.
- **Status MQTT Terputus:** Pastikan Wi-Fi/Hotspot memiliki akses internet aktif agar ESP32 dan Node-RED bisa terhubung ke `broker.hivemq.com`.
- **Web Server Lokal Tidak Bisa Dibuka:** Pastikan HP/laptop terhubung ke jaringan Wi-Fi yang sama persis dengan ESP32.
