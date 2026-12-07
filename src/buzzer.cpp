#include "buzzer.h"
#include "pins.h"
#include "config.h"

// Setiap corak: senarai tempoh ms berselang ON/OFF, berakhir dengan 0.
static const uint16_t PAT_TX[]    = {80, 0};
static const uint16_t PAT_RX[]    = {50, 70, 50, 0};
static const uint16_t PAT_BOOT[]  = {250, 0};
static const uint16_t PAT_ERROR[] = {60, 60, 60, 60, 60, 0};

static const uint16_t* cur = nullptr;
static uint8_t step = 0;
static uint32_t stepStart = 0;

static void out(bool on) { digitalWrite(PIN_BUZZER, on ? HIGH : LOW); }

void buzzerBegin() {
  pinMode(PIN_BUZZER, OUTPUT);
  out(false);
}

void buzzerPlay(BuzzPattern p) {
  if (!cfg.buzzEnabled) return;
  if (p == BUZZ_TX && !cfg.buzzTx) return;
  if (p == BUZZ_RX && !cfg.buzzRx) return;
  switch (p) {
    case BUZZ_TX:    cur = PAT_TX; break;
    case BUZZ_RX:    cur = PAT_RX; break;
    case BUZZ_BOOT:  cur = PAT_BOOT; break;
    case BUZZ_ERROR: cur = PAT_ERROR; break;
  }
  step = 0;
  stepStart = millis();
  out(true);
}

void buzzerLoop() {
  if (!cur) return;
  if (millis() - stepStart < cur[step]) return;
  step++;
  if (cur[step] == 0) {
    out(false);
    cur = nullptr;
    return;
  }
  stepStart = millis();
  out(step % 2 == 0);  // langkah genap = ON
}
