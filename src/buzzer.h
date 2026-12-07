#pragma once
#include <Arduino.h>

// Buzzer aktif pada D8 melalui transistor NPN. Corak tanpa blocking.
enum BuzzPattern {
  BUZZ_TX,     // 1 bip pendek: paket dihantar
  BUZZ_RX,     // 2 bip pendek: paket diterima
  BUZZ_BOOT,   // 1 bip panjang: hidup
  BUZZ_ERROR   // 3 bip: ralat (cth. beacon tanpa fix)
};

void buzzerBegin();
void buzzerPlay(BuzzPattern p);   // patuhi tetapan cfg
void buzzerLoop();                // panggil setiap loop
