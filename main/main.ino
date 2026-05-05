// ============================================================
//  MAIN.INO — Smart IoT Pemantauan Dapur Rumah
//  Board: Wemos ESP8266
//  Deskripsi: Integrasi sensor flame + ultrasonik,
//             monitoring FSM, notifikasi Telegram,
//             dan AI DeepSeek untuk tanya-jawab.
// ============================================================

#include "setting.h"
#include "memori.h"
#include "logikamonitoring.h"
#include "telegram.h"
#include "ai.h"

// ===================== GLOBAL =====================
unsigned long last_telegram_poll = 0;
bool system_ready = false;

// ===================== CALLBACKS =====================

// Dipanggil saat masuk state BAHAYA
void on_bahaya() {
  if (DEBUG_ENABLED) Serial.println("🚨 CALLBACK: BAHAYA terdeteksi!");
  String durasi = monitor.get_durasi_string();
  telegram.kirim_alert_bahaya(durasi);
  // Blink LED cepat sebagai indikator lokal
  for (int i = 0; i < 10; i++) {
    digitalWrite(PIN_LED, LOW);
    delay(100);
    digitalWrite(PIN_LED, HIGH);
    delay(100);
  }
}

// Dipanggil saat kembali aman dari BAHAYA
void on_aman() {
  if (DEBUG_ENABLED) Serial.println("✅ CALLBACK: Status kembali AMAN!");
  telegram.kirim_info_aman();
  digitalWrite(PIN_LED, HIGH); // Matikan LED
}

// ===================== COMMAND HANDLER =====================

// Proses command dari Telegram
// Return: true jika command berhasil diproses
bool proses_command(String chat_id, String text) {
  text.trim();

  // /start atau /info
  if (text == "/start" || text == "/info") {
    telegram.send_message(chat_id, "🤖 *Smart IoT Dapur — SISTEM ONLINE*\n\n"
                          "Gunakan /bantuan untuk melihat daftar perintah.");
    return true;
  }

  // /status
  if (text == "/status") {
    String status = monitor.get_status_report();
    telegram.send_message(chat_id, status);
    return true;
  }

  // /bantuan atau /help
  if (text == "/bantuan" || text == "/help") {
    telegram.kirim_bantuan();
    return true;
  }

  // /reset — reset memori AI
  if (text == "/reset") {
    memori.reset();
    telegram.send_message(chat_id, "🧹 *Memori AI berhasil direset.*\nPercakapan sebelumnya telah dihapus.");
    return true;
  }

  // /debug — debug info (jika DEBUG_ENABLED)
  if (text == "/debug" && DEBUG_ENABLED) {
    String debug = "🐛 *DEBUG INFO*\n\n";
    debug += "State: " + monitor.get_state_string() + "\n";
    debug += "API Menyala: " + String(monitor.is_api_menyala() ? "Ya" : "Tidak") + "\n";
    debug += "Ada Orang: " + String(monitor.is_ada_orang() ? "Ya" : "Tidak") + "\n";
    debug += "Jarak: " + String(monitor.get_jarak_cm()) + " cm\n";
    debug += "Memori entries: " + String(memori.get_count()) + "/" + String(MEMORI_MAX_ENTRIES) + "\n";
    debug += "Free heap: " + String(ESP.getFreeHeap()) + " bytes\n";
    debug += "WiFi RSSI: " + String(WiFi.RSSI()) + " dBm";
    telegram.send_message(chat_id, debug);
    return true;
  }

  return false; // Bukan command, akan diproses oleh AI
}

// Proses pesan dari Telegram
void proses_pesan_telegram(String chat_id, String text) {
  if (DEBUG_ENABLED) {
    Serial.print("[MAIN] Pesan: \"");
    Serial.print(text);
    Serial.println("\"");
  }

  // Cek apakah ini command
  if (proses_command(chat_id, text)) {
    return;
  }

  // Bukan command — tanya ke AI DeepSeek
  telegram.send_message(chat_id, "🤔 *Memproses pertanyaan...*\nMohon tunggu sebentar.");

  String response_ai = "";
  String system_prompt = ai_handler.build_system_prompt_with_status();

  bool success = ai_handler.chat_with_memory(text, system_prompt, response_ai);

  if (success) {
    // Kirim respons AI ke user
    telegram.send_message(chat_id, response_ai);
  } else {
    // Kirim pesan error
    String error_msg = "❌ *Maaf, gagal menghubungi AI.*\n";
    error_msg += "Error: " + ai_handler.get_last_error() + "\n";
    error_msg += "Silakan coba lagi nanti.";
    telegram.send_message(chat_id, error_msg);
  }
}

// ===================== SETUP =====================

void setup() {
  // Init Serial
  Serial.begin(SERIAL_BAUD);
  delay(1000);
  Serial.println();
  Serial.println("========================================");
  Serial.println("  Smart IoT Pemantauan Dapur v1.0");
  Serial.println("  Board: Wemos ESP8266");
  Serial.println("========================================");

  // Init Pin
  pinMode(PIN_FLAME_DO, INPUT);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, HIGH); // LED mati (active low)

  // Connect WiFi
  Serial.print("[SETUP] Menghubungkan ke WiFi: ");
  Serial.print(WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  WiFi.setAutoReconnect(true);

  int attempt = 0;
  while (WiFi.status() != WL_CONNECTED && attempt < 30) {
    delay(500);
    Serial.print(".");
    attempt++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n[SETUP] WiFi terhubung!");
    Serial.print("[SETUP] IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\n[SETUP] GAGAL konek WiFi! Cek SSID/PW.");
    // Blink LED error
    while (1) {
      digitalWrite(PIN_LED, LOW);
      delay(200);
      digitalWrite(PIN_LED, HIGH);
      delay(200);
    }
  }

  // Init modul
  telegram.begin();
  ai_handler.begin();

  // Kirim notifikasi startup
  telegram.kirim_info_system();

  system_ready = true;
  Serial.println("[SETUP] Sistem siap!");
}

// ===================== LOOP =====================

void loop() {
  if (!system_ready) {
    delay(1000);
    return;
  }

  unsigned long now = millis();

  // 1. Baca semua sensor (non-blocking, sesuai interval)
  monitor.baca_semua_sensor();

  // 2. Jalankan state machine monitoring
  monitor.jalankan(on_bahaya, on_aman);

  // 3. Poll Telegram untuk pesan baru
  if (now - last_telegram_poll >= TELEGRAM_POLL_INTERVAL_MS) {
    last_telegram_poll = now;

    String chat_id = "";
    String text = "";
    if (telegram.get_updates(chat_id, text, 5)) {
      proses_pesan_telegram(chat_id, text);
    }
  }

  // 4. Heartbeat LED (indikator sistem berjalan)
  static unsigned long last_heartbeat = 0;
  if (now - last_heartbeat >= 5000) {
    last_heartbeat = now;
    digitalWrite(PIN_LED, LOW);
    delay(50);
    digitalWrite(PIN_LED, HIGH);
  }

  // 5. Check WiFi reconnect
  if (WiFi.status() != WL_CONNECTED) {
    if (DEBUG_ENABLED) Serial.println("[WIFI] Koneksi terputus! Mencoba reconnect...");
    WiFi.reconnect();
    delay(5000);
  }

  // Yield ke system (ESP8266 internal tasks)
  yield();
}