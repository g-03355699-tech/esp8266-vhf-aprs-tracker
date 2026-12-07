#pragma once
#include <Arduino.h>

// Pinout muktamad — rujuk CLAUDE.md. Jangan guna D3, D4 (pin boot).
#define PIN_OLED_SCL   D1   // GPIO5
#define PIN_OLED_SDA   D2   // GPIO4
#define PIN_GPS_RX     D5   // GPIO14 <- GP-02 TX
#define PIN_KISS_RX    D6   // GPIO12 <- STM32 PA2 (TX2)
#define PIN_KISS_TX    D7   // GPIO13 -> STM32 PA3 (RX2)
#define PIN_BUTTON     D0   // GPIO16, pull-up luaran 10k, aktif LOW
#define PIN_BATT       A0
// D8 (GPIO15) mesti LOW semasa boot: dipacu ke base NPN melalui 1k,
// pull-down 10k sedia ada pada D1 mini memastikan ia LOW. Selamat untuk output.
#define PIN_BUZZER     D8

#define GPS_BAUD       9600
#define KISS_BAUD      9600
#define DEBUG_BAUD     115200

// A0 D1 mini: pembahagi 220k/100k + 1.5M siri luaran => julat penuh ~18.2 V
#define BATT_FULL_SCALE 18.2f
