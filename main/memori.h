#ifndef MEMORI_H
#define MEMORI_H

#include <Arduino.h>
#include "setting.h"

// ============================================================
//  MEMORI.H — Ring Buffer untuk Riwayat Percakapan AI
//  Menyimpan maks 5 pasang (role, content) untuk konteks AI
// ============================================================

struct MemoriEntry {
  String role;       // "user" atau "assistant"
  String content;    // isi pesan
  bool active;       // apakah slot ini terisi
};

class Memori {
private:
  MemoriEntry _buffer[MEMORI_MAX_ENTRIES];
  int _head;         // index entry terlama
  int _tail;         // index entry terbaru
  int _count;        // jumlah entry aktif

public:
  Memori() {
    _head = 0;
    _tail = 0;
    _count = 0;
    for (int i = 0; i < MEMORI_MAX_ENTRIES; i++) {
      _buffer[i].active = false;
      _buffer[i].role = "";
      _buffer[i].content = "";
    }
  }

  // Tambahkan entry baru ke buffer
  // Jika penuh, overwrite yang paling lama
  void tambah(String role, String content) {
    if (_count < MEMORI_MAX_ENTRIES) {
      // Buffer belum penuh — tambah di posisi tail
      _buffer[_tail].role = role;
      _buffer[_tail].content = content;
      _buffer[_tail].active = true;
      _tail = (_tail + 1) % MEMORI_MAX_ENTRIES;
      _count++;
      if (DEBUG_ENABLED) {
        Serial.print("[MEMORI] Tambah: ");
        Serial.print(role);
        Serial.print(" (count=");
        Serial.print(_count);
        Serial.println(")");
      }
    } else {
      // Buffer penuh — overwrite yang paling lama (head)
      _buffer[_head].role = role;
      _buffer[_head].content = content;
      // head maju, tail juga maju
      _head = (_head + 1) % MEMORI_MAX_ENTRIES;
      _tail = (_tail + 1) % MEMORI_MAX_ENTRIES;
      if (DEBUG_ENABLED) {
        Serial.print("[MEMORI] Overwrite entry lama (count=");
        Serial.print(_count);
        Serial.println(")");
      }
    }
  }

  // Ambil semua entry dalam urutan kronologis
  // Disalin ke array output (maks MEMORI_MAX_ENTRIES)
  // Return: jumlah entry yang berhasil disalin
  int ambil_semua(String roles[], String contents[], int max_out) {
    int copied = 0;
    int idx = _head;
    for (int i = 0; i < _count && i < max_out; i++) {
      if (_buffer[idx].active) {
        roles[copied] = _buffer[idx].role;
        contents[copied] = _buffer[idx].content;
        copied++;
      }
      idx = (idx + 1) % MEMORI_MAX_ENTRIES;
    }
    return copied;
  }

  // Konversi seluruh memori ke JSON string messages array
  // Format: [{"role":"user","content":"..."},{"role":"assistant","content":"..."}]
  String ke_json() {
    String json = "[";
    int idx = _head;
    bool first = true;
    for (int i = 0; i < _count; i++) {
      if (_buffer[idx].active) {
        if (!first) json += ",";
        json += "{\"role\":\"";
        json += _buffer[idx].role;
        json += "\",\"content\":\"";
        json += escape_json(_buffer[idx].content);
        json += "\"}";
        first = false;
      }
      idx = (idx + 1) % MEMORI_MAX_ENTRIES;
    }
    json += "]";
    return json;
  }

  // Escape karakter khusus untuk JSON string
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

  // Reset seluruh memori
  void reset() {
    _head = 0;
    _tail = 0;
    _count = 0;
    for (int i = 0; i < MEMORI_MAX_ENTRIES; i++) {
      _buffer[i].active = false;
      _buffer[i].role = "";
      _buffer[i].content = "";
    }
    if (DEBUG_ENABLED) {
      Serial.println("[MEMORI] Reset — semua entry dihapus");
    }
  }

  // Getter
  int get_count() {
    return _count;
  }

  bool is_full() {
    return _count >= MEMORI_MAX_ENTRIES;
  }

  bool is_empty() {
    return _count == 0;
  }
};

// Instance global
Memori memori;

#endif // MEMORI_H