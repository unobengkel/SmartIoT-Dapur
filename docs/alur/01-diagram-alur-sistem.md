# Diagram Alur Sistem — Smart IoT Pemantauan Dapur

## 1. Flowchart Utama Sistem

```
┌─────────────────────────────────────────────┐
│                  START                       │
│           (Power ON / Reset)                 │
└──────────────────┬──────────────────────────┘
                   ▼
┌─────────────────────────────────────────────┐
│           setup()                           │
│  1. Serial.begin(115200)                    │
│  2. WiFi.begin(SSID, PASSWORD)              │
│  3. Tunggu WiFi connected                   │
│  4. Inisialisasi pin sensor                 │
│  5. Inisialisasi memori ring buffer         │
│  6. Kirim "/info" ke Telegram               │
│  7. Load last_update_id dari memori         │
└──────────────────┬──────────────────────────┘
                   ▼
┌─────────────────────────────────────────────┐
│                loop()                        │
└──────────────────┬──────────────────────────┘
                   ▼
         ┌────────────────────┐
         │   Baca Sensor      │
         │   Flame + Ultrasonik│
         └────────┬───────────┘
                  ▼
         ┌────────────────────┐
         │ Logika Monitoring   │
         │ (FSM State Check)   │
         └────────┬───────────┘
                  ▼
    ┌─────────────┴──────────────┐
    ▼                            ▼
┌─────────────┐          ┌──────────────┐
│ State IDLE  │          │ State BAHAYA │
│ atau WASPADA│          │ (Kirim Alert)│
└──────┬──────┘          └──────┬───────┘
       │                        │
       └────────┬───────────────┘
                ▼
       ┌────────────────┐
       │ Cek Telegram    │
       │ getUpdates      │
       └───────┬────────┘
               ▼
    ┌──────────┴──────────┐
    │ Ada Pesan Baru?      │
    └──────────┬───────────┘
       ┌───────┴────────┐
       ▼ YES            ▼ NO
┌──────────────┐   ┌──────────────┐
│ Parse Pesan   │   │ delay(1000)  │
│ Command?      │   │ Kembali ke   │
│ / AI Query?   │   │ loop() awal  │
└──────┬───────┘   └──────────────┘
       ▼
┌──────────────┐
│ Command Lokal │ ──► Proses & kirim response via sendMessage
│ /status, /info│
│ /bantuan      │
└──────┬───────┘
       ▼
┌──────────────┐
│ AI Query      │ ──► Kirim ke DeepSeek API ──► Terima response
│ (teks bebas)  │                                  │
└──────────────┘                                   ▼
                                            ┌──────────────┐
                                            │ Kirim response│
                                            │ via sendMessage│
                                            └──────────────┘
                                                   │
                                                   ▼
                                            ┌──────────────┐
                                            │ Simpan ke     │
                                            │ Memori (ring) │
                                            └──────────────┘
```

---

## 2. Alur Komunikasi Komponen

```
  ┌─────────┐     ┌──────────────┐     ┌──────────────┐     ┌───────────┐
  │ Sensors │     │ Wemos ESP8266 │     │ Telegram API │     │ DeepSeek  │
  │(Flame + │     │  (Main Board) │     │   (Bot)      │     │   API     │
  │ HC-SR04)│     │              │     │              │     │           │
  └────┬────┘     └──────┬───────┘     └──────┬───────┘     └─────┬─────┘
       │                 │                    │                    │
       │  Data sensor    │                    │                    │
       │  (digital/analog│                    │                    │
       │────────►│       │                    │                    │
       │                 │                    │                    │
       │                 │  Loop: State Check │                    │
       │                 │────────┐           │                    │
       │                 │        │           │                    │
       │                 │◄───────┘           │                    │
       │                 │                    │                    │
       │                 │  Jika BAHAYA:      │                    │
       │                 │  sendMessage()     │                    │
       │                 │───────────────────►│                    │
       │                 │                    │                    │
       │                 │  getUpdates()      │                    │
       │                 │───────────────────►│                    │
       │                 │◄───────────────────│                    │
       │                 │                    │                    │
       │                 │  Jika AI Query:    │                    │
       │                 │  POST /chat/completions                │
       │                 │───────────────────────────────────────►│
       │                 │◄───────────────────────────────────────│
       │                 │                    │                    │
       │                 │  sendMessage()     │                    │
       │                 │  (AI response)     │                    │
       │                 │───────────────────►│                    │
       │                 │                    │                    │
```

---

## 3. Timing Diagram Monitoring

```
Time:  0s        5s       10s       15s       20s       25s       30s
       │         │         │         │         │         │         │
Sensor ┼─────────┼─────────┼─────────┼─────────┼─────────┼─────────┤
       │  Baca   │         │  Baca   │         │  Baca   │         │
       │ sensor  │         │ sensor  │         │ sensor  │         │
       │  (tiap 5 detik)   │         │         │         │         │
       │         │         │         │         │         │         │
State  ├─ IDLE ──┤─ IDLE ──┤─ WASPADA─┤─ WASPADA─┤─ BAHAYA─┤─ BAHAYA┤
       │         │         │  (orang │         │  (>10m) │        │
       │         │         │  pergi) │         │         │         │
       │         │         │         │         │         │         │
Alert  │         │         │         │         ├─ Kirim ─┤─────────┤
       │         │         │         │         │  Alert! │         │
       │         │         │         │         │         │         │
Tele   ┼─────────┼─────────┼─────────┼─────────┼─────────┼─────────┤
       │         getUpdates (setiap 2 detik)   │         │         │
```

