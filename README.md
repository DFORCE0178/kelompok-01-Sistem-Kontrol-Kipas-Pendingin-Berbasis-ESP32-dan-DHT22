<p align="center"><img src="image/banner.jpeg" width="100%"></p>

# Sistem Kontrol Kipas Pendingin Berbasis ESP32 dan DHT22
 
**Kelompok 01 — UAS Embedded System** (proyek *Smart Fan*, disimulasikan di Wokwi)
 
📄 Laporan lengkap: [Laporan_Progres_Kel_1.docx]([Laporan_Progres_Kel_1.docx](https://github.com/DFORCE0178/kelompok-01-Sistem-Kontrol-Kipas-Pendingin-Berbasis-ESP32-dan-DHT22/tree/b8ac5aca22b78ff385605bf34de5727d13dcc2ef/Laporan))

## Tujuan Alat

Alat ini menyalakan dan mematikan kipas secara otomatis sesuai suhu, serta menampilkan kondisinya lewat LCD, LED, dan buzzer. Tujuannya:

1. Membuat sistem kontrol kipas otomatis berbasis suhu.
2. Menerapkan logika *hysteresis* dengan batas **30,0 °C (ON)** dan **28,0 °C (OFF)** agar relay tidak *chattering*.
3. Menerapkan task, queue, dan mutex FreeRTOS.

Di antara 28,0 °C dan 30,0 °C status kipas dipertahankan (ON tetap ON, OFF tetap OFF).

## Daftar Komponen

| No | Komponen | Jumlah | Fungsi |
|----|----------|--------|--------|
| 1 | ESP32 DevKit | 1 | Pengendali utama |
| 2 | Sensor DHT22 | 1 | Membaca suhu dan kelembapan |
| 3 | Modul relay 1 channel | 1 | Saklar kipas |
| 4 | LCD 16x2 I2C (0x27) | 1 | Menampilkan data dan status |
| 5 | Buzzer | 1 | Alarm saat kipas menyala |
| 6 | LED merah | 1 | Indikator kipas aktif |
| 7 | LED biru | 1 | Pengganti motor DC (kipas) pada simulasi |
| 8 | Resistor 220 Ω | 2 | Pembatas arus kedua LED |
| 9 | Kabel jumper | Secukupnya | Menghubungkan komponen |

## Tabel Sambungan

| Komponen | Terminal | Disambungkan ke |
|----------|----------|-----------------|
| DHT22 | VCC | 3V3 |
| DHT22 | DATA (SDA) | GPIO 15 |
| DHT22 | GND | GND |
| Modul relay | VCC | 5V |
| Modul relay | GND | GND |
| Modul relay | IN | GPIO 26 |
| Modul relay | COM | 5V |
| Modul relay | NO | Resistor 220 Ω, lalu anoda LED biru (kipas) |
| LED biru (kipas) | Katoda | GND |
| LED merah | Anoda | Resistor 220 Ω, lalu GPIO 4 |
| LED merah | Katoda | GND |
| Buzzer | Positif | GPIO 27 |
| Buzzer | Negatif | GND |
| LCD I2C (0x27) | VCC | 5V |
| LCD I2C (0x27) | GND | GND |
| LCD I2C (0x27) | SDA | GPIO 21 |
| LCD I2C (0x27) | SCL | GPIO 22 |

> Tabel mengikuti definisi pin pada program. Pada gambar rangkaian di bawah, IN relay tampak tersambung ke GPIO 4 dan LED merah ke GPIO 26 (terbalik). Simulasi tetap berjalan karena kedua pin selalu aktif bersamaan, tetapi sebaiknya kedua kabel ditukar agar sesuai program.

## Gambar Rangkaian

![Gambar rangkaian Smart Fan](image/rangkaian.png)

LED biru berlabel "DC Motor (Kipas)" mewakili kipas.

## Cara Menjalankan

1. Buka [Wokwi](https://wokwi.com) dan buat proyek ESP32 baru.
2. Salin kode program [Code](https://github.com/DFORCE0178/kelompok-01-Sistem-Kontrol-Kipas-Pendingin-Berbasis-ESP32-dan-DHT22/tree/391b8dbc0d83f471628a26bd74eabf94b8c189dd/Code).
3. Tambahkan library **DHT sensor library** dan **LiquidCrystal I2C** lewat Library Manager.
4. Tambahkan komponen, lalu sambungkan sesuai tabel sambungan.
5. Tekan **Start Simulation** dan buka Serial Monitor (115200 baud).
6. Klik sensor DHT22, lalu geser suhu ke 30 °C atau lebih. Kipas menyala dan buzzer berbunyi sekali.
7. Turunkan suhu ke 29 °C (kipas tetap ON), lalu ke 28 °C atau kurang (kipas OFF).

## Hasil Uji

Hasil simulasi di Serial Monitor:

| No | Suhu | Kelembapan | Status Kipas |
|----|------|------------|--------------|
| 1 | 42,6 °C | 40% | ON |
| 2 | 7,9 °C | 40% | OFF |
| 3 | 46,9 °C | 40% | ON |

Pada 46,9 °C, LED biru (kipas) menyala, indikator relay aktif, dan buzzer berbunyi.

![Hasil simulasi pada suhu 46,9 °C](image/hasil-simulasi.png)

Ketiga nilai di atas berada di luar rentang 28–30 °C, sehingga penahanan status oleh hysteresis masih perlu diuji dengan skenario berikut (kolom hasil aktual belum diisi):

| No | Kondisi | Suhu | Status yang Diharapkan | Hasil Aktual |
|----|---------|------|------------------------|--------------|
| 1 | Awal, suhu normal | 27,0 °C | OFF | _belum diuji_ |
| 2 | Suhu naik, di dalam pita | 29,5 °C | Tetap OFF | _belum diuji_ |
| 3 | Mencapai batas atas | 30,0 °C | ON, buzzer berbunyi sekali | _belum diuji_ |
| 4 | Suhu turun, di dalam pita | 29,0 °C | Tetap ON | _belum diuji_ |
| 5 | Mencapai batas bawah | 28,0 °C | OFF | _belum diuji_ |
| 6 | Sensor dilepas | Tidak terbaca | OFF, LCD menampilkan error | _belum diuji_ |
