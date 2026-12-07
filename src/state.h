#pragma once
#include <Arduino.h>

#define LOG_SIZE 10
#define LOG_LEN  120

struct LogRing {
  char line[LOG_SIZE][LOG_LEN];
  uint32_t ms[LOG_SIZE];
  uint8_t head = 0;
  uint8_t count = 0;
  void add(const char* s);
  // i = 0 ialah entri terbaru
  const char* get(uint8_t i, uint32_t* t = nullptr) const;
};

struct LastRx {
  bool valid = false;
  char call[12] = {0};
  bool hasPos = false;
  double lat = 0, lon = 0;
  float distKm = 0;
  int bearing = 0;
  uint32_t ms = 0;
};

struct State {
  bool apMode = false;
  char ip[16] = "-";
  bool fix = false;
  uint8_t sats = 0;
  float hdop = 99.9f;
  bool timeValid = false;      // masa tempatan (UTC + tzOffset) dari GPS
  uint16_t year = 0;
  uint8_t month = 0, day = 0, hour = 0, minute = 0, second = 0;
  double lat = 0, lon = 0;
  float speedKmh = 0;
  int course = 0;
  long altM = 0;
  float battV = 0;
  uint32_t txCount = 0;
  uint32_t rxCount = 0;
  uint32_t lastTxMs = 0;
  bool everTx = false;
  int32_t nextBeaconS = -1;   // -1 = tiada fix
  uint32_t txFlashUntil = 0;
  bool beaconRequest = false;
  uint8_t screen = 0;
  LastRx lastRx;
  LogRing txLog;
  LogRing rxLog;
};

extern State st;
