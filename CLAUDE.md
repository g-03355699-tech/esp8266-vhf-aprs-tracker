# CLAUDE.md — ESP8266 VHF APRS Tracker

Panduan projek untuk Claude Code. Baca fail ini sepenuhnya sebelum menulis atau mengubah kod.

## Ringkasan projek

Tracker APRS VHF (1200 Bd AFSK, 144.390 MHz) untuk kenderaan.

- **ESP8266 (Wemos D1 mini)** — pengawal utama. Baca GPS, kira SmartBeaconing, bina paket APRS/AX.25, bungkus dalam KISS, papar status pada OLED, sediakan halaman web untuk tetapan.
- **STM32F103C8T6 (Blue Pill) dengan firmware VP-Digi** — modem KISS sahaja. Modulasi AFSK, kawalan PTT, kesan channel sibuk (DCD). **Jangan ubah firmware VP-Digi**; semua logik tracker berada dalam ESP8266.
- **GPS Ai-Thinker GP-02** — NMEA 9600 bps, 3.3V.
- **OLED 1.3" SH1106 128×64 I2C** (alamat 0x3C).
- **Radio VHF** (cth. Baofeng, plug K1) — audio MIC, PTT, audio speaker.

Pemilik: Ibrahim, callsign **9M2IBR**. Callsign lalai tracker: `9M2IBR-9`.

## Seni bina

```
GP-02 --NMEA--> ESP8266 --KISS UART 9600--> STM32 VP-Digi --AFSK/PTT--> Radio VHF
                   |                              ^
                 OLED (I2C)                 audio RX (PA0, DCD)
                   |
                 WiFi AP/STA (web config)
```

## Pinout (muktamad)

### ESP8266 (D1 mini)

| Pin | GPIO | Fungsi | Sambung ke |
|---|---|---|---|
| D1 | 5 | I2C SCL | OLED SCL |
| D2 | 4 | I2C SDA | OLED SDA |
| D5 | 14 | SoftwareSerial RX (GPS) | GP-02 TX |
| D6 | 12 | SoftwareSerial RX (KISS) | STM32 PA2 (TX2) |
| D7 | 13 | SoftwareSerial TX (KISS) | STM32 PA3 (RX2) |
| D8 | 15 | Buzzer (output, aktif HIGH) | 1k → base NPN S8050/2N2222; buzzer aktif 5V di collector |
| D0 | 16 | Butang (INPUT, pull-up luaran 10k ke 3V3, butang ke GND) | Butang tekan |
| A0 | – | Voltan bateri | 12V melalui perintang siri 1.5M (+ 100 nF ke GND) |
| 3V3 | – | Bekalan | GP-02 VCC, OLED VCC |
| GND | – | Ground bersama | Semua modul + radio |

- **Jangan guna D3 (GPIO0), D4 (GPIO2)** — pin strap boot.
- D8 (GPIO15) hanya untuk buzzer: mesti LOW semasa boot; pull-down 10k pada D1 mini + base NPN memastikannya. Jangan sambung apa-apa yang menarik D8 ke HIGH.
- D0 (GPIO16) tiada interrupt; jangan guna untuk SoftwareSerial RX.
- UART0 perkakasan (USB) dikhaskan untuk debug `Serial` 115200.
- GP-02 RX tidak disambung (tiada arahan dihantar ke GPS).
- D0 tiada pull-up dalaman; wajib pull-up luaran 10k.
- A0 D1 mini sudah ada pembahagi 220k/100k (julat 3.2V). Dengan 1.5M siri, julat penuh ≈ 18.2V (`BATT_FULL_SCALE`). Faktor kalibrasi `battCal` boleh ubah dari web.

### Buzzer (D8)

- Buzzer aktif 5V: + ke 5V, − ke collector NPN; emitter GND; D8 → 1k → base. Diod 1N4148 merentas buzzer jika jenis magnetik.
- Corak (tanpa blocking, `buzzer.cpp`): hantar paket = 1 bip pendek, terima paket = 2 bip pendek, hidup = 1 bip panjang, ralat (beacon tanpa fix) = 3 bip.
- Tetapan web: `buzzEnabled`, `buzzTx`, `buzzRx`.

### Butang (D0)

| Tindakan | Fungsi |
|---|---|
| Tekan sekejap (< 1 s) | Tukar skrin OLED |
| Tekan lama (≥ 2 s) | Hantar beacon sekarang |
| Tahan semasa boot | Paksa mod AP |

### STM32 Blue Pill (VP-Digi) — disahkan daripada `modem_ll_bluepill.h`

