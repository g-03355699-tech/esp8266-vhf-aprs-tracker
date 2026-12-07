#pragma once
#include <Arduino.h>

void webBegin(bool forceAp);   // WiFi + web server + OTA + mDNS
void webLoop();
