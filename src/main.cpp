// ESP8266 VHF APRS Tracker — rujuk CLAUDE.md
// Copyright (C) 2026 Ibrahim Kadri (9M2IBR)
// SPDX-License-Identifier: GPL-3.0-or-later
#include <Arduino.h>
#include <SoftwareSerial.h>
#include <TinyGPSPlus.h>
#include "pins.h"
#include "config.h"
#include "state.h"
#include "ax25.h"
#include "kiss.h"
#include "aprs.h"
#include "beacon.h"
#include "hw.h"
#include "buzzer.h"
#include "display.h"
#include "web.h"

static SoftwareSerial gpsSerial;
static SoftwareSerial kissSerial;
static TinyGPSPlus gps;
static KissDecoder kissRx;
static SmartBeacon smart;

static uint32_t lastStatusMs = 0;
static uint32_t lastBattMs = 0;
static uint32_t lastDispMs = 0;
static uint32_t lastBeaconCheckMs = 0;
static int heldCourse = 0;

// ---------- TX ----------

static bool txAllowed(uint32_t now) {
  return !st.everTx || now - st.lastTxMs >= (uint32_t)cfg.minInterval * 1000UL;
}

static void hexDump(const char* tag, const uint8_t* d, size_t n) {
  Serial.printf("[%s] %u bait:", tag, (unsigned)n);
  for (size_t i = 0; i < n; i++) Serial.printf(" %02X", d[i]);
  Serial.println();
}

static bool transmit(const char* info) {
  uint8_t frame[300];
  size_t n = ax25Encode(frame, sizeof(frame), APRS_DEST, cfg.callsign, cfg.ssid, cfg.path, info);
  if (!n) {
    Serial.println("[TX] Gagal bina bingkai AX.25");
    return false;
  }
  kissSend(kissSerial, frame, n);
  hexDump("KISS TX", frame, n);

  char line[LOG_LEN];
  snprintf(line, sizeof(line), "%s-%u>%s%s%s:%s", cfg.callsign, cfg.ssid, APRS_DEST,
           cfg.path[0] ? "," : "", cfg.path, info);
  Serial.printf("[TX] %s\n", line);
  st.txLog.add(line);

  uint32_t now = millis();
  st.txCount++;
  st.lastTxMs = now;
  st.everTx = true;
  st.txFlashUntil = now + 1500;
  buzzerPlay(BUZZ_TX);
  return true;
}

static void sendPosition(uint32_t now) {
  PosData p;
  p.lat = st.lat;
  p.lon = st.lon;
  p.course = heldCourse;
  p.speedKn = st.speedKmh / 1.852f;
  p.altFt = lround(gps.altitude.isValid() ? gps.altitude.feet() : 0);

  char comment[64];
  if (cfg.battInComment && st.battV > 1.0f)
    snprintf(comment, sizeof(comment), "%s %.1fV", cfg.comment, st.battV);
  else
    snprintf(comment, sizeof(comment), "%s", cfg.comment);

  char info[128];
  if (!aprsPosition(info, sizeof(info), p, cfg.symTable, cfg.symCode, cfg.compressed,
                    cfg.sendAlt && gps.altitude.isValid(), comment))
    return;
  if (transmit(info)) smart.sent(now, heldCourse);
}

static void sendStatus(uint32_t now) {
  char text[80];
  if (cfg.battInStatus && st.battV > 1.0f)
    snprintf(text, sizeof(text), "%s Bat %.1fV", cfg.statusText, st.battV);
  else
    snprintf(text, sizeof(text), "%s", cfg.statusText);
  char info[96];
  if (aprsStatus(info, sizeof(info), text) && transmit(info)) lastStatusMs = now;
}

static void beaconTask(uint32_t now) {
  bool fixOk = st.fix;

  if (st.beaconRequest) {
    if (!fixOk) {
      Serial.println("[TX] Beacon manual dibatalkan: tiada fix GPS");
      st.txLog.add("(dibatalkan: tiada fix GPS)");
      buzzerPlay(BUZZ_ERROR);
      st.beaconRequest = false;
    } else if (txAllowed(now)) {
      st.beaconRequest = false;
      sendPosition(now);
      return;
    }
    // jika belum dibenarkan, tunggu hingga selang minimum tamat
  }

  if (fixOk && txAllowed(now) &&
      smart.due(now, st.speedKmh, heldCourse, gps.course.isValid())) {
    sendPosition(now);
    return;
  }

  if (cfg.statusInterval > 0 && txAllowed(now) &&
      now - lastStatusMs >= (uint32_t)cfg.statusInterval * 60000UL) {
    sendStatus(now);
  }
}

// ---------- RX ----------

static void handleRxFrame(const uint8_t* d, size_t n) {
  hexDump("KISS RX", d, n);
  Ax25Frame f;
  if (!ax25Decode(d, n, f)) {
    Serial.println("[RX] Bingkai tidak sah");
    return;
  }
  char line[LOG_LEN];
  ax25ToTnc2(f, line, sizeof(line));
  Serial.printf("[RX] %s\n", line);
  st.rxLog.add(line);
  st.rxCount++;

  LastRx& r = st.lastRx;
  r.valid = true;
  strncpy(r.call, f.src, sizeof(r.call) - 1);
  r.ms = millis();
  double lat, lon;
  r.hasPos = aprsParsePosition(f.info, f.infoLen, lat, lon);
  if (r.hasPos) {
    r.lat = lat;
    r.lon = lon;
    if (st.fix) {
      r.distKm = distanceKm(st.lat, st.lon, lat, lon);
      r.bearing = bearingDeg(st.lat, st.lon, lat, lon);
    }
  }
  buzzerPlay(BUZZ_RX);
}

