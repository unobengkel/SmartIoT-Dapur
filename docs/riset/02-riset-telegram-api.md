# Riset Telegram Bot API — Smart IoT Pemantauan Dapur

## 1. Pembuatan Bot Telegram

### Langkah:
1. Buka Telegram, cari **@BotFather**
2. Kirim perintah `/newbot`
3. Masukkan nama bot: `Smart Dapur Monitor`
4. Masukkan username bot: `smart_dapur_bot` (harus unik, diakhiri `bot`)
5. Simpan **Bot Token** yang diberikan, format: `123456789:ABCdefGHIjklMNOpqrsTUVwxyz`

---

## 2. API Endpoint Relevan

| Method | Endpoint | Fungsi |
|---|---|---|
| `getMe` | `https://api.telegram.org/bot<TOKEN>/getMe` | Cek info bot |
| `getUpdates` | `https://api.telegram.org/bot<TOKEN>/getUpdates` | Ambil pesan masuk (long polling) |
| `sendMessage` | `https://api.telegram.org/bot<TOKEN>/sendMessage` | Kirim pesan ke chat |

---

## 3. Long Polling dengan getUpdates

### Request (GET)
```
https://api.telegram.org/bot<TOKEN>/getUpdates?offset=-1&timeout=30
```

| Parameter | Value | Keterangan |
|---|---|---|
| `offset` | `-1` (awal), lalu `update_id + 1` | Menghindari duplikat pesan |
| `timeout` | `10–60` detik | Menahan koneksi untuk real-time |

### Response JSON (Contoh)
```json
{
  "ok": true,
  "result": [
    {
      "update_id": 123456789,
      "message": {
        "message_id": 1,
        "from": {
          "id": 12345678,
          "first_name": "User",
          "username": "user123"
        },
        "chat": {
          "id": 12345678,
          "type": "private"
        },
        "date": 1700000000,
        "text": "status kompor"
      }
    }
  ]
}
```

### Parsing JSON di Arduino
Gunakan library **ArduinoJson** v6+:
```cpp
#include <ArduinoJson.h>

// response = HTTP body dari getUpdates
StaticJsonDocument<1024> doc;
deserializeJson(doc, response);
long chat_id = doc["result"][0]["message"]["chat"]["id"];
const char* text = doc["result"][0]["message"]["text"];
long update_id = doc["result"][0]["update_id"];
```

---

## 4. Mengirim Pesan dengan sendMessage

### Request (POST)
```
https://api.telegram.org/bot<TOKEN>/sendMessage
```

### HTTP Body (application/json)
```json
{
  "chat_id": 12345678,
  "text": "Kompor menyala! Tidak ada orang di dapur.",
  "parse_mode": "Markdown"
}
```

### Contoh ESP8266 HTTPS POST
```cpp
#include <ESP8266WiFi.h>
#include <WiFiClientSecure.h>

WiFiClientSecure client;
client.setInsecure(); // Skip TLS verification (untuk ESP8266)

String url = "/bot" + BOT_TOKEN + "/sendMessage";
String payload = "{\"chat_id\":" + String(CHAT_ID) + 
                 ",\"text\":\"" + message + "\"}";

client.connect("api.telegram.org", 443);
client.println("POST " + url + " HTTP/1.1");
client.println("Host: api.telegram.org");
client.println("Content-Type: application/json");
client.print("Content-Length: ");
client.println(payload.length());
client.println();
client.println(payload);
```

### Response Sukses
```json
{
  "ok": true,
  "result": {
    "message_id": 2,
    "from": { ... },
    "chat": { ... },
    "date": 1700000100,
    "text": "Kompor menyala! Tidak ada orang di dapur."
  }
}
```

---

## 5. Format Pesan & Command

### Daftar Command Bot
| Command | Fungsi | Response |
|---|---|---|
| `/status` | Cek status kompor & orang | "Kompor: Menyala | Orang: Tidak ada" |
| `/info` | Info sistem | "Smart IoT Dapur v1.0. Sensor aktif." |
| `/bantuan` | Daftar perintah | List command lengkap |
| Pesan bebas | Dikirim ke DeepSeek AI | Response AI |

### Format Pesan Peringatan
```
⚠️ PERINGATAN BAHAYA ⚠️
Kompor: MENYALA 🔥
Orang Terdeteksi: TIDAK ADA 🚫
Durasi Tanpa Pengawasan: 5 menit
Status: BAHAYA
```

---

## 6. Rate Limit & Best Practice

| Batasan | Value |
|---|---|
| **Pesan per detik** | ~30 (per chat) |
| **Pesan per menit** | ~20 (global bot) |
| **Ukuran pesan** | Maks 4096 karakter |

### Best Practice:
1. Gunakan **offset** untuk menghindari looping pesan yang sama
2. Set **timeout** 30 detik untuk efisiensi baterai
3. Pisahkan command (`/` prefix) dari pesan chat AI biasa
4. Implementasi **message queue** jika ada burst notifikasi
5. Simpan `last_update_id` di EEPROM untuk persistensi saat restart