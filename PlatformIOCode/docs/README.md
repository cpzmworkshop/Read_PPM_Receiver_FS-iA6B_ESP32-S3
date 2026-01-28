# PPM Reading Standalone - ESP32-S3

Dokumentasi untuk pembacaan sinyal PPM (Pulse Position Modulation) dari receiver RC menggunakan ESP32-S3.

## Deskripsi

Kode ini merupakan ekstraksi dari `main.cpp` untuk membaca sinyal PPM dari receiver RC (FS-iA6B). Dapat digunakan secara standalone untuk testing atau sebagai referensi untuk integrasi ke proyek lain.

## Hardware yang Digunakan

| Komponen | Keterangan |
|----------|------------|
| ESP32-S3 | Microcontroller utama |
| FS-iA6B | Receiver RC dengan output PPM (8 channel) |

## Wiring Diagram

```
FS-iA6B Receiver          ESP32-S3
┌─────────────┐          ┌──────────┐
│   PPM Out   │──────────│  GPIO 4  │
│     GND     │──────────│   GND    │
│     VCC     │          │          │
└─────────────┘          └──────────┘
```

## Konfigurasi PPM

| Parameter | Nilai | Keterangan |
|-----------|-------|------------|
| `PPM_PIN` | GPIO 4 | Pin input PPM |
| `CHANNEL_COUNT` | 8 | Jumlah channel FS-iA6B |
| `PPM_SYNC_THRESHOLD` | 2500 µs | Threshold untuk sync pulse |
| `PPM_MIN_CHANNEL_VALUE` | 600 µs | Nilai minimum channel |
| `PPM_MAX_CHANNEL_VALUE` | 1600 µs | Nilai maksimum channel |
| Output Range | 1000-2000 µs | Range setelah mapping |

## Format Sinyal PPM

```
         SYNC        CH1      CH2      CH3      CH4      ...
    ______|‾‾‾‾‾|____|‾‾|____|‾‾|____|‾‾|____|‾‾|____
          >2500µs   600-1600µs each
```

- **Sync Pulse**: Pulse HIGH > 2500µs menandai awal frame baru
- **Channel Pulse**: Pulse HIGH 600-1600µs adalah nilai masing-masing channel

## Cara Kerja

### 1. Interrupt Handler

```cpp
void IRAM_ATTR ppm_interrupt_handler() {
    // Dipanggil setiap ada perubahan level (CHANGE interrupt)
    // - Rising edge: simpan waktu
    // - Falling edge: hitung pulse width
}
```

### 2. Proses Pembacaan

1. Interrupt handler mendeteksi rising dan falling edge pada pin PPM
2. Pada falling edge, pulse width dihitung dari selisih waktu
3. Jika pulse width > 2500µs → sync pulse (reset ke channel 0)
4. Jika pulse width < 2500µs → simpan sebagai nilai channel

### 3. Mapping Nilai

```cpp
// Raw: 600-1600 µs (FS-iA6B output)
// Mapped: 1000-2000 µs (standard servo range)
ppm_mapped[i] = map(ppm_values[i], 600, 1600, 1000, 2000);
```

## Channel Assignment

| Channel | Fungsi | Kontrol RC |
|---------|--------|------------|
| CH1 | Rudder | Tuas kanan (kanan-kiri) |
| CH2 | - | Tidak digunakan |
| CH3 | Propeller Speed | Tuas kiri (atas-bawah) |
| CH4 | - | Tidak digunakan |
| CH5 | Propeller Direction | Switch A |
| CH6 | Interval Time Mode | Switch B |
| CH7 | - | Tidak digunakan |
| CH8 | - | Tidak digunakan |

## Mode Interval Time

| Kondisi | Interval | Update Rate |
|---------|----------|-------------|
| CH6 >= 1750 | 10 ms | 100 Hz (High Speed) |
| CH6 < 1750 | 100 ms | 10 Hz (Normal) |

## Struktur Data

### ControlInput

```cpp
struct ControlInput {
    uint16_t rudder;           // CH1: 1000-2000 µs
    uint16_t propSpeed;        // CH3: 1000-2000 µs
    uint16_t propDirection;    // CH5: 1000-2000 µs
    uint16_t intervaltime_mode; // CH6: 1000-2000 µs
};
```

