# Smart Parking System (Arduino Uno)

Sistem palang parkir otomatis berbasis Arduino Uno. Final Project mata kuliah Mikroprosesor dan Mikrokontroler (CCE61307).

Sistem mendeteksi kendaraan masuk dan keluar dengan dua sensor IR, menghitung jumlah kendaraan, membuka dan menutup palang dengan servo, menampilkan jumlah kendaraan terhadap kapasitas di LCD 16x2 I2C, serta dilengkapi tombol darurat (interrupt), pengaturan kapasitas, penyimpanan data di EEPROM, dan watchdog timer.

## Anggota kelompok

| No | Nama | NIM | Tugas dan kontribusi |
| --- | --- | --- | --- |
| 1 | Muhammad Fachriza | 255150307111053 | Perancangan rangkaian dan perakitan perangkat keras |
| 2 | Fariz Kurnia Hafizd | 255150307111016 | Pemrograman (FSM, interrupt, EEPROM, watchdog) |
| 3 | Muhammad Naufal Misbahudin | 255150307111067 | Pembuatan miniatur dan pengujian sistem |
| 4 | Yeremia Bintang Leonard Simorangkir | 255150307111076 | Penyusunan laporan, diagram, dan video |

## Isi repository

| File | Keterangan |
| --- | --- |
| `SmartParking.ino` | Source code program Arduino |
| `Rangkaian Smart Parking.jpg` | Diagram rangkaian (pengkabelan) |
| `Layout Miniatur Parkir.jpg` | Tata letak miniatur tampak atas |
| `Diagram Blok Smart Parking.jpg` | Diagram blok sistem |
| `Flowchart Smart Parking.jpg` | Flowchart program |
| Foto alat | Dokumentasi perangkat keras yang sudah dirakit |

## Platform dan board

- Board: Arduino Uno R3 (ATmega328P, 16 MHz, 5V)
- IDE: Arduino IDE 2.x
- Baud rate Serial Monitor: 9600

## Library dan dependensi

| Library | Sumber | Fungsi |
| --- | --- | --- |
| LiquidCrystal I2C (Frank de Brabander) | Install lewat Library Manager | Mengendalikan LCD 16x2 lewat modul I2C |
| Wire | Bawaan Arduino IDE | Komunikasi TWI/I2C |
| Servo | Bawaan Arduino IDE | Sinyal PWM 50 Hz untuk servo (Timer1) |
| EEPROM | Bawaan Arduino IDE | Menyimpan kapasitas dan jumlah kendaraan |
| avr/wdt.h | Bawaan AVR-libc | Watchdog timer |

## Komponen

| Komponen | Jumlah |
| --- | --- |
| Arduino Uno R3 + kabel USB | 1 |
| Sensor IR obstacle FC-51 | 2 |
| Servo SG90 | 1 |
| LCD 16x2 + modul I2C (alamat 0x27) | 1 |
| Push button | 3 |
| LED hijau dan LED merah | 2 |
| Resistor 220 ohm | 2 |
| Buzzer aktif 5V | 1 |
| Breadboard 830 lubang | 1 |
| Kabel jumper male-male dan male-female | secukupnya |

## Konfigurasi pin

| Pin Arduino | Terhubung ke | Keterangan |
| --- | --- | --- |
| D2 | Tombol darurat | External interrupt INT0, INPUT_PULLUP |
| D4 | OUT sensor IR masuk | Aktif LOW |
| D5 | OUT sensor IR keluar | Aktif LOW |
| D6 | Tombol kapasitas + | INPUT_PULLUP |
| D7 | Tombol kapasitas - | INPUT_PULLUP |
| D8 | Buzzer (+) | Output |
| D9 | Servo (kabel oranye) | PWM |
| D10 | LED hijau lewat resistor 220 ohm | Output |
| D11 | LED merah lewat resistor 220 ohm | Output |
| A4 | LCD SDA | I2C |
| A5 | LCD SCL | I2C |
| 5V | Rail + breadboard | VCC semua modul, kabel merah servo |
| GND | Rail - breadboard | GND semua modul, kabel coklat servo, kaki pendek LED dan buzzer, kaki tombol |

Sensor IR masuk dipasang di sisi luar palang dan sensor IR keluar di sisi dalam palang. Arah kendaraan ditentukan dari sensor yang pertama mendeteksi.

## Cara kompilasi dan upload

1. Rakit rangkaian sesuai `Rangkaian Smart Parking.jpg` dan tabel konfigurasi pin di atas.
2. Install Arduino IDE 2.x.
3. Buka Sketch → Include Library → Manage Libraries, cari "LiquidCrystal I2C", lalu install versi Frank de Brabander.
4. Buka `SmartParking.ino`. Jika Arduino IDE meminta membuat folder dengan nama yang sama, pilih OK.
5. Pilih Tools → Board → Arduino Uno, lalu pilih port yang sesuai di Tools → Port.
6. Klik Upload.
7. Buka Serial Monitor dengan baud rate 9600 untuk melihat log sistem.

## Cara menjalankan sistem

- Saat dinyalakan, palang tertutup dan LCD menampilkan `Terisi: jumlah/kapasitas`. Data dibaca dari EEPROM.
- Kendaraan masuk (melewati sensor IR masuk lebih dulu): palang terbuka 3 detik, jumlah bertambah.
- Saat penuh, LCD menampilkan `PARKIR PENUH` dan LED merah menyala. Kendaraan berikutnya ditolak dan buzzer berbunyi.
- Kendaraan keluar (melewati sensor IR keluar lebih dulu): palang terbuka 3 detik, jumlah berkurang.
- Tombol kapasitas + dan - mengubah kapasitas (1 sampai 20, tidak boleh di bawah jumlah kendaraan).
- Tombol darurat membuka palang dan menyalakan alarm. Tekan sekali lagi untuk kembali normal.
- Kapasitas dan jumlah kendaraan tetap tersimpan setelah Arduino di-reset atau listrik dicabut.

## Log Serial Monitor

| Log | Arti |
| --- | --- |
| `[BOOT]` | Sistem menyala, menampilkan data dari EEPROM |
| `[IN]` | Kendaraan masuk atau ditolak karena penuh |
| `[OUT]` | Kendaraan keluar atau diabaikan karena jumlah 0 |
| `[CFG]` | Kapasitas diubah |
| `[ISR]` | Mode darurat aktif atau selesai |
| `[GATE]` | Palang ditutup |

## Troubleshooting

- LCD menyala tetapi tidak ada tulisan: putar potensiometer kontras di belakang LCD. Jika tetap kosong, ganti alamat `0x27` menjadi `0x3F` pada baris `LiquidCrystal_I2C lcd(0x27, 16, 2);`.
- Sensor IR tidak mendeteksi atau aktif terus: putar potensiometer pada modul sensor sampai LED indikatornya hanya menyala saat ada mobil di depannya.
- Arduino restart saat servo bergerak: beri catu daya adaptor 5V 2A pada rail breadboard, dengan GND adaptor disatukan dengan GND Arduino.
- Arduino restart terus setelah upload: beberapa Arduino clone tidak cocok dengan watchdog. Hapus baris `wdt_enable(WDTO_2S);` lalu upload ulang.
- Mengembalikan data ke awal (kapasitas 5, jumlah 0): ganti nilai `EEPROM_MAGIC` dari `0xA5` ke nilai lain, misalnya `0xA6`, lalu upload ulang.