---

## 4. Detail loop() Execution Flow

```
loop()
  │
  ├── 1. sensor_read_flame()        → bool api_menyala
  ├── 2. sensor_read_ultrasonic()   → float jarak_cm
  │
  ├── 3. logika_monitoring()        → State system saat ini
  │      │
  │      ├── IDLE                   (api mati)
  │      ├── MENYALA_NORMAL         (api menyala + ada orang)
  │      ├── MENYALA_WASPADA        (api menyala + tanpa orang + < 10 menit)
  │      └── MENYALA_BAHAYA         (api menyala + tanpa orang + ≥ 10 menit)
  │
  ├── 4. IF state == MENYALA_BAHAYA → kirim_alert_telegram()
  │      │
  │      └── delay(30000)           // tunggu 30 detik sebelum kirim ulang alert
  │
  ├── 5. cek_telegram()             → Cek pesan dari getUpdates
  │      │
  │      ├── IF ada pesan baru:
  │      │   ├── IF pesan.startswith("/"):
  │      │   │   ├── "/status"  → kirim_status()
  │      │   │   ├── "/info"    → kirim_info()
  │      │   │   └── "/bantuan" → kirim_bantuan()
  │      │   │
  │      │   └── ELSE (AI Query):
  │      │       ├── ambil_memori() → riwayat percakapan
  │      │       ├── kirim_ke_deepseek()
  │      │       ├── terima_response_ai()
  │      │       ├── kirim_response_telegram()
  │      │       └── simpan_memori()
  │      │
  │      └── IF tidak ada pesan baru → lanjut
  │
  └── 6. delay(2000)               // jeda 2 detik sebelum loop berikutnya
```

---

## 5. Data Flow untuk AI Query

```
Pengguna Telegram
       │
       │  "apakah kompor aman?"
       ▼
Telegram Bot ──► ESP8266 (getUpdates)
                       │
                       ▼
              Proses pesan:
              1. Ambil data sensor terbaru
              2. Ambil 3 riwayat percakapan dari memori
              3. Bentuk system prompt
              │
              ▼
         Konstruksi payload JSON:
         {
           "model": "deepseek-chat",
           "messages": [
             { "role": "system", "content": "[PROMPT_SISTEM]" },
             { "role": "user", "content": "[PERTANYAAN_USER + DATA_SENSOR]" }
           ],
           "temperature": 0.7,
           "max_tokens": 256
         }
              │
              ▼
         POST ke DeepSeek API
              │
              ▼
         Response AI:
         { "choices": [ { "message": { "content": "..." } } ] }
              │
              ▼
         Extract "content" field
              │
              ▼
         sendMessage() ke Telegram
              │
              ▼
         Simpan ke ring buffer memori
```

---

## 6. State Machine Monitoring Detail

```
                        ┌────────────┐
                        │   START    │
                        └─────┬──────┘
                              │
                              ▼
                     ┌─────────────────┐
                     │      IDLE       │ ◄──────────────────────────────┐
                     │  (Kompor Padam) │                                │
                     └────────┬────────┘                                │
                              │ Api menyala                              │
                              ▼                                         │
                ┌──────────────────────────┐                            │
                │   MENYALA_NORMAL         │                            │
                │  (Kompor Menyala +       │                            │
                │   Ada Orang)             │                            │
                └──────────┬───────────────┘                            │
                           │ Orang pergi                                 │
                           ▼                                            │
                ┌──────────────────────────┐                            │
                │   MENYALA_WASPADA        │──── Orang kembali ─────────┘
                │  (Kompor Menyala +       │
                │   Tanpa Orang +          │
                │   Timer < 10 menit)      │
                └──────────┬───────────────┘
                           │ Timer >= 10 menit
                           ▼
                ┌──────────────────────────┐
                │   MENYALA_BAHAYA         │──── Orang kembali ─────────┐
                │  (Kompor Menyala +       │                           │
                │   Tanpa Orang +          │                           │
                │   Timer >= 10 menit)     │                           │
                └──────────┬───────────────┘                           │
                           │ Kirim Alert +                              │
                           │ Kirim ulang tiap 5 menit                   │
                           ▼                                            │
                     (Loop Alert) ──────────────────────────────────────┘
```

---

## 7. Siklus Memori Percakapan

```
Ring Buffer (5 slot):
┌───────┬───────┬───────┬───────┬───────┐
│ idx 0 │ idx 1 │ idx 2 │ idx 3 │ idx 4 │
│ (old) │       │       │       │ (new) │
└───────┴───────┴───────┴───────┴───────┘
    ↑                               ↑
  HEAD                            TAIL
 (overwrite                       (tambah
  oldest)                         baru)

Setiap kali AI query:
1. Ambil semua slot yang berisi (role, content)
2. Kirim sebagai message history ke DeepSeek
3. Setelah response diterima, tambahkan ke buffer (overwrite oldest jika penuh)