#ifndef LOGIKAMONITORING_H
#define LOGIKAMONITORING_H

#include <Arduino.h>
#include "setting.h"

// ============================================================
//  LOGIKAMONITORING.H — Finite State Machine Pemantauan Dapur
//  4 State: IDLE, MENYALA_NORMAL, MENYALA_WASPADA, MENYALA_BAHAYA
// ============================================================

enum SystemState {
  IDLE = 0,
  MENYALA_NORMAL = 1,
  MENYALA_WASPADA = 2,
  MENYALA_BAHAYA = 3
};

class LogikaMonitoring {
private:
  SystemState _current_state;
  unsigned long _timer_waspada_start;
  unsigned long _last_alert_time;
  unsigned long _last_sensor_read;
  bool _alert_sent;

  // Variabel sensor terbaru (cache)
  bool _api_menyala;
  bool _ada_orang;
  float _jarak_cm;

public:
  LogikaMonitoring() {
    _current_state = IDLE;
    _timer_waspada_start = 0;
    _last_alert_time = 0;
    _last_sensor_read = 0;
    _alert_sent = false;
    _api_menyala = false;
    _ada_orang = false;
    _jarak_cm = 0;
  }

  // ============= PEMBACAAN SENSOR =============

  // Baca sensor flame (digital) — return true jika api terdeteksi
  bool baca_flame() {
    // Flame sensor DO: LOW = api terdeteksi, HIGH = tidak ada api
    int val = digitalRead(PIN_FLAME_DO);

    // Debounce sederhana
    static int last_val = HIGH;
    static unsigned long last_change = 0;

    if (val != last_val) {
      last_change = millis();
      last_val = val;
    }

    if (millis() - last_change >= FLAME_DEBOUNCE_MS) {
      _api_menyala = (val == LOW);  // LOW = ada api
    }

    if (DEBUG_ENABLED) {
      Serial.print("[SENSOR] Flame: ");
      Serial.print(_api_menyala ? "MENYALA" : "PADAM");
      Serial.print(" (raw=");
      Serial.print(val);
      Serial.println(")");
    }

    return _api_menyala;
  }

  // Baca sensor ultrasonik HC-SR04 — return jarak dalam cm
  float baca_ultrasonik() {
    digitalWrite(PIN_TRIG, LOW);
    delayMicroseconds(2);
    digitalWrite(PIN_TRIG, HIGH);
    delayMicroseconds(10);
    digitalWrite(PIN_TRIG, LOW);

    long duration = pulseIn(PIN_ECHO, HIGH, 30000); // 30ms timeout (~5m)
    if (duration == 0) {
      // Timeout — sensor mungkin tidak terhubung atau di luar jangkauan
      _jarak_cm = 400; // anggap jauh
    } else {
      _jarak_cm = duration * 0.034 / 2.0;
    }

    _ada_orang = (_jarak_cm < JARAK_ORANG_CM);

    if (DEBUG_ENABLED) {
      Serial.print("[SENSOR] Ultrasonik: ");
      Serial.print(_jarak_cm, 1);
      Serial.print(" cm — Orang: ");
      Serial.println(_ada_orang ? "ADA" : "TIDAK ADA");
    }

    return _jarak_cm;
  }

  // Baca semua sensor (dipanggil dari loop)
  void baca_semua_sensor() {
    unsigned long now = millis();
    if (now - _last_sensor_read >= SENSOR_READ_INTERVAL_MS) {
      _last_sensor_read = now;
      baca_flame();
      baca_ultrasonik();
    }
  }

  // ============= STATE MACHINE =============

