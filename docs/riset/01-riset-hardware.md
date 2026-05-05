# Riset Hardware — Smart IoT Pemantauan Dapur

## 1. Wemos ESP8266 (Board Utama)

| Parameter | Spesifikasi |
|---|---|
| **Chip** | ESP8266EX (Tensilica L106 32-bit) |
| **Clock** | 80 MHz (dapat 160 MHz) |
| **RAM** | ~80 KB user-available (dari 160 KB total) |
| **Flash** | 4 MB |
| **WiFi** | 802.11 b/g/n (2.4 GHz), station & soft-AP |
| **GPIO** | 11 pin digital, 1 pin analog (ADC 10-bit, 0–3.3V) |
| **Tegangan Kerja** | 5V via USB atau 3.3V via pin |
| **Interface** | UART, I2C, SPI, PWM |

### Pin yang Digunakan
| Pin Wemos | Fungsi | Komponen |
|---|---|---|
| **D1 (GPIO5)** | Digital Input | Sensor Flame DO (digital output) |
| **A0** | Analog Input | Sensor Flame AO (analog output, opsional) |
| **D2 (GPIO4)** | Digital Output | Trigger HC-SR04 |
| **D3 (GPIO0)** | Digital Input | Echo HC-SR04 |
| **D4 (GPIO2)** | Built-in LED | Indikator status sistem |

---

## 2. Sensor Flame / API (KY-026 atau sejenis)

| Parameter | Spesifikasi |
|---|---|
| **Tipe** | Modul sensor api inframerah |
| **Deteksi** | Panjang gelombang 760 nm – 1100 nm |
| **Sudut Deteksi** | ~60° |
| **Jarak Deteksi** | 20 cm – 100 cm (tergantung besar api) |
| **Output** | DO (digital 0/1, threshold diatur potensiometer) + AO (analog 0–3.3V) |
| **Tegangan** | 3.3V – 5V |
| **Interface** | 4 pin: VCC, GND, DO, AO |

### Wiring ke Wemos
- **VCC → 3.3V**
- **GND → GND**
- **DO → D1 (GPIO5)**
- **AO → A0** (opsional, untuk threshold kustom via kode)

### Logika Pembacaan
| DO Value | Status |
|---|---|
| LOW (0) | Api terdeteksi |
| HIGH (1) | Tidak ada api |

---

## 3. Sensor Ultrasonik HC-SR04

| Parameter | Spesifikasi |
|---|---|
| **Tipe** | Ultrasonik ranging module |
| **Frekuensi** | 40 kHz |
| **Jarak** | 2 cm – 400 cm |
| **Akurasi** | ±3 mm |
| **Tegangan** | 5V (trigger minimum 3.3V → kompatibel dengan ESP8266) |
| **Arus** | 15 mA (operasi) |

### Wiring ke Wemos (3.3V Logic)
> **Peringatan**: HC-SR04 bekerja pada 5V, namun trigger pin ESP8266 3.3V masih mampu mentrigger. Echo pin menghasilkan 5V → **wajib pakai voltage divider** (R1=1kΩ, R2=2kΩ) ke GPIO0.

- **VCC → 5V (VU pin Wemos)**
- **GND → GND**
- **Trig → D2 (GPIO4)**
- **Echo → voltage divider → D3 (GPIO0)**

### Logika Pengukuran
```cpp
digitalWrite(TRIG_PIN, LOW);
delayMicroseconds(2);
digitalWrite(TRIG_PIN, HIGH);
delayMicroseconds(10);
digitalWrite(TRIG_PIN, LOW);
duration = pulseIn(ECHO_PIN, HIGH);
distance = duration * 0.034 / 2; // dalam cm
```

### Threshold Keberadaan Orang
- Jika jarak **< 100 cm** → ada orang di depan kompor
- Jika jarak **≥ 100 cm** → tidak ada orang

---

## 4. Wiring Diagram Keseluruhan

```
                    +-------------------+
                    |   Wemos ESP8266  |
                    |                   |
    Sensor Flame    |                   |    HC-SR04
    +--------+      |    D1 (GPIO5) <---+---- DO              +--------+
    |  VCC   |------+    3.3V           |                     |  VCC   |--- VU (5V)
    |  GND   |------+    GND            |                     |  GND   |--- GND
    |  DO    |------+    D1 (GPIO5)     |    D2 (GPIO4) ----->|  Trig  |
    |  AO    |--- A0 (optional)         |    D3 (GPIO0) <-----+--[divider]-- Echo
    +--------+      |                   |                     +--------+
                    |    D4 (GPIO2) ----+--- Built-in LED
                    +-------------------+
```

---

## 5. Power Supply Rekomendasi

- **USB 5V / 1A** melalui port micro-USB Wemos
- Atau **power bank 5V** untuk portabilitas
- Konsumsi total: ~200 mA (ESP8266 + 2 sensor + WiFi aktif)

---

## 6. Pertimbangan Tambahan

1. **Sensor Flame**: Letakkan menghadap kompor dengan jarak 30–50 cm, pastikan tidak terhalang.
2. **Ultrasonik**: Pasang di depan kompor setinggi ~1 meter dari lantai, arahkan ke area tempat orang berdiri.
3. **Ventilasi**: Pastikan asap tidak menghalangi sensor ultrasonik (asap tidak memengaruhi gelombang ultrasonik secara signifikan).
4. **Interferensi WiFi**: Jauhkan ESP8266 dari benda logam besar yang dapat menghalangi sinyal WiFi.