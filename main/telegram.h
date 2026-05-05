#ifndef TELEGRAM_H
#define TELEGRAM_H

#include <ESP8266WiFi.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include "setting.h"

// ============================================================
//  TELEGRAM.H — Handler Telegram Bot API
//  - sendMessage() : Kirim pesan ke user
//  - getUpdates()  : Ambil pesan masuk (long polling)
// ============================================================

class Telegram {
private:
  WiFiClientSecure _client;
  String _token;
  long _last_update_id;
  String _last_error;

public:
  Telegram() {
    _token = TELEGRAM_BOT_TOKEN;
    _last_update_id = 0;
    _last_error = "";
  }

  // Inisialisasi — set insecure connection untuk ESP8266
  void begin() {
    _client.setInsecure();  // Skip TLS cert verification
    if (DEBUG_ENABLED) {
      Serial.println("[TELEGRAM] Handler siap.");
    }
  }

  // Set last update id (untuk persistensi restart)
  void set_last_update_id(long id) {
    _last_update_id = id;
  }

  long get_last_update_id() {
    return _last_update_id;
  }

  String get_last_error() {
    return _last_error;
  }

  // ============= KIRIM PESAN =============

  // Kirim pesan teks ke chat tertentu
  // chat_id: ID chat Telegram
  // text: isi pesan
  // Return: true jika berhasil
  bool send_message(String chat_id, String text) {
    if (!_client.connect("api.telegram.org", 443)) {
      _last_error = "Gagal konek ke Telegram API";
      if (DEBUG_ENABLED) Serial.println("[TELEGRAM] Gagal konek HTTPS.");
      return false;
    }

    // Escape karakter khusus untuk JSON
    text = escape_json(text);

    String url = "/bot" + _token + "/sendMessage";
    String payload = "{\"chat_id\":\"" + chat_id + "\","
                     "\"text\":\"" + text + "\","
                     "\"parse_mode\":\"Markdown\"}";

    _client.println("POST " + url + " HTTP/1.1");
    _client.println("Host: api.telegram.org");
    _client.println("Content-Type: application/json");
    _client.print("Content-Length: ");
    _client.println(payload.length());
    _client.println();
    _client.println(payload);

    // Baca response
    String response = read_response();

    // Parse response JSON
    StaticJsonDocument<512> doc;
    DeserializationError error = deserializeJson(doc, response);
    if (error) {
      _last_error = "JSON parse error: " + String(error.c_str());
      if (DEBUG_ENABLED) Serial.println("[TELEGRAM] JSON parse error: " + String(error.c_str()));
      return false;
    }

    bool ok = doc["ok"] | false;
    if (!ok) {
      _last_error = String(doc["description"] | "Unknown error");
      if (DEBUG_ENABLED) Serial.println("[TELEGRAM] sendMessage gagal: " + _last_error);
    }
    return ok;
  }

  // Kirim pesan ke default chat ID dari setting.h
  bool send_message_default(String text) {
    return send_message(TELEGRAM_CHAT_ID, text);
  }

  // ============= TERIMA PESAN =============

  // Ambil pesan baru dari Telegram (long polling)
  // timeout: maksimal detik menunggu (default 10)
  // chat_id_out: [out] chat ID pengirim
  // text_out:    [out] isi pesan
  // Return: true jika ada pesan baru
  bool get_updates(String &chat_id_out, String &text_out, int timeout_sec = 10) {
    if (!_client.connect("api.telegram.org", 443)) {
      _last_error = "Gagal konek ke Telegram API";
      return false;
    }

    String url = "/bot" + _token + "/getUpdates?offset="
                 + String(_last_update_id + 1)
                 + "&timeout=" + String(timeout_sec)
                 + "&limit=1";

    _client.println("GET " + url + " HTTP/1.1");
    _client.println("Host: api.telegram.org");
    _client.println("Connection: close");
    _client.println();

    String response = read_response();

    // Parse
    StaticJsonDocument<1024> doc;
    DeserializationError error = deserializeJson(doc, response);
    if (error) {
      _last_error = "JSON parse error";
      return false;
    }

    bool ok = doc["ok"] | false;
    if (!ok) return false;

    JsonArray result = doc["result"].as<JsonArray>();
    if (result.size() == 0) return false;

    // Ambil update pertama
    JsonObject update = result[0];
    _last_update_id = update["update_id"];

    // Cek apakah ada message
    if (!update.containsKey("message")) return false;

    JsonObject message = update["message"];
    if (!message.containsKey("text")) return false;

    chat_id_out = message["chat"]["id"].as<String>();
    text_out = message["text"].as<String>();

    if (DEBUG_ENABLED) {
      Serial.print("[TELEGRAM] Pesan dari ");
      Serial.print(chat_id_out);
      Serial.print(": ");
      Serial.println(text_out);
    }

    return true;
  }

