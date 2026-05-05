# State Machine Monitoring — Smart IoT Pemantauan Dapur

## 1. Definisi State (Kondisi Sistem)

Sistem memiliki **4 state** utama yang menggambarkan kondisi keamanan dapur:

| State | Kode | Deskripsi | Trigger |
|---|---|---|---|
| **IDLE** | `0` | Kompor padam, tidak ada bahaya | Flame sensor: LOW (tidak ada api) |
| **MENYALA_NORMAL** | `1` | Kompor menyala dan ada orang mengawasi | Flame: HIGH + Ultrasonik: jarak < 100 cm |
| **MENYALA_WASPADA** | `2` | Kompor menyala tanpa pengawasan, timer berjalan | Flame: HIGH + Ultrasonik: jarak ≥ 100 cm + timer < 10 menit |
| **MENYALA_BAHAYA** | `3` | Kompor menyala tanpa pengawasan dalam waktu lama | Flame: HIGH + Ultrasonik: jarak ≥ 100 cm + timer ≥ 10 menit |

---

## 2. State Transition Table

| State Saat Ini | Event | State Berikutnya | Aksi |
|---|---|---|---|
| IDLE | Api terdeteksi (Flame HIGH) | MENYALA_NORMAL | Reset timer, set `api_menyala = true` |
| IDLE | Tidak ada api (Flame LOW) | IDLE | Tidak ada aksi |
| MENYALA_NORMAL | Orang pergi (Jarak ≥ 100 cm) | MENYALA_WASPADA | Mulai timer waspada |
| MENYALA_NORMAL | Api padam (Flame LOW) | IDLE | Reset timer, kirim info: "Kompor padam" |
| MENYALA_WASPADA | Orang kembali (Jarak < 100 cm) | MENYALA_NORMAL | Reset timer |
| MENYALA_WASPADA | Timer ≥ 10 menit | MENYALA_BAHAYA | Kirim alert bahaya |
| MENYALA_WASPADA | Api padam (Flame LOW) | IDLE | Reset timer |
| MENYALA_BAHAYA | Orang kembali (Jarak < 100 cm) | MENYALA_NORMAL | Reset timer, kirim info: "Orang kembali" |
| MENYALA_BAHAYA | Api padam (Flame LOW) | IDLE | Reset timer, kirim info: "Kompor padam" |

---

## 3. Pseudocode State Machine

```cpp
enum SystemState {
  IDLE = 0,
  MENYALA_NORMAL = 1,
  MENYALA_WASPADA = 2,
  MENYALA_BAHAYA = 3
};

SystemState current_state = IDLE;
unsigned long timer_waspada_start = 0;
unsigned long last_alert_time = 0;
bool alert_sent = false;

void logika_monitoring(bool api_menyala, bool ada_orang) {
  unsigned long now = millis();

  switch (current_state) {

    case IDLE:
      if (api_menyala) {
        if (ada_orang) {
          current_state = MENYALA_NORMAL;
          Serial.println("[STATE] IDLE -> MENYALA_NORMAL");
        } else {
          // Api menyala tapi tidak ada orang dari awal (edge case)
          current_state = MENYALA_WASPADA;
          timer_waspada_start = now;
          alert_sent = false;
          Serial.println("[STATE] IDLE -> MENYALA_WASPADA (edge)");
        }
      }
      break;

    case MENYALA_NORMAL:
      if (!api_menyala) {
        current_state = IDLE;
        timer_waspada_start = 0;
        alert_sent = false;
        Serial.println("[STATE] MENYALA_NORMAL -> IDLE (api padam)");
      } else if (!ada_orang) {
        current_state = MENYALA_WASPADA;
        timer_waspada_start = now;
        alert_sent = false;
        Serial.println("[STATE] MENYALA_NORMAL -> MENYALA_WASPADA");
      }
      break;

    case MENYALA_WASPADA:
      if (!api_menyala) {
        current_state = IDLE;
        timer_waspada_start = 0;
        alert_sent = false;
        Serial.println("[STATE] MENYALA_WASPADA -> IDLE (api padam)");
      } else if (ada_orang) {
        current_state = MENYALA_NORMAL;
        timer_waspada_start = 0;
        alert_sent = false;
        Serial.println("[STATE] MENYALA_WASPADA -> MENYALA_NORMAL (orang kembali)");
      } else if (!ada_orang && (now - timer_waspada_start >= WASPADA_TIMEOUT)) {
        current_state = MENYALA_BAHAYA;
        Serial.println("[STATE] MENYALA_WASPADA -> MENYALA_BAHAYA (timeout)");
        // Kirim alert pertama
        kirim_alert_bahaya();
        last_alert_time = now;
        alert_sent = true;
      }
      break;

    case MENYALA_BAHAYA:
      if (!api_menyala) {
        current_state = IDLE;
        timer_waspada_start = 0;
        alert_sent = false;
        Serial.println("[STATE] MENYALA_BAHAYA -> IDLE (api padam)");
      } else if (ada_orang) {
        current_state = MENYALA_NORMAL;
        timer_waspada_start = 0;
        alert_sent = false;
        Serial.println("[STATE] MENYALA_BAHAYA -> MENYALA_NORMAL (orang kembali)");
      } else if (!ada_orang && (now - last_alert_time >= ALERT_REPEAT_INTERVAL)) {
        // Kirim alert berulang setiap 5 menit
        kirim_alert_bahaya();
        last_alert_time = now;
        Serial.println("[ALERT] Mengirim ulang peringatan bahaya");
      }
      break;
  }
}
```