| Pin | Fungsi |
|---|---|
| PA2 / PA3 | UART2 TX / RX — mod KISS, 9600 8N1 (lalai VP-Digi) |
| PA9 / PA10 | UART1 — tidak digunakan (simpan untuk flash/debug) |
| USB | Mod konfigurasi VP-Digi (terminal) |
| PB6 | Output audio PWM (TIM4 CH1) |
| PB7 | PTT, aktif HIGH (ke base transistor NPN) |
| PA0 | Input audio RX (ADC), bias ~1.65V |
| PC13, PB5 | LED DCD |
| PB1 | LED digi (tidak digunakan) |

### Antara muka radio

- **Audio TX:** PB6 → 4.7k → 4.7nF ke GND → 4.7k → 4.7nF ke GND (~7 kHz) → trimpot 10k → 1 µF → MIC. Tukar 1 µF kepada 100 nF jika radio transmit sendiri. Sasaran ~50–100 mVpp pada MIC.
- **PTT:** PB7 → 1k → base BC547/2N2222; emitter GND; collector → PTT radio.
- **Audio RX:** Speaker → 1 µF → 1k → PA0; 10k ke 3.3V dan 10k ke GND pada PA0.
- Pinout plug radio mesti disahkan dengan multimeter sebelum sambung.

### Bekalan

12V kenderaan → buck 5V (MP1584) → pin 5V D1 mini dan Blue Pill. GPS/OLED dari 3V3 D1 mini. Kapasitor 100 µF dekat ESP8266.

## Konfigurasi VP-Digi (sekali sahaja, melalui USB)

- UART2 kekal mod KISS (lalai).
- **Matikan digipeater** — tracker tidak boleh ulang paket stesen lain.
- **Matikan semua beacon dalaman VP-Digi** — beacon dikawal ESP8266.
- Callsign VP-Digi boleh ditetapkan sama, tetapi paket KISS membawa alamat sendiri.
- Taip `save` dalam mod konfigurasi untuk simpan. Rujuk `doc/manual.md` dalam repo `sq8vps/vp-digi` untuk nama arahan tepat; jangan teka arahan.

## Firmware ESP8266

### Senarai ciri (semua diluluskan)

1. GPS: parse NMEA, semak fix sah.
2. Beacon kedudukan: format biasa atau termampat (pilih di web), ketinggian, komen.
3. SmartBeaconing + selang minimum 30 s.
4. Beacon status berkala (`>teks`), boleh sertakan voltan bateri.
5. Voltan bateri dalam komen (pilihan).
6. Terima paket dari VP-Digi (KISS RX), nyahkod AX.25, papar stesen terakhir + jarak/arah.
7. OLED: skrin boot (versi, IP), skrin utama, skrin RX, skrin sistem.
8. Web: tetapan, status langsung, log TX/RX, butang beacon, reboot.
9. OTA: ArduinoOTA (PlatformIO `espota`) dan muat naik `.bin` di `/update`.
10. Butang fizikal dan pemantauan bateri.
12. Buzzer notifikasi: hantar paket, terima paket (boleh tutup di web).
11. Log debug USB termasuk heks bingkai KISS.

### Toolchain

- PlatformIO dalam VS Code, `platform = espressif8266`, `board = d1_mini`, `framework = arduino`.
- `monitor_speed = 115200`.
- Library:
  - `mikalhart/TinyGPSPlus` — parse NMEA
  - `olikraus/U8g2` — OLED, konstruktor `U8G2_SH1106_128X64_NONAME_F_HW_I2C` (tukar ke `SSD1306` jika cip berbeza)
  - `plerup/EspSoftwareSerial` (terbina dalam core) — dua port, 9600
  - `ESP8266WebServer`, `LittleFS`, `ArduinoJson` — web config

### Struktur cadangan

```
src/
  main.cpp          setup/loop, gelung tanpa blocking, logik TX
  pins.h            semua definisi pin
  config.h/.cpp     struct Config, load/save JSON di LittleFS, validasi
  state.h/.cpp      status global + log TX/RX (ring buffer)
  beacon.h/.cpp     SmartBeaconing
  aprs.h/.cpp       format kedudukan/status, parse kedudukan, jarak/arah
  ax25.h/.cpp       encode/decode bingkai AX.25 UI
  kiss.h/.cpp       encode KISS + decoder KISS RX
  hw.h/.cpp         butang D0 + bateri A0
  buzzer.h/.cpp     corak bip tanpa blocking (D8)
  display.h/.cpp    skrin OLED
  web.h/.cpp        WiFi, web server, API, OTA
  web_page.h        HTML halaman web (PROGMEM)
```

### Peraturan kod

- **Tiada `delay()` dalam `loop()`** selain kurang 10 ms. Guna `millis()`. SoftwareSerial GPS akan hilang data jika gelung tersekat.
- Panggil `yield()` dalam gelung panjang (watchdog ESP8266).
- Elakkan `String` dalam laluan panas; guna buffer `char[]` tetap.
- Semua nilai tetapan dalam `struct Config`, bukan pemalar bertaburan.
- Komen dan teks UI dalam Bahasa Malaysia; nama pembolehubah/fungsi dalam Bahasa Inggeris.

