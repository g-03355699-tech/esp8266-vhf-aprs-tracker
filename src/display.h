#pragma once
#include <Arduino.h>

#define SCREEN_COUNT 3   // 0 utama, 1 RX terakhir, 2 sistem

void displayBegin();
void displayBoot(const char* line);
void displayUpdate();