  // ============= PESAN TERFORMAT =============

  // Kirim alert bahaya
  void kirim_alert_bahaya(String durasi) {
    String text = "⚠️ *PERINGATAN BAHAYA — Smart IoT Dapur* ⚠️\n\n";
    text += "🔥 *Status Kompor:* MENYALA\n";
    text += "👤 *Orang Terdeteksi:* TIDAK ADA\n";
    text += "⏱️ *Durasi Tanpa Pengawasan:* " + durasi + "\n";
    text += "📊 *Tingkat Bahaya:* TINGGI\n\n";
    text += "⚠️ Harap segera kembali ke dapur!";
    send_message_default(text);
  }

  // Kirim notifikasi aman
  void kirim_info_aman() {
    String text = "✅ *STATUS AMAN — Smart IoT Dapur*\n\n";
    text += "Pengawasan dapur telah kembali normal.\n";
    text += "Terima kasih.";
    send_message_default(text);
  }

  // Kirim status lengkap
  void kirim_status(String status_report) {
    send_message_default(status_report);
  }

  // Kirim pesan info sistem
  void kirim_info_system() {
    String text = "🤖 *" + String(VERSION_STRING) + "*\n\n";
    text += "🟢 Sistem: *ONLINE*\n";
    text += "📶 WiFi: *" + String(WiFi.SSID()) + "*\n";
    text += "🌐 IP: *" + WiFi.localIP().toString() + "*\n";
    text += "🧠 AI: *DeepSeek " + String(DEEPSEEK_MODEL) + "*\n";
    text += "📝 Memori: *" + String(MEMORI_MAX_ENTRIES) + " percakapan*\n\n";
    text += "Command:\n";
    text += "/status — Cek status dapur\n";
    text += "/info   — Info sistem\n";
    text += "/bantuan — Daftar perintah\n";
    text += "/reset  — Reset memori AI\n";
    text += "\nAtau kirim pesan bebas untuk bertanya ke AI!";
    send_message_default(text);
  }

  // Kirim daftar bantuan
  void kirim_bantuan() {
    String text = "📋 *BANTUAN — Smart IoT Dapur*\n\n";
    text += "/status  — Lihat status kompor & sensor\n";
    text += "/info    — Info sistem & versi\n";
    text += "/bantuan — Tampilkan menu ini\n";
    text += "/reset   — Hapus memori percakapan AI\n\n";
    text += "Anda juga bisa bertanya bebas, misalnya:\n";
    text += "\"Apakah kompor aman?\"\n";
    text += "\"Berapa lama kompor menyala?\"\n";
    text += "\"Apa yang harus saya lakukan jika kompor lupa dimatikan?\"";
    send_message_default(text);
  }

private:
  // Baca HTTP response body
  String read_response() {
    unsigned long start = millis();
    String response = "";
    bool body_started = false;

    while (_client.connected() || _client.available()) {
      if (millis() - start > 10000) break; // 10 detik timeout

      if (_client.available()) {
        String line = _client.readStringUntil('\n');
        if (!body_started) {
          if (line == "\r" || line.length() <= 1) {
            body_started = true; // Header selesai
          }
        } else {
          response += line;
        }
      }
    }
    _client.stop();
    return response;
  }

  // Escape karakter khusus untuk JSON
  String escape_json(String input) {
    String output = "";
    for (unsigned int i = 0; i < input.length(); i++) {
      char c = input.charAt(i);
      switch (c) {
        case '"':  output += "\\\""; break;
        case '\\': output += "\\\\"; break;
        case '\n': output += "\\n"; break;
        case '\r': output += "\\r"; break;
        case '\t': output += "\\t"; break;
        default:   output += c; break;
      }
    }
    return output;
  }
};

// Instance global
Telegram telegram;

#endif // TELEGRAM_H