### Format AX.25 (melalui KISS)

- Bingkai KISS: `C0 00 <bingkai AX.25> C0`. **Tiada FCS** — VP-Digi tambah sendiri.
- Escape: `C0` → `DB DC`, `DB` → `DB DD`.
- Alamat: 6 aksara huruf besar dipad ruang, setiap bait dianjak kiri 1 bit. Bait SSID = `0x60 | (ssid << 1)`; set bit0 = 1 pada alamat terakhir dalam medan alamat.
- Susunan: destinasi, sumber, laluan (digi).
- Control `0x03`, PID `0xF0`, kemudian maklumat APRS.
- Destinasi: `APZ` + versi (cth. `APZ001`) — awalan eksperimen.
- Laluan lalai: `WIDE1-1,WIDE2-1`.

### Laporan kedudukan APRS

Tanpa mampatan, tanpa masa:

```
!DDMM.mmN/DDDMM.mmE>CCC/SSS/A=AAAAAA komen
```

- Malaysia: N dan E. Lat 2 digit darjah, lon 3 digit darjah, minit 2 perpuluhan.
- Simbol lalai `/>` (kereta), boleh ditetapkan.
- `CCC` haluan darjah 001–360 (000 jika tidak diketahui), `SSS` kelajuan **knot**, `A=` ketinggian **kaki** 6 digit.
- Komen maksimum ~40 aksara.
- Jangan hantar jika GPS belum fix (`location.isValid()` dan umur < 2 s).

### SmartBeaconing (lalai, boleh ubah dari web)

| Parameter | Nilai |
|---|---|
| Kelajuan perlahan | 5 km/j |
| Kadar perlahan | 1800 s |
| Kelajuan laju | 80 km/j |
| Kadar laju | 120 s |
| Sudut belok minimum | 28° |
| Turn slope | 26 |
| Masa belok minimum | 30 s |

Selang minimum mutlak antara paket: 30 s.

### OLED

Susun atur meniru gaya LoRa APRS Tracker (richonguzman/CA2RXU), dikod semula sendiri dalam U8g2 (repo asal GPL-3, jangan salin kod/bitmap):

- Header font besar `u8g2_font_9x15B_tf`: callsign-SSID; ikon simbol 16x16 kanan atas (kereta XBM sendiri untuk `/>`, selain itu aksara simbol dalam kotak); `TX` songsang 1.5 s selepas hantar.
- Garisan berganda pada y=16 dan y=17.
- 5 baris `u8g2_font_6x10_tf`, baseline 27/36/45/54/63, maks 21 aksara:
  1. `YYYY-MM-DD  HH:MM:SS` masa tempatan (UTC + `tzOffset`, lalai +8)
  2. Bergilir 5 s: `lat lon` (4 perpuluhan) / `LOCATOR VHF` (Maidenhead 8), kemudian satelit + HDOP (`+` ≤2, `-` ≤5, `X`)
  3. `A=  12m  45km/h  090` (haluan `---` bila pegun)
  4. `LAST Rx = CALL`
  5. `Bat 12.62V  Bcn  85s`
- Skrin lain (butang pendek): LAST Rx (jarak/arah/umur), SISTEM (WiFi, IP, bateri, TX/RX, versi, uptime).
- Kemas kini setiap 500 ms.

### Web config

- Mula sebagai AP `APRS-Tracker` jika tiada WiFi tersimpan atau butang ditekan semasa boot; STA jika ada.
- Medan: callsign, SSID, simbol, laluan, komen, parameter SmartBeaconing, mod lalai.
- Butang "Hantar beacon sekarang" untuk ujian.
- Validasi callsign (huruf besar, 3–6 aksara, ada nombor) dan SSID 0–15 sebelum simpan.

## Ujian

- Uji modul KISS dan AX.25 secara berasingan: cetak bingkai dalam heks ke `Serial` dan bandingkan dengan bingkai rujukan.
- Ujian bench: sambung UART2 STM32 ke ESP, guna radio kedua atau SDR + Direwolf untuk decode.
- Jangan transmit tanpa antena atau dummy load.

## Larangan

- Jangan ubah firmware VP-Digi atau pinout STM32 di atas.
- Jangan guna pin strap boot ESP8266 (D3, D4); D8 hanya untuk buzzer melalui NPN.
- Jangan hantar paket kedudukan tanpa fix GPS yang sah (paket status dibenarkan).
- Jangan kod keras callsign selain sebagai nilai lalai dalam `Config`.
- Jangan transmit pada kadar lebih laju daripada selang minimum 30 s.
