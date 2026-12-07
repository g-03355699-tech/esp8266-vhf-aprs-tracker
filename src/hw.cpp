#include "hw.h"
#include "pins.h"
#include "config.h"

static bool lastLevel = HIGH;
static uint32_t pressMs = 0;
static uint32_t changeMs = 0;
static bool longFired = false;

void hwBegin() {
  pinMode(PIN_BUTTON, INPUT);  // GPIO16: pull-up luaran 10k
}

bool buttonHeldAtBoot() {
  hwBegin();
  delay(20);
  return digitalRead(PIN_BUTTON) == LOW;
}

ButtonEvent buttonPoll() {
  uint32_t now = millis();
  bool level = digitalRead(PIN_BUTTON);
  if (level != lastLevel) {
    if (now - changeMs < 30) return BTN_NONE;  // nyahlantun
    changeMs = now;
    lastLevel = level;
    if (level == LOW) {
      pressMs = now;
      longFired = false;
    } else if (!longFired && now - pressMs < 1000) {
      return BTN_SHORT;
    }
  } else if (level == LOW && !longFired && now - pressMs >= 2000) {
    longFired = true;
    return BTN_LONG;
  }
  return BTN_NONE;
}

float batteryRead() {
  uint32_t sum = 0;
  for (int i = 0; i < 8; i++) sum += analogRead(PIN_BATT);
  float raw = sum / 8.0f;
  return raw / 1023.0f * BATT_FULL_SCALE * cfg.battCal;
}