---

## 4. Definisi Timer & Threshold

| Parameter | Value | Keterangan |
|---|---|---|
| `WASPADA_TIMEOUT` | `600000` ms (10 menit) | Waktu tanpa pengawasan sebelum state BAHAYA |
| `ALERT_REPEAT_INTERVAL` | `300000` ms (5 menit) | Interval pengiriman ulang alert saat BAHAYA |
| `JARAK_ORANG_THRESHOLD` | `100` cm | Jarak maksimal untuk mendeteksi kehadiran orang |
| `SENSOR_READ_INTERVAL` | `2000` ms | Interval pembacaan sensor |
| `TELEGRAM_POLL_INTERVAL` | `2000` ms | Interval pengecekan pesan Telegram |
| `FLAME_DEBOUNCE` | `500` ms | Debounce sensor flame (hindari false trigger) |

---

## 5. Logika Alert Berulang (State BAHAYA)

```
┌──────────────────────────────────────────────────┐
│              Masuk State MENYALA_BAHAYA           │
└──────────────────────┬───────────────────────────┘
                       ▼
          ┌────────────────────────┐
          │  Kirim Alert Pertama    │
          │  (via Telegram)         │
          │  - "⚠️ BAHAYA!"         │
          │  - Status sensor        │
          │  - Durasi tanpa orang    │
          └────────────┬───────────┘
                       ▼
          ┌────────────────────────┐
          │  last_alert_time = now  │
          │  alert_count = 1        │
          └────────────┬───────────┘
                       ▼
          ┌────────────────────────────────────┐
          │  LOOP: Setiap 5 menit (selama masih │
          │  MENYALA_BAHAYA)                    │
          │                                     │
          │  IF now - last_alert_time >= 5 menit │
          │     Kirim alert ulang               │
          │     last_alert_time = now           │
          │     alert_count++                   │
          └────────────────────────────────────┘
```

---

## 6. Pemulihan dari State BAHAYA

```
State BAHAYA
     │
     ├── Event: Orang kembali (jarak < 100 cm)
     │   └──► Transition ke MENYALA_NORMAL
     │        Kirim notifikasi: "✅ Orang terdeteksi kembali. Pengawasan dilanjutkan."
     │
     └── Event: Api padam (Flame LOW)
         └──► Transition ke IDLE
              Kirim notifikasi: "✅ Kompor padam. Sistem aman."
```

---

## 7. Diagram Waktu (Timeline State)

```
Waktu (detik):  0    120   240   360   480   600   720   840   960
                │     │     │     │     │     │     │     │     │
Flame:          ├── HIGH ────────────────────────────────────┤
                │     │     │     │     │     │     │     │     │
Ultrasonik:     ├── DEKAT ──┤── JAUH ────────────────────────────┤
                │     │     │     │     │     │     │     │     │
State:          ├ NORMAL ──┤──── WASPADA ────┤────── BAHAYA ─────┤
                │     │     │     │     │     │     │     │     │
Timer:          │     │  Start  │     │     │  10 menit│     │
                │     │  Timer  │     │     │  Tercapai│     │
                │     │     │     │     │     │     │     │     │
Alert:          │     │     │     │     │     ├ Alert!├──Re-alert─┤
                │     │     │     │     │     │     │  (5m) │     │
```

---

## 8. Integrasi dengan Telegram Alert

### Format Pesan Alert State BAHAYA
```
⚠️ PERINGATAN BAHAYA - Smart IoT Dapur ⚠️

🔥 Status Kompor: MENYALA
👤 Orang Terdeteksi: TIDAK ADA
⏱️ Durasi Tanpa Pengawasan: 10 menit
📊 Tingkat Bahaya: TINGGI

Harap segera kembali ke dapur!
```

### Format Pesan Pemulihan
```
✅ STATUS AMAN - Smart IoT Dapur

🔥 Status Kompor: MENYALA
👤 Orang Terdeteksi: ADA
⏱️ Pengawasan: Dilanjutkan

Terima kasih telah kembali.
```

---

## 9. State Diagram (Mermaid)

```mermaid
stateDiagram-v2
    [*] --> IDLE
    IDLE --> MENYALA_NORMAL : Api menyala & ada orang
    IDLE --> MENYALA_WASPADA : Api menyala & tidak ada orang (edge case)
    MENYALA_NORMAL --> MENYALA_WASPADA : Orang pergi
    MENYALA_NORMAL --> IDLE : Api padam
    MENYALA_WASPADA --> MENYALA_NORMAL : Orang kembali
    MENYALA_WASPADA --> IDLE : Api padam
    MENYALA_WASPADA --> MENYALA_BAHAYA : Timer >= 10 menit
    MENYALA_BAHAYA --> MENYALA_NORMAL : Orang kembali
    MENYALA_BAHAYA --> IDLE : Api padam
    MENYALA_BAHAYA --> MENYALA_BAHAYA : Re-alert tiap 5 menit