  // Jalankan logika monitoring — return true jika ada state change ke BAHAYA
  // Callback dipanggil saat masuk state BAHAYA (untuk trigger alert)
  bool jalankan(void (*on_bahaya)(), void (*on_aman)()) {
    unsigned long now = millis();
    SystemState prev_state = _current_state;

    switch (_current_state) {

      case IDLE:
        if (_api_menyala) {
          if (_ada_orang) {
            _current_state = MENYALA_NORMAL;
            if (DEBUG_ENABLED) Serial.println("[STATE] IDLE -> MENYALA_NORMAL");
          } else {
            // Edge case: api menyala tapi tidak ada orang dari awal
            _current_state = MENYALA_WASPADA;
            _timer_waspada_start = now;
            _alert_sent = false;
            if (DEBUG_ENABLED) Serial.println("[STATE] IDLE -> MENYALA_WASPADA (edge)");
          }
        }
        break;

      case MENYALA_NORMAL:
        if (!_api_menyala) {
          _current_state = IDLE;
          _timer_waspada_start = 0;
          _alert_sent = false;
          if (DEBUG_ENABLED) Serial.println("[STATE] MENYALA_NORMAL -> IDLE (api padam)");
        } else if (!_ada_orang) {
          _current_state = MENYALA_WASPADA;
          _timer_waspada_start = now;
          _alert_sent = false;
          if (DEBUG_ENABLED) Serial.println("[STATE] MENYALA_NORMAL -> MENYALA_WASPADA");
        }
        break;

      case MENYALA_WASPADA:
        if (!_api_menyala) {
          _current_state = IDLE;
          _timer_waspada_start = 0;
          _alert_sent = false;
          if (DEBUG_ENABLED) Serial.println("[STATE] MENYALA_WASPADA -> IDLE (api padam)");
        } else if (_ada_orang) {
          _current_state = MENYALA_NORMAL;
          _timer_waspada_start = 0;
          _alert_sent = false;
          if (DEBUG_ENABLED) Serial.println("[STATE] MENYALA_WASPADA -> MENYALA_NORMAL (orang kembali)");
        } else if (!_ada_orang && (now - _timer_waspada_start >= WASPADA_TIMEOUT_MS)) {
          _current_state = MENYALA_BAHAYA;
          if (DEBUG_ENABLED) Serial.println("[STATE] MENYALA_WASPADA -> MENYALA_BAHAYA (timeout)");
          on_bahaya();  // Trigger callback alert
          _last_alert_time = now;
          _alert_sent = true;
        }
        break;

      case MENYALA_BAHAYA:
        if (!_api_menyala) {
          _current_state = IDLE;
          _timer_waspada_start = 0;
          _alert_sent = false;
          if (DEBUG_ENABLED) Serial.println("[STATE] MENYALA_BAHAYA -> IDLE (api padam)");
          on_aman();  // Notifikasi aman
        } else if (_ada_orang) {
          _current_state = MENYALA_NORMAL;
          _timer_waspada_start = 0;
          _alert_sent = false;
          if (DEBUG_ENABLED) Serial.println("[STATE] MENYALA_BAHAYA -> MENYALA_NORMAL (orang kembali)");
          on_aman();  // Notifikasi aman
        } else if (!_ada_orang && (now - _last_alert_time >= ALERT_REPEAT_INTERVAL_MS)) {
          // Kirim ulang alert setiap 5 menit
          on_bahaya();
          _last_alert_time = now;
          if (DEBUG_ENABLED) Serial.println("[ALERT] Mengirim ulang peringatan bahaya");
        }
        break;
    }

    return (prev_state != _current_state);
  }

  // ============= GETTER =============

  SystemState get_state() {
    return _current_state;
  }

  String get_state_string() {
    switch (_current_state) {
      case IDLE:            return "IDLE (Kompor Padam)";
      case MENYALA_NORMAL:  return "NORMAL (Kompor Menyala + Diawasi)";
      case MENYALA_WASPADA: return "WASPADA (Kompor Menyala - Tanpa Pengawasan)";
      case MENYALA_BAHAYA:  return "BAHAYA! (Kompor Menyala Tanpa Pengawasan > 10 menit)";
      default:              return "UNKNOWN";
    }
  }

  bool is_api_menyala() {
    return _api_menyala;
  }

  bool is_ada_orang() {
    return _ada_orang;
  }

  float get_jarak_cm() {
    return _jarak_cm;
  }

  unsigned long get_durasi_tanpa_pengawasan() {
    if (_current_state == MENYALA_WASPADA || _current_state == MENYALA_BAHAYA) {
      return millis() - _timer_waspada_start;
    }
    return 0;
  }

  String get_durasi_string() {
    unsigned long durasi = get_durasi_tanpa_pengawasan();
    if (durasi == 0) return "0 detik";

    unsigned long detik = durasi / 1000;
    unsigned long menit = detik / 60;
    detik = detik % 60;

    String result = "";
    if (menit > 0) {
      result += String(menit) + " menit ";
    }
    result += String(detik) + " detik";
    return result;
  }

  // Bangun string status lengkap
  String get_status_report() {
    String report = "📊 *LAPORAN STATUS DAPUR*\n\n";
    report += "🔥 *Kompor:* ";
    report += _api_menyala ? "MENYALA\n" : "PADAM\n";
    report += "👤 *Orang Terdeteksi:* ";
    report += _ada_orang ? "ADA\n" : "TIDAK ADA\n";
    if (_current_state == MENYALA_WASPADA || _current_state == MENYALA_BAHAYA) {
      report += "⏱️ *Durasi Tanpa Pengawasan:* ";
      report += get_durasi_string();
      report += "\n";
    }
    report += "📊 *State:* ";
    report += get_state_string();
    return report;
  }
};

// Instance global
LogikaMonitoring monitor;

#endif // LOGIKAMONITORING_H