// ---------- GPS ----------

// Hari sejak 1970-01-01 (algoritma Howard Hinnant)
static int32_t daysFromCivil(int y, unsigned m, unsigned d) {
  y -= m <= 2;
  int32_t era = (y >= 0 ? y : y - 399) / 400;
  unsigned yoe = (unsigned)(y - era * 400);
  unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + (int32_t)doe - 719468;
}

static void civilFromDays(int32_t z, uint16_t& y, uint8_t& m, uint8_t& d) {
  z += 719468;
  int32_t era = (z >= 0 ? z : z - 146096) / 146097;
  unsigned doe = (unsigned)(z - era * 146097);
  unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  int32_t yy = (int32_t)yoe + era * 400;
  unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  unsigned mp = (5 * doy + 2) / 153;
  d = doy - (153 * mp + 2) / 5 + 1;
  m = mp < 10 ? mp + 3 : mp - 9;
  y = yy + (m <= 2);
}

static void updateLocalTime() {
  st.timeValid = gps.date.isValid() && gps.time.isValid() && gps.date.year() >= 2024;
  if (!st.timeValid) return;
  int32_t days = daysFromCivil(gps.date.year(), gps.date.month(), gps.date.day());
  int32_t secs = (int32_t)gps.time.hour() * 3600 + gps.time.minute() * 60 + gps.time.second() +
                 (int32_t)cfg.tzOffset * 3600;
  while (secs < 0) { secs += 86400; days--; }
  while (secs >= 86400) { secs -= 86400; days++; }
  civilFromDays(days, st.year, st.month, st.day);
  st.hour = secs / 3600;
  st.minute = (secs % 3600) / 60;
  st.second = secs % 60;
}

static void updateGpsState() {
  st.fix = gps.location.isValid() && gps.location.age() < 2000;
  st.sats = gps.satellites.isValid() ? gps.satellites.value() : 0;
  st.hdop = gps.hdop.isValid() ? gps.hdop.hdop() : 99.9f;
  updateLocalTime();
  if (gps.location.isValid()) {
    st.lat = gps.location.lat();
    st.lon = gps.location.lng();
  }
  st.speedKmh = gps.speed.isValid() ? gps.speed.kmph() : 0;
  // Haluan hanya dipercayai bila bergerak
  if (gps.course.isValid() && st.speedKmh > 3.0f) heldCourse = ((int)lround(gps.course.deg())) % 360;
  st.course = heldCourse;
  st.altM = gps.altitude.isValid() ? lround(gps.altitude.meters()) : 0;
}

// ---------- setup / loop ----------

void setup() {
  Serial.begin(DEBUG_BAUD);
  Serial.println();
  Serial.printf("%s v%s\n", FW_NAME, FW_VERSION);

  bool forceAp = buttonHeldAtBoot();
  buzzerBegin();
  configLoad();

  displayBegin();
  displayBoot(forceAp ? "Mod AP dipaksa" : "Memulakan...");
  buzzerPlay(BUZZ_BOOT);

  gpsSerial.begin(GPS_BAUD, SWSERIAL_8N1, PIN_GPS_RX, -1, false, 256);
  kissSerial.begin(KISS_BAUD, SWSERIAL_8N1, PIN_KISS_RX, PIN_KISS_TX, false, 512);

  webBegin(forceAp);

  char b[32];
  snprintf(b, sizeof(b), "IP %s", st.ip);
  displayBoot(b);
  delay(2000);

  // Status pertama ~60 s selepas hidup
  lastStatusMs = millis() - (uint32_t)cfg.statusInterval * 60000UL + 60000UL;
  st.battV = batteryRead();
}

void loop() {
  uint32_t now = millis();

  while (gpsSerial.available()) gps.encode(gpsSerial.read());
  while (kissSerial.available()) {
    if (kissRx.feed(kissSerial.read())) handleRxFrame(kissRx.frame(), kissRx.frameLen());
  }

  switch (buttonPoll()) {
    case BTN_SHORT: st.screen = (st.screen + 1) % SCREEN_COUNT; lastDispMs = 0; break;
    case BTN_LONG:  st.beaconRequest = true; break;
    default: break;
  }

  if (now - lastBattMs >= 5000) {
    lastBattMs = now;
    st.battV = batteryRead();
  }

  if (now - lastBeaconCheckMs >= 250) {
    lastBeaconCheckMs = now;
    updateGpsState();
    beaconTask(now);
    st.nextBeaconS = st.fix ? smart.secondsToNext(now, st.speedKmh) : -1;
  }

  if (now - lastDispMs >= 500) {
    lastDispMs = now;
    displayUpdate();
  }

  buzzerLoop();
  webLoop();
  yield();
}
