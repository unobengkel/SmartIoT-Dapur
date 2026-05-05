#ifndef SETTING_H
#define SETTING_H

// ============================================================
//  SETTING.H — Konfigurasi Smart IoT Pemantauan Dapur
//  Board: Wemos ESP8266
// ============================================================

// ---------------------- WiFi --------------------------------
#define WIFI_SSID           "nama_wifi_anda"
#define WIFI_PASSWORD       "password_wifi_anda"

// ---------------------- Telegram Bot -------------------------
#define TELEGRAM_BOT_TOKEN  "123456789:ABCdefGHIjklMNOpqrsTUVwxyz"
#define TELEGRAM_CHAT_ID    "1234567890"                     // Chat ID user (opsional, bisa auto-detect)

// ---------------------- DeepSeek AI --------------------------
#define DEEPSEEK_API_KEY    "sk-xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"
#define DEEPSEEK_MODEL      "deepseek-chat"
#define DEEPSEEK_MAX_TOKENS 256                              // Batasi response agar muat di RAM ESP8266
#define DEEPSEEK_TEMP       0.7

// ---------------------- Pin Sensor ---------------------------
#define PIN_FLAME_DO        D1                               // GPIO5  - Sensor Flame (digital)
#define PIN_FLAME_AO        A0                               // ADC0   - Sensor Flame (analog, opsional)
#define PIN_TRIG            D2                               // GPIO4  - HC-SR04 Trigger
#define PIN_ECHO            D3                               // GPIO0  - HC-SR04 Echo (via voltage divider!)
#define PIN_LED             D4                               // GPIO2  - Built-in LED (LOW = menyala)

// ---------------------- Threshold Sensor --------------------
#define JARAK_ORANG_CM      100                              // cm — jarak maksimal untuk deteksi orang
#define FLAME_DEBOUNCE_MS   500                              // ms  — debounce sensor flame

// ---------------------- Timer Monitoring --------------------
#define WASPADA_TIMEOUT_MS      600000                       // 10 menit — sebelum state BAHAYA
#define ALERT_REPEAT_INTERVAL_MS 300000                      // 5 menit  — kirim ulang alert saat BAHAYA

// ---------------------- Interval Loop -----------------------
#define SENSOR_READ_INTERVAL_MS     2000                    // 2 detik — baca sensor
#define TELEGRAM_POLL_INTERVAL_MS   2000                    // 2 detik — cek pesan Telegram
#define AI_TIMEOUT_MS               15000                   // 15 detik — timeout tunggu respons AI

// ---------------------- Memori Ring Buffer -------------------
#define MEMORI_MAX_ENTRIES          5                        // Jumlah maksimal riwayat percakapan

// ---------------------- Serial Debug -------------------------
#define SERIAL_BAUD         115200
#define DEBUG_ENABLED        true                           // set false untuk nonaktifkan Serial.print

// ---------------------- Versi --------------------------------
#define VERSION_STRING       "Smart IoT Dapur v1.0"

#endif // SETTING_H