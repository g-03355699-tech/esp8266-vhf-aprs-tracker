# ESP8266 VHF APRS Tracker

Tracker APRS VHF (1200 Bd AFSK, 144.390 MHz) untuk kenderaan, oleh 9M2IBR.

- **ESP8266 (Wemos D1 mini)** — pengawal utama: GPS, SmartBeaconing, AX.25/KISS, OLED, web config, buzzer
- **STM32 Blue Pill + [VP-Digi](https://github.com/sq8vps/vp-digi)** — modem KISS (AFSK, PTT, DCD)
- **GPS Ai-Thinker GP-02**, **OLED 1.3" SH1106**, radio VHF (Baofeng / plug K1)

## Ciri

- Beacon kedudukan biasa atau termampat, ketinggian, komen, voltan bateri
- SmartBeaconing + selang minimum 30 s
- Beacon status berkala
- Terima paket dari VP-Digi: stesen terakhir, jarak dan arah
- OLED gaya LoRa APRS Tracker: tarikh/masa, lat/lon ↔ grid locator, satelit + HDOP, kelajuan/haluan, LAST Rx, bateri
- Halaman web: tetapan, status langsung, log TX/RX, beacon manual, reboot
- OTA (ArduinoOTA dan `/update`)
- Butang: tekan sekejap = tukar skrin, tekan lama = beacon, tahan semasa boot = mod AP
- Buzzer: bip bila hantar dan terima paket

## Sambungan ringkas

| ESP8266 | Ke |
|---|---|
| D1 / D2 | OLED SCL / SDA |
| D5 | GPS TX |
| D6 / D7 | STM32 PA2 / PA3 (UART2 KISS 9600) |
| D8 | Buzzer melalui NPN |
| D0 | Butang (pull-up 10k) |
| A0 | 12V melalui 1.5M |

| STM32 (VP-Digi) | Ke |
|---|---|
| PB6 | Audio TX → penapis RC → MIC |
| PB7 | PTT → NPN |
| PA0 | Audio RX dari speaker |

Butiran penuh dalam [CLAUDE.md](CLAUDE.md).

## Bina dan muat naik

PlatformIO (VS Code):

```
pio run -e d1_mini -t upload        # USB
pio run -e d1_mini_ota -t upload    # WiFi
```

Kali pertama: sambung ke WiFi `APRS-Tracker` (kata laluan `aprs1234`), buka `http://192.168.4.1`, kemudian tetapkan callsign dan WiFi.

Dalam VP-Digi, matikan digipeater dan beacon dalaman. UART2 kekal dalam mod KISS.

## Ujian hos

```
g++ -std=gnu++17 -Itest/stub -Isrc test/test_host.cpp src/ax25.cpp src/kiss.cpp src/aprs.cpp -o t && ./t
```

## Lesen

Hak cipta (C) 2026 Ibrahim Kadri (9M2IBR).

Program ini perisian bebas: anda boleh mengedar semula dan/atau mengubahnya di bawah terma [GNU General Public License versi 3](LICENSE) atau (mengikut pilihan anda) mana-mana versi kemudian, seperti yang diterbitkan oleh Free Software Foundation. Program ini diedarkan dengan harapan ia berguna, tetapi TANPA SEBARANG JAMINAN.