### Variabel PPM

| Variabel | Tipe | Keterangan |
|----------|------|------------|
| `ppm_values[]` | `volatile uint16_t[8]` | Nilai raw (600-1600 µs) |
| `ppm_mapped[]` | `volatile uint16_t[8]` | Nilai mapped (1000-2000 µs) |
| `current_channel` | `volatile uint8_t` | Channel yang sedang diproses |
| `rising_time` | `volatile uint32_t` | Timestamp rising edge |

## Fungsi Utilitas

### getPPMRaw()
```cpp
uint16_t getPPMRaw(uint8_t channel);
// Mendapatkan nilai PPM raw (600-1600 µs)
// Parameter: channel (0-7)
// Return: nilai raw, atau 0 jika channel invalid
```

### getPPMMapped()
```cpp
uint16_t getPPMMapped(uint8_t channel);
// Mendapatkan nilai PPM mapped (1000-2000 µs)
// Parameter: channel (0-7)
// Return: nilai mapped, atau 0 jika channel invalid
```

### isPPMValid()
```cpp
bool isPPMValid();
// Mengecek apakah sinyal PPM valid
// Return: true jika ada sinyal, false jika tidak
```

### getLastPPMUpdate()
```cpp
uint32_t getLastPPMUpdate();
// Mendapatkan timestamp terakhir update PPM
// Return: timestamp dalam microseconds
```

## Output Serial Monitor

```
========================================
PPM Reader Standalone
ESP32-S3 - FS-iA6B Receiver
========================================
PPM Pin: GPIO 4
Channel Count: 8
PPM Sync Threshold: 2500 us
PPM Min Value: 600 us
PPM Max Value: 1600 us
Output Range: 1000-2000 us (mapped)
========================================

PPM Reader initialized - Reading FS-iA6B on pin 4

CH1     CH2     CH3     CH4     CH5     CH6     CH7     CH8
1500    1500    1000    1500    1000    1000    1500    1500
1502    1498    1005    1500    1000    1000    1500    1500
...
```

## Penggunaan

### 1. Upload ke ESP32-S3

1. Buka PlatformIO
2. Copy kode `PPM_Reading_Standalone.cpp` ke `src/main.cpp`
3. Upload ke board ESP32-S3

### 2. Koneksi Hardware

1. Sambungkan pin PPM dari FS-iA6B ke GPIO 4 ESP32-S3
2. Sambungkan GND receiver ke GND ESP32-S3
3. Sambungkan VCC receiver ke 5V ESP32-S3

### 3. Monitor Output

1. Buka Serial Monitor (115200 baud)
2. Gerakkan tuas/switch pada remote control
3. Amati perubahan nilai pada serial monitor

## Troubleshooting

| Masalah | Kemungkinan Penyebab | Solusi |
|---------|---------------------|--------|
| Semua nilai 0 | Tidak ada sinyal PPM | Cek koneksi kabel dan binding receiver |
| Nilai tidak berubah | Pin salah | Pastikan PPM terhubung ke GPIO 4 |
| Nilai acak/noise | GND tidak terhubung | Pastikan GND receiver dan ESP32 terhubung |
| Range salah | Receiver berbeda | Sesuaikan `PPM_MIN/MAX_CHANNEL_VALUE` |

## Catatan Penting

1. **IRAM_ATTR**: Interrupt handler harus menggunakan `IRAM_ATTR` agar tersimpan di IRAM untuk akses cepat
2. **volatile**: Semua variabel yang diakses dalam interrupt harus `volatile`
3. **Timing**: Gunakan `micros()` untuk presisi tinggi dalam pengukuran pulse width
4. **Non-blocking**: Pembacaan PPM menggunakan interrupt, tidak memblokir main loop

## Referensi

- [ESP32-S3 Technical Reference Manual](https://www.espressif.com/sites/default/files/documentation/esp32-s3_technical_reference_manual_en.pdf)
- [FlySky FS-iA6B Manual](https://www.flysky-cn.com/ia6b-canshu)
- [PPM Signal Format](https://en.wikipedia.org/wiki/Pulse-position_modulation)

## Author

Chandra P - Ship Model Control System  
Ekstrak dari ESP_Now_Send_AYAW_Ver2026  
Version 1.0 - 2026
