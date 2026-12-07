#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>

#define FW_VERSION   "1.0.0"
#define FW_NAME      "ESP8266 VHF Tracker"
#define APRS_DEST    "APZ100"   // awalan eksperimen APZ
#define HOSTNAME     "aprs-tracker"
#define AP_SSID      "APRS-Tracker"
#define MIN_INTERVAL_FLOOR 30   // saat, had bawah mutlak

struct Config {
  // Identiti
  char callsign[7];
  uint8_t ssid;
  char symTable;
  char symCode;
  char path[32];
  char comment[44];
  char statusText[48];
  // Format
  bool compressed;
  bool sendAlt;
  // SmartBeaconing
  uint16_t slowSpeed;     // km/j
  uint16_t fastSpeed;     // km/j
  uint16_t slowRate;      // s
  uint16_t fastRate;      // s
  uint8_t  turnMin;       // darjah
  uint8_t  turnSlope;
  uint16_t turnTime;      // s
  uint16_t minInterval;   // s
  // Status / bateri
  uint16_t statusInterval; // minit, 0 = tutup
  bool battInComment;
  bool battInStatus;
  float battCal;
  // Buzzer
  bool buzzEnabled;
  bool buzzTx;
  bool buzzRx;
  // Paparan
  int8_t tzOffset;   // jam, Malaysia = +8
  // Rangkaian
  char wifiSsid[33];
  char wifiPass[65];
  char apPass[65];
  char otaPass[33];
};

extern Config cfg;

void configDefaults(Config& c);
bool configLoad();
bool configSave();
void configToJson(const Config& c, JsonDocument& doc, bool withSecrets);
// Gabung JSON ke salinan cfg, validasi, kemudian simpan jika sah.
bool configApplyJson(JsonVariantConst v, String& err, bool& wifiChanged);
bool callsignValid(const char* s);
