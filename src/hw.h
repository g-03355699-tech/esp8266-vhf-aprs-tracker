#pragma once
#include <Arduino.h>

enum ButtonEvent { BTN_NONE, BTN_SHORT, BTN_LONG };

void hwBegin();
bool buttonHeldAtBoot();
ButtonEvent buttonPoll();   // panggil setiap loop
float batteryRead();        // volt, sudah dikalibrasi
