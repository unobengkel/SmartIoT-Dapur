#ifndef AI_H
#define AI_H

#include <ESP8266WiFi.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include "setting.h"

// ============================================================
//  AI.H — Handler DeepSeek AI API via Curl/HTTP POST
//  Endpoint: https://api.deepseek.com/v1/chat/completions
//  Referensi: https://api-docs.deepseek.com/
// ============================================================

class DeepSeekAI {
private:
  WiFiClientSecure _client;
  String _api_key;
  String _base_url;
  String _last_error;
  unsigned long _last_request_time;

public:
  DeepSeekAI() {
    _api_key = DEEPSEEK_API_KEY;
    _base_url = "api.deepseek.com";
    _last_error = "";
    _last_request_time = 0;
  }

  void begin() {
    _client.setInsecure();  // Skip TLS cert verification
    if (DEBUG_ENABLED) {
      Serial.println("[AI] DeepSeek handler siap.");
    }
  }

  String get_last_error() {
    return _last_error;
  }

  // ============= CHAT COMPLETION =============

  // Kirim prompt ke DeepSeek AI dan dapatkan respons
  // messages_json: JSON string array of messages [{role, content}, ...]
  // system_prompt: system prompt opsional (bisa kosong "")
  // response_out:  [out] respons dari AI
  // Return: true jika berhasil
  bool chat(String messages_json, String system_prompt, String &response_out) {
    _last_request_time = millis();

    if (!_client.connect(_base_url.c_str(), 443)) {
      _last_error = "Gagal konek ke DeepSeek API";
      if (DEBUG_ENABLED) Serial.println("[AI] Gagal konek HTTPS ke DeepSeek.");
      return false;
    }

    String url = "/v1/chat/completions";

    // Bangun payload JSON
    String payload = "{";
    payload += "\"model\":\"" + String(DEEPSEEK_MODEL) + "\",";
    payload += "\"messages\":[";

    // System prompt (jika ada)
    if (system_prompt.length() > 0) {
      payload += "{\"role\":\"system\",\"content\":\"" + escape_json(system_prompt) + "\"},";
    }

    // Messages history
    payload += messages_json;
    payload += "],";

    payload += "\"max_tokens\":" + String(DEEPSEEK_MAX_TOKENS) + ",";
    payload += "\"temperature\":" + String(DEEPSEEK_TEMP);
    payload += "}";

    // Kirim HTTP request
    _client.println("POST " + url + " HTTP/1.1");
    _client.println("Host: " + _base_url);
    _client.println("Content-Type: application/json");
    _client.println("Authorization: Bearer " + _api_key);
    _client.print("Content-Length: ");
    _client.println(payload.length());
    _client.println();
    _client.println(payload);

    if (DEBUG_ENABLED) {
      Serial.print("[AI] Payload size: ");
      Serial.print(payload.length());
      Serial.println(" bytes");
    }

    // Baca response dengan timeout
    String response = read_response();

    // Parse response JSON
    StaticJsonDocument<1536> doc;
    DeserializationError error = deserializeJson(doc, response);
    if (error) {
      _last_error = "AI JSON parse error: " + String(error.c_str());
      if (DEBUG_ENABLED) {
        Serial.print("[AI] JSON parse error: ");
        Serial.println(error.c_str());
        Serial.print("[AI] Raw response (first 200): ");
        Serial.println(response.substring(0, 200));
      }
      return false;
    }

    // Cek apakah ada error
    if (doc.containsKey("error")) {
      _last_error = String(doc["error"]["message"] | "Unknown AI error");
      if (DEBUG_ENABLED) Serial.println("[AI] API Error: " + _last_error);
      return false;
    }

    // Ambil response content
    JsonObject choice = doc["choices"][0];
    response_out = choice["message"]["content"].as<String>();

    // Hitung token usage (debug)
    if (DEBUG_ENABLED && doc.containsKey("usage")) {
      Serial.print("[AI] Token used: ");
      Serial.print(doc["usage"]["total_tokens"].as<int>());
      Serial.print(" (prompt: ");
      Serial.print(doc["usage"]["prompt_tokens"].as<int>());
      Serial.print(", completion: ");
      Serial.print(doc["usage"]["completion_tokens"].as<int>());
      Serial.println(")");
    }

    if (DEBUG_ENABLED) {
      Serial.print("[AI] Response: ");
      Serial.println(response_out);
    }

    return true;
  }

  // ============= CHAT DENGAN MEMORI =============

  // Kirim chat ke DeepSeek dengan otomatis menyertakan memori percakapan
  // user_message: pesan dari user
  // system_prompt: system prompt opsional
  // response_out:  [out] respons AI
  // Return: true jika berhasil
  bool chat_with_memory(String user_message, String system_prompt, String &response_out) {
    // Dapatkan memori percakapan dalam format JSON
    String memory_json = memori.ke_json();

    // Hapus bracket [] dari memory_json untuk digabung dengan user message
    // Karena messages_json di chat() sudah akan membungkus dengan []
    // Kita perlu inject memory_json + user_message ke dalam array yang sama

    // Bangun messages_json yang mencakup memori + pesan user baru
    String messages_json = "";

    // Tambahkan memori yang sudah ada (tanpa bracket luar)
    if (memori.get_count() > 0) {
      messages_json = memory_json.substring(1, memory_json.length() - 1); // hapus [ ]
      messages_json += ",";
    }

    // Tambahkan pesan user baru
    messages_json += "{\"role\":\"user\",\"content\":\"" + memori.escape_json(user_message) + "\"}";

    // Panggil chat dengan messages lengkap
    bool success = chat(messages_json, system_prompt, response_out);

    if (success) {
      // Simpan ke memori
      memori.tambah("user", user_message);
      memori.tambah("assistant", response_out);
      if (DEBUG_ENABLED) {
        Serial.println("[AI] Percakapan tersimpan ke memori.");
      }
    }

    return success;
  }

  // ============= PROMPT BUILDER =============

  // Bangun system prompt untuk konteks Smart IoT Dapur
  String build_system_prompt() {
    String prompt = "Kamu adalah asisten AI untuk Smart IoT Pemantauan Dapur. ";
    prompt += "Tugasmu membantu pengguna memantau keamanan dapur. ";
    prompt += "Kamu bisa menjawab pertanyaan tentang status kompor, keamanan dapur, dan tips memasak. ";
    prompt += "Gunakan bahasa Indonesia yang ramah. ";
    prompt += "Jawab singkat maksimal 3-4 kalimat. ";
    return prompt;
  }

  // Bangun system prompt dengan konteks status sensor terkini
  String build_system_prompt_with_status() {
    String prompt = build_system_prompt();
    prompt += " Status terkini: ";
    prompt += monitor.get_status_report();
    return prompt;
  }

private:
  // Baca HTTP response body
  String read_response() {
    unsigned long start = millis();
    String response = "";
    bool body_started = false;

    while (_client.connected() || _client.available()) {
      if (millis() - start > AI_TIMEOUT_MS) {
        if (DEBUG_ENABLED) Serial.println("[AI] Timeout membaca response");
        break;
      }

      if (_client.available()) {
        String line = _client.readStringUntil('\n');
        if (!body_started) {
          if (line == "\r" || line.length() <= 1) {
            body_started = true;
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
DeepSeekAI ai_handler;

#endif // AI_H