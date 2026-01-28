/**
 * @file PPM_Reading_Standalone.cpp
 * @brief Standalone PPM Reader untuk ESP32-S3 (ekstrak dari main.cpp)
 * 
 * @description
 * Kode ini mengekstrak fungsi pembacaan PPM dari receiver RC (FS-iA6B)
 * untuk digunakan secara standalone atau sebagai referensi.
 * 
 * Hardware yang digunakan:
 * - Receiver RC (FS-iA6B) dengan output PPM
 * - ESP32-S3
 * 
 * PPM Format:
 * - Sync pulse: Pulse panjang (>2500µs) menandai awal frame
 * - Channel pulses: Pulse pendek (600-1600µs) adalah nilai channel
 * - FS-iA6B memiliki 8 channel
 * 
 * @author Chandra P - Ship Model Control System (Ekstrak)
 * @version 1.0
 * @date 2026
 */

 #include <Arduino.h>

 // ============================================================================
 // PPM (Pulse Position Modulation) Configuration
 // ============================================================================
 
 /**
  * @brief Konfigurasi PPM untuk receiver RC (FS-iA6B)
  * 
  * @details
  * PPM adalah format sinyal yang digunakan oleh receiver RC untuk mengirim
  * data dari semua channel dalam satu sinyal. Setiap channel direpresentasikan
  * oleh pulse width (dalam mikrodetik).
  */
 #define PPM_PIN 4                    ///< GPIO pin untuk input PPM
 #define CHANNEL_COUNT 8              ///< Jumlah channel PPM (FS-iA6B memiliki 8 channel)
 #define PPM_SYNC_THRESHOLD 2500      ///< Threshold untuk sync pulse (µs) - nilai > ini adalah sync pulse
 #define PPM_MIN_CHANNEL_VALUE 600    ///< Nilai minimum channel (µs) - FS-iA6B lowest
 #define PPM_MAX_CHANNEL_VALUE 1600   ///< Nilai maksimum channel (µs) - FS-iA6B highest
 
 // ============================================================================
 // Timing Configuration
 // ============================================================================
 
 unsigned long previousMillis = 0;    ///< Waktu millis() sebelumnya untuk interval timing
 long intervaltime = 100;             ///< Interval waktu dalam ms (default: 100ms = 10 Hz)
 
 // ============================================================================
 // Control Input Structure
 // ============================================================================
 
 /**
  * @struct ControlInput
  * @brief Struktur untuk menyimpan input kontrol dari receiver RC
  * 
  * @details
  * Data berasal dari PPM receiver RC yang sudah di-mapping ke range 1000-2000 µs
  * (standard servo range).
  */
 struct ControlInput {
     uint16_t rudder;           ///< Channel 1: Kontrol rudder
     uint16_t propSpeed;        ///< Channel 3: Kecepatan motor propeller
     uint16_t propDirection;    ///< Channel 5: Arah motor propeller
     uint16_t intervaltime_mode; ///< Channel 6: Mode interval time (>=1750: 10ms, else: 100ms)
 };
 
 volatile ControlInput controlInput = {0};  ///< Buffer untuk input kontrol dari RC
 
 // ============================================================================
 // PPM Variables
 // ============================================================================
 
 volatile uint16_t ppm_values[CHANNEL_COUNT] = {0};      ///< Nilai PPM mentah (600-1600 µs)
 volatile uint16_t ppm_mapped[CHANNEL_COUNT] = {0};      ///< Nilai PPM yang sudah di-mapping (1000-2000 µs)
 volatile uint8_t current_channel = 0;                   ///< Channel PPM saat ini yang sedang diproses
 volatile uint32_t rising_time = 0;                      ///< Waktu rising edge untuk menghitung pulse width
 
 // ============================================================================
 // PPM Interrupt Handler
 // ============================================================================
 
 /**
  * @brief Interrupt handler untuk PPM signal
  * 
  * @details
  * Function ini dipanggil setiap kali terjadi perubahan level pada PPM_PIN
  * (CHANGE interrupt). Menggunakan edge detection untuk mengukur pulse width.
  * 
  * PPM Format:
  * - Sync pulse: Pulse panjang (>2500µs) menandai awal frame
  * - Channel pulses: Pulse pendek (600-1600µs) adalah nilai channel
  * 
  * Timing Diagram:
  * 
  *         SYNC        CH1      CH2      CH3      CH4      ...
  *    ______|‾‾‾‾‾|____|‾‾|____|‾‾|____|‾‾|____|‾‾|____
  *          >2500µs   600-1600µs each
  * 
  * @note
  * Function ini harus dideklarasikan dengan IRAM_ATTR karena dipanggil dari interrupt.
  * Semua variabel yang diakses harus volatile.
  */
 void IRAM_ATTR ppm_interrupt_handler() {
     uint32_t current_time = micros();
     
     if (digitalRead(PPM_PIN) == HIGH) {
         // ========== RISING EDGE ==========
         // Simpan waktu untuk menghitung pulse width
         rising_time = current_time;
     } else {
         // ========== FALLING EDGE ==========
         // Hitung durasi HIGH (pulse width = channel value)
         uint32_t pulse_width = current_time - rising_time;
         
         // Detect sync pulse (HIGH period panjang menandai awal frame)
         if (pulse_width > PPM_SYNC_THRESHOLD) {
             current_channel = 0;  // Reset ke channel pertama
         } else {
             // Simpan channel value jika dalam range valid
             if (current_channel < CHANNEL_COUNT) {
                 ppm_values[current_channel] = pulse_width;
                 current_channel++;
             }
         }
     }
 }
 
 // ============================================================================
 // Setup Function
 // ============================================================================
 
 /**
  * @brief Setup function - Inisialisasi PPM Reader
  */
 void setup() {
     // ========== Serial Monitor Initialization ==========
     Serial.begin(115200);
     delay(500);
     
     // ========== PPM Interrupt Setup ==========
     pinMode(PPM_PIN, INPUT);
     attachInterrupt(digitalPinToInterrupt(PPM_PIN), ppm_interrupt_handler, CHANGE);
     
     Serial.println("========================================");
     Serial.println("PPM Reader Standalone");
     Serial.println("ESP32-S3 - FS-iA6B Receiver");
     Serial.println("========================================");
     Serial.println("PPM Pin: GPIO 4");
     Serial.println("Channel Count: 8");
     Serial.println("PPM Sync Threshold: 2500 us");
     Serial.println("PPM Min Value: 600 us");
     Serial.println("PPM Max Value: 1600 us");
     Serial.println("Output Range: 1000-2000 us (mapped)");
     Serial.println("========================================");
     Serial.println("");
     
     delay(1000);
     Serial.println("PPM Reader initialized - Reading FS-iA6B on pin 4");
     Serial.println("");
     Serial.println("CH1\tCH2\tCH3\tCH4\tCH5\tCH6\tCH7\tCH8");
 }
 
 // ============================================================================
 // Loop Function
 // ============================================================================
 
 /**
  * @brief Loop function - Membaca dan menampilkan nilai PPM
  */
 void loop() {
     unsigned long currentMillis = millis();
     
     // ========== Main Loop - Run setiap intervaltime ms ==========
     if (currentMillis - previousMillis >= intervaltime) {
         previousMillis = currentMillis;
         
         // ========== Map PPM Values ==========
         // Convert raw PPM FS-iA6B values (600-1600) to standard servo range (1000-2000)
         for (uint8_t i = 0; i < CHANNEL_COUNT; i++) {
             ppm_mapped[i] = map(ppm_values[i], PPM_MIN_CHANNEL_VALUE, PPM_MAX_CHANNEL_VALUE, 1000, 2000);
         }
         
         // ========== Update Control Input ==========
         // Channel assignment untuk Ship Model Control:
         // CH1 = Rudder (tuas kanan, bergerak kanan-kiri)
         // CH2 = (tidak digunakan)
         // CH3 = Propeller Speed (tuas kiri, bergerak atas-bawah)
         // CH4 = (tidak digunakan)
         // CH5 = Propeller Direction (Switch A, bergerak atas-bawah)
         // CH6 = Interval Time Mode (Switch B)
         // CH7, CH8 = (tidak digunakan)
         
         controlInput.rudder = ppm_mapped[0];              // CH1
         controlInput.propSpeed = ppm_mapped[2];           // CH3
         controlInput.propDirection = ppm_mapped[4];       // CH5
         controlInput.intervaltime_mode = ppm_mapped[5];   // CH6
         
         // ========== Interval Time Mode ==========
         // CH6 >= 1750 → High speed mode: 10ms (100 Hz)
         // CH6 < 1750 → Normal mode: 100ms (10 Hz)
         if (controlInput.intervaltime_mode >= 1750) {
             intervaltime = 10;   // High speed mode: 10ms (100 Hz)
         } else {
             intervaltime = 100;  // Normal mode: 100ms (10 Hz)
         }
         
         // ========== Print PPM Values ==========
         // Print semua channel (mapped values: 1000-2000)
         for (uint8_t i = 0; i < CHANNEL_COUNT; i++) {
             Serial.print(ppm_mapped[i]);
             if (i < CHANNEL_COUNT - 1) {
                 Serial.print("\t");
             }
         }
         Serial.println("");
         
         // ========== Optional: Print Control Input Values ==========
         // Uncomment untuk melihat nilai yang sudah di-assign ke ControlInput

         Serial.print("Rudder: ");
         Serial.print(controlInput.rudder);
         Serial.print(" | PropSpeed: ");
         Serial.print(controlInput.propSpeed);
         Serial.print(" | PropDir: ");
         Serial.print(controlInput.propDirection);
         Serial.print(" | IntervalMode: ");
         Serial.print(controlInput.intervaltime_mode);
         Serial.print(" | Interval: ");
         Serial.print(intervaltime);
         Serial.println(" ms");

     }
 }
 
 // ============================================================================
 // Additional Utility Functions
 // ============================================================================
 
 /**
  * @brief Mendapatkan nilai PPM raw untuk channel tertentu
  * 
  * @param channel Nomor channel (0-7)
  * @return uint16_t Nilai PPM raw (600-1600 µs), atau 0 jika channel invalid
  */
 uint16_t getPPMRaw(uint8_t channel) {
     if (channel < CHANNEL_COUNT) {
         return ppm_values[channel];
     }
     return 0;
 }
 
 /**
  * @brief Mendapatkan nilai PPM mapped untuk channel tertentu
  * 
  * @param channel Nomor channel (0-7)
  * @return uint16_t Nilai PPM mapped (1000-2000 µs), atau 0 jika channel invalid
  */
 uint16_t getPPMMapped(uint8_t channel) {
     if (channel < CHANNEL_COUNT) {
         return ppm_mapped[channel];
     }
     return 0;
 }
 
 /**
  * @brief Mengecek apakah PPM signal valid (sync pulse terdeteksi)
  * 
  * @return bool True jika signal valid, false jika tidak ada signal
  * 
  * @note
  * Cara kerja: cek apakah ada nilai PPM yang non-zero.
  * Jika semua channel = 0, berarti tidak ada signal.
  */
 bool isPPMValid() {
     for (uint8_t i = 0; i < CHANNEL_COUNT; i++) {
         if (ppm_values[i] > 0) {
             return true;
         }
     }
     return false;
 }
 
 /**
  * @brief Mendapatkan timestamp terakhir kali PPM di-update
  * 
  * @return uint32_t Timestamp dalam microseconds
  */
 uint32_t getLastPPMUpdate() {
     return rising_time;
 }
 