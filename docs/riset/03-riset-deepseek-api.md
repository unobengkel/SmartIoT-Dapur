# Riset DeepSeek API — Smart IoT Pemantauan Dapur

## 1. Pendahuluan

DeepSeek adalah model AI bahasa besar (LLM) yang menyediakan API kompatibel OpenAI. Untuk proyek ini, ESP8266 akan mengirim request HTTP POST via metode **Curl-like HTTPS** ke endpoint DeepSeek untuk memproses pertanyaan pengguna dari Telegram.

---

## 2. Informasi API DeepSeek

| Parameter | Value |
|---|---|
| **Base URL** | `https://api.deepseek.com` |
| **Endpoint Chat** | `https://api.deepseek.com/v1/chat/completions` |
| **Model** | `deepseek-chat` |
| **Autentikasi** | Bearer Token via Header `Authorization` |
| **Method** | POST |
| **Content-Type** | `application/json` |
| **Max Tokens** | Default 4096, dapat diatur |
| **Temperature** | 0.0 – 2.0 (rekomendasi 0.7) |

> Referensi: [https://api-docs.deepseek.com/](https://api-docs.deepseek.com/)

---

## 3. Format Request (Curl → ESP8266)

### Curl Asli
```bash
curl https://api.deepseek.com/v1/chat/completions \
  -H "Content-Type: application/json" \
  -H "Authorization: Bearer $DEEPSEEK_API_KEY" \
  -d '{
    "model": "deepseek-chat",
    "messages": [
      {"role": "system", "content": "Kamu adalah asisten pemantau dapur rumah."},
      {"role": "user", "content": "status kompor"}
    ],
    "temperature": 0.7,
    "max_tokens": 256
  }'
```

### ESP8266 HTTPS POST (Curl-style)
```cpp
#include <ESP8266WiFi.h>
#include <WiFiClientSecure.h>

WiFiClientSecure client_ai;
client_ai.setInsecure();

String host = "api.deepseek.com";
String url = "/v1/chat/completions";

String payload = "{"
  "\"model\":\"deepseek-chat\","
  "\"messages\":["
    "{\"role\":\"system\",\"content\":\"" + system_prompt + "\"},"
    "{\"role\":\"user\",\"content\":\"" + user_message + "\"}"
  "],"
  "\"temperature\":0.7,"
  "\"max_tokens\":256"
"}";

client_ai.connect(host.c_str(), 443);
client_ai.println("POST " + url + " HTTP/1.1");
client_ai.println("Host: " + host);
client_ai.println("Content-Type: application/json");
client_ai.println("Authorization: Bearer " + String(DEEPSEEK_API_KEY));
client_ai.print("Content-Length: ");
client_ai.println(payload.length());
client_ai.println();
client_ai.println(payload);
```

---

## 4. Format Response JSON

### Response Sukses
```json
{
  "id": "chatcmpl-abc123",
  "object": "chat.completion",
  "created": 1677858242,
  "model": "deepseek-chat",
  "choices": [
    {
      "index": 0,
      "message": {
        "role": "assistant",
        "content": "Kompor saat ini dalam kondisi menyala. Tidak ada orang terdeteksi di dapur. Mohon segera cek kondisi dapur Anda."
      },
      "finish_reason": "stop"
    }
  ],
  "usage": {
    "prompt_tokens": 25,
    "completion_tokens": 30,
    "total_tokens": 55
  }
}
```

### Response Error
```json
{
  "error": {
    "message": "Incorrect API key provided",
    "type": "invalid_request_error",
    "param": null,
    "code": "invalid_api_key"
  }
}
```

---

## 5. Parsing Response di Arduino

### Menggunakan ArduinoJson
```cpp
#include <ArduinoJson.h>

// response dari DeepSeek API
StaticJsonDocument<2048> doc;
DeserializationError error = deserializeJson(doc, response);

if (!error) {
  const char* ai_message = doc["choices"][0]["message"]["content"];
  int total_tokens = doc["usage"]["total_tokens"];
  String reply = String(ai_message);
  // Kirim reply ke Telegram
} else {
  String reply = "Maaf, AI sedang tidak tersedia.";
}
```

### Catatan Ukuran JSON
- Response AI bisa mencapai 2000+ karakter
- Gunakan **DynamicJsonDocument** jika RAM terbatas, atau **StaticJsonDocument** dengan ukuran besar (2048–4096 bytes)
- **Risiko**: ESP8266 hanya memiliki ~80 KB RAM user; response AI yang terlalu besar bisa menyebabkan crash → parameter `max_tokens` sangat penting

---

## 6. Optimasi untuk ESP8266 (RAM Terbatas)

| Strategi | Keterangan |
|---|---|
| **max_tokens = 128–256** | Batasi panjang response AI agar muat di RAM ESP8266 |
| **System Prompt Singkat** | "Anda asisten dapur. Jawab singkat max 2 kalimat." |
| **Streaming Response (opsional)** | Perlu library khusus, lebih kompleks di ESP8266 |
| **Timeout HTTP** | Set 15–30 detik, karena API bisa lambat (ESP8266 limitasi) |
| **Error Handling** | Jika gagal, kirim balasan default: "AI tidak tersedia, coba lagi nanti." |

---

## 7. System Prompt untuk Proyek Ini

### Prompt Rekomendasi
```
Kamu adalah asisten pemantau dapur rumah berbasis IoT. 
Tugasmu:
1. Menjawab pertanyaan pengguna tentang status kompor.
2. Memberikan saran keamanan jika kompor menyala tanpa pengawasan.
3. Menjawab secara singkat, ramah, dan informatif (maksimal 2-3 kalimat).
4. Jika pengguna bertanya di luar konteks dapur, arahkan kembali ke topik.
5. Data sensor saat ini akan disertakan dalam prompt pengguna.
```

### Contoh Prompt ke AI
```
Status sensor:
- Kompor: MENYALA
- Orang terdeteksi: TIDAK ADA
- Durasi tanpa pengawasan: 3 menit

Pengguna bertanya: "Apakah aman ditinggal?"
```

---

## 8. Daftar Pustaka Arduino yang Dibutuhkan

| Library | Versi | Fungsi |
|---|---|---|
| `ESP8266WiFi` | Built-in | Koneksi WiFi |
| `WiFiClientSecure` | Built-in | HTTPS client |
| `ArduinoJson` | v6.21+ | Parsing JSON |

---

## 9. Registrasi & API Key

1. Kunjungi [https://platform.deepseek.com/](https://platform.deepseek.com/)
2. Daftar akun (mendukung login Google/GitHub)
3. Buka **API Keys** di dashboard
4. Buat API Key baru, simpan di `setting.h`
5. **Pricing**: Lihat halaman pricing terbaru (ada free tier terbatas)