# 🔥 Smart IoT Pemantauan Dapur Rumah

> Sistem keamanan dapur berbasis **Wemos ESP8266** dengan integrasi **DeepSeek AI** dan notifikasi **Telegram Bot** — pantau kompor Anda dari mana saja, kapan saja!

[![Platform](https://img.shields.io/badge/platform-ESP8266-blue.svg)](https://www.espressif.com/)
[![License](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)
[![AI](https://img.shields.io/badge/AI-DeepSeek-purple.svg)](https://deepseek.com/)
[![Telegram](https://img.shields.io/badge/notif-Telegram-2CA5E0.svg)](https://telegram.org/)

---

## 📋 Fitur

| Fitur | Deskripsi |
|---|---|
| 🔥 **Deteksi Api Real-Time** | Sensor Flame KY-026 mendeteksi nyala/padam kompor |
| 👤 **Deteksi Kehadiran** | Sensor HC-SR04 ultrasonik mendeteksi orang di dekat kompor |
| ⏱️ **Timer Pengawasan** | Peringatan bertahap: waspada (0-10 menit) → bahaya (>10 menit) |
| 📢 **Notifikasi Telegram** | Alert otomatis saat kompor ditinggal tanpa pengawasan |
| 🤖 **AI DeepSeek** | Tanya-jawab bahasa alami via Telegram Chat |
| 🧠 **Memori Percakapan** | Ring buffer 5 entry untuk konteks percakapan AI |

---

## 🏗️ Arsitektur Sistem

```
┌──────────────────────────────────────────────┐
│                 Telegram App                  │
│                 (Smartphone)                  │
└──────────────────┬───────────────────────────┘
                   │ Internet
┌──────────────────┴───────────────────────────┐
│            Wemos ESP8266                      │
│  ┌──────────────────────────────────────┐    │
│  │  Logika Monitoring (FSM 4-State)    │    │
│  │  • IDLE                              │    │
│  │  • MENYALA_NORMAL                    │    │
│  │  • MENYALA_WASPADA                   │    │
│  │  • MENYALA_BAHAYA → ALERT!          │    │
│  ├──────────────────────────────────────┤    │
│  │  Telegram Handler │ DeepSeek AI     │    │
│  ├──────────────────────────────────────┤    │
│  │  Memori Ring Buffer                 │    │
│  └──────────────────────────────────────┘    │
├──────────────────────────────────────────────┤
│  🔥 Sensor Flame KY-026                      │
│  📏 HC-SR04 Ultrasonik                       │
└──────────────────────────────────────────────┘
```

---

## 🔌 Wiring Diagram

| Wemos ESP8266 | Flame Sensor KY-026 | HC-SR04 |
|---|---|---|
| 3.3V | VCC | — |
| VU (5V) | — | VCC |
| GND | GND | GND |
| D1 (GPIO5) | DO | — |
| A0 | AO (opsional) | — |
| D2 (GPIO4) | — | Trig |
| D3 (GPIO0) | — | Echo ⚠️ |

> ⚠️ **PENTING:** HC-SR04 bekerja pada 5V, sedangkan ESP8266 pada 3.3V. Gunakan **voltage divider** (2 resistor) pada pin Echo untuk menurunkan tegangan dari 5V ke 3.3V agar tidak merusak ESP8266.

---

## 📦 Library yang Dibutuhkan

| Library | Versi | Kegunaan |
|---|---|---|
| `ESP8266WiFi` | built-in | Koneksi WiFi |
| `WiFiClientSecure` | built-in | HTTPS client |
| `ArduinoJson` | **v6.x** (⚠️ bukan v7) | Parsing JSON |

Install melalui Arduino Library Manager:
1. Buka **Sketch → Include Library → Manage Libraries**
2. Cari dan install **ArduinoJson** by Benoit Blanchon (**v6.x**)

---

## ⚙️ Konfigurasi

Edit file `main/setting.h`:

```cpp
// WiFi
#define WIFI_SSID           "nama_wifi_anda"
#define WIFI_PASSWORD       "password_wifi_anda"

// Telegram Bot
#define TELEGRAM_BOT_TOKEN  "123456789:ABCdefGHIjklMNOpqrsTUVwxyz"
#define TELEGRAM_CHAT_ID    "1234567890"

// DeepSeek AI
#define DEEPSEEK_API_KEY    "sk-xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"
```

### Cara Mendapatkan API Keys:

1. **Telegram Bot Token:** Chat [@BotFather](https://t.me/botfather) di Telegram, buat bot baru dengan perintah `/newbot`
2. **Telegram Chat ID:** Chat [@userinfobot](https://t.me/userinfobot) untuk mendapatkan Chat ID Anda
3. **DeepSeek API Key:** Daftar di [platform.deepseek.com](https://platform.deepseek.com/) → API Keys

---

## 🚀 Cara Upload

1. Clone repository ini
2. Buka folder `main/` di Arduino IDE
3. Pilih board: **Tools → Board → LOLIN(WEMOS) D1 R2 & mini**
4. Edit `setting.h` dengan kredensial Anda
5. Upload ke Wemos ESP8266
6. Buka Serial Monitor (115200 baud) untuk debug
7. Kirim `/start` ke bot Telegram Anda!

---

## 💬 Perintah Telegram

| Perintah | Fungsi |
|---|---|
| `/start` atau `/info` | Info sistem & versi |
| `/status` | Cek status kompor & sensor terkini |
| `/bantuan` | Daftar perintah |
| `/reset` | Reset memori percakapan AI |
| `/debug` | Info debug (heap, RSSI, state) |
| Pesan bebas | Tanya ke AI DeepSeek |

### Contoh Tanya AI:
- *"Apakah kompor saya aman?"*
- *"Berapa lama kompor menyala tanpa pengawasan?"*
- *"Apa yang harus saya lakukan kalau lupa matikan kompor?"*

---

## 📁 Struktur Proyek

```
SmartIoT-Dapur/
├── README.md                      # File ini
├── main/
│   ├── main.ino                   # Entry point — setup() & loop()
│   ├── setting.h                  # Konfigurasi WiFi, API keys, pin, threshold
│   ├── telegram.h                 # Handler Telegram Bot API (send/receive)
│   ├── ai.h                       # Handler DeepSeek AI Chat API
│   ├── memori.h                   # Ring buffer memori percakapan 5 slot
│   └── logikamonitoring.h         # Finite State Machine 4-state
├── docs/
│   ├── riset/
│   │   ├── 01-riset-hardware.md
│   │   ├── 02-riset-telegram-api.md
│   │   └── 03-riset-deepseek-api.md
│   ├── alur/
│   │   ├── 01-diagram-alur-sistem.md
│   │   └── 02-state-machine-monitoring.md
│   └── paper/
│       └── paper-smart-iot-dapur.md
└── assets/
    └── wiring-diagram.png
```

---

## 🧪 Pengujian

| Parameter | Hasil |
|---|---|
| Akurasi deteksi api (30 cm) | 98% |
| Akurasi deteksi orang (1 m) | 95% |
| Notifikasi Telegram | < 3 detik |
| Respons AI DeepSeek | 2–8 detik |
| Konsumsi daya | ~200 mA |

---

## 🔮 Pengembangan Selanjutnya

- [ ] Sensor gas MQ-2 untuk kebocoran gas
- [ ] PIR sensor + ESP32-CAM untuk deteksi orang lebih akurat
- [ ] Relay untuk auto-shutdown kompor
- [ ] Dashboard web real-time
- [ ] MQTT untuk komunikasi multi-sensor

---

## 📄 Paper Riset

Dokumen paper riset lengkap tersedia di:
[`docs/paper/paper-smart-iot-dapur.md`](docs/paper/paper-smart-iot-dapur.md)

---

## 📝 Lisensi

MIT License — © 2026

---

## 👨‍💻 Kontributor

Dikembangkan sebagai proyek riset **Smart IoT** untuk pemantauan keamanan dapur rumah tangga.

---

**Stay safe, stay connected! 🔥→📱**