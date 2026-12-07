#include "display.h"
#include <U8g2lib.h>
#include <Wire.h>
#include "pins.h"
#include "config.h"
#include "state.h"

// SH1106 1.3". Jika cip SSD1306, tukar kepada U8G2_SSD1306_128X64_NONAME_F_HW_I2C.
static U8G2_SH1106_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE, PIN_OLED_SCL, PIN_OLED_SDA);

// Susun atur gaya LoRa APRS Tracker (CA2RXU):
//   header besar (callsign) + ikon simbol 16x16 kanan atas
//   garisan berganda y=16,17
//   5 baris teks kecil, baseline 27/36/45/54/63
#define FONT_HEADER u8g2_font_9x15B_tf
#define FONT_BODY   u8g2_font_6x10_tf
static const uint8_t ROW_Y[5] = {27, 36, 45, 54, 63};

// Ikon kereta 16x16 (XBM), dilukis sendiri
static const uint8_t ICON_CAR[] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xE0, 0x07, 0x10, 0x09,
  0x08, 0x11, 0x04, 0x21, 0xFE, 0x7F, 0xFF, 0xFF, 0xFF, 0xFF, 0xE7, 0xE7,
  0x24, 0x24, 0x18, 0x18, 0x00, 0x00, 0x00, 0x00};

void displayBegin() {
  oled.begin();
  oled.setFont(FONT_BODY);
}

void displayBoot(const char* line) {
  oled.clearBuffer();
  oled.setFont(FONT_HEADER);
  oled.drawStr(0, 13, " VHF APRS");
  oled.drawHLine(0, 16, 128);
  oled.drawHLine(0, 17, 128);
  oled.setFont(FONT_BODY);
  oled.drawStr(0, ROW_Y[0], "    (TRACKER)");
  oled.drawStr(0, ROW_Y[1], "   144.390 MHz");
  oled.drawStr(0, ROW_Y[3], line);
  char b[24];
  snprintf(b, sizeof(b), "  %s  v%s", cfg.callsign, FW_VERSION);
  oled.drawStr(0, ROW_Y[4], b);
  oled.sendBuffer();
}

// Ikon kanan atas: [TX] semasa hantar, ikon kereta, atau aksara simbol dalam kotak
static void drawSymbol() {
  const int x = 128 - 16;
  if (millis() < st.txFlashUntil) {
    oled.drawBox(x - 4, 0, 20, 15);
    oled.setDrawColor(0);
    oled.setFont(FONT_BODY);
    oled.drawStr(x - 1, 11, "TX");
    oled.setDrawColor(1);
    return;
  }
  if (cfg.symTable == '/' && cfg.symCode == '>') {
    oled.drawXBMP(x, 0, 16, 16, ICON_CAR);
  } else {
    char s[2] = {cfg.symCode, 0};
    oled.drawFrame(x, 1, 15, 14);
    oled.setFont(FONT_BODY);
    oled.drawStr(x + 4, 11, s);
  }
}

static void frame(const char* title, bool withSymbol) {
  oled.setFont(FONT_HEADER);
  oled.drawStr(0, 13, title);
  if (withSymbol) drawSymbol();
  oled.drawHLine(0, 16, 128);
  oled.drawHLine(0, 17, 128);
  oled.setFont(FONT_BODY);
}

static void row(uint8_t i, const char* s) { oled.drawStr(0, ROW_Y[i], s); }

// Grid locator Maidenhead 8 aksara, cth. OJ03ab12
static void maidenhead(double lat, double lon, char* out) {
  lon += 180.0;
  lat += 90.0;
  out[0] = 'A' + (int)(lon / 20);
  out[1] = 'A' + (int)(lat / 10);
  out[2] = '0' + (int)(fmod(lon, 20) / 2);
  out[3] = '0' + (int)fmod(lat, 10);
  double lonR = fmod(lon, 2) * 12.0;   // subsquare 5' lon
  double latR = fmod(lat, 1) * 24.0;   // subsquare 2.5' lat
  out[4] = 'a' + (int)lonR;
  out[5] = 'a' + (int)latR;
  out[6] = '0' + (int)(fmod(lonR, 1) * 10);
  out[7] = '0' + (int)(fmod(latR, 1) * 10);
  out[8] = 0;
}

static char hdopMark() {
  if (st.hdop <= 2.0f) return '+';
  if (st.hdop <= 5.0f) return '-';
  return 'X';
}

static void screenMain() {
  char title[16], b[32];
  snprintf(title, sizeof(title), "%s-%u", cfg.callsign, cfg.ssid);
  frame(title, true);

  // 1: tarikh & masa tempatan
  if (st.timeValid)
    snprintf(b, sizeof(b), "%04u-%02u-%02u  %02u:%02u:%02u", st.year, st.month, st.day,
             st.hour, st.minute, st.second);
  else
    snprintf(b, sizeof(b), "\?\?\?\?-\?\?-\?\?  \?\?:\?\?:\?\?");
  row(0, b);

  // 2: bergilir setiap 5 s — lat/lon atau locator + jalur — diikuti satelit + HDOP
  char left[20];
  if (st.sats == 0 && !st.fix) {
    snprintf(left, sizeof(left), "WAITING FOR GPS:");
  } else if ((millis() / 5000) % 2 == 0) {
    snprintf(left, sizeof(left), "%.4f %.4f", st.lat, st.lon);
  } else {
    char loc[9];
    maidenhead(st.lat, st.lon, loc);
    snprintf(left, sizeof(left), "%s VHF", loc);
  }
  snprintf(b, sizeof(b), "%-18.18s%2u%c", left, st.sats, st.fix ? hdopMark() : 'X');
  row(1, b);

  // 3: ketinggian, kelajuan, haluan
  int spd = (int)lroundf(st.speedKmh);
  if (spd < 1)
    snprintf(b, sizeof(b), "A=%4ldm %3dkm/h  ---", st.altM, spd);
  else
    snprintf(b, sizeof(b), "A=%4ldm %3dkm/h  %03d", st.altM, spd, st.course);
  row(2, b);

  // 4: stesen terakhir diterima
  snprintf(b, sizeof(b), "LAST Rx = %s", st.lastRx.valid ? st.lastRx.call : "---");
  row(3, b);

  // 5: bateri + kiraan ke beacon seterusnya
  if (st.nextBeaconS >= 0)
    snprintf(b, sizeof(b), "Bat %5.2fV  Bcn %3lds", st.battV, (long)st.nextBeaconS);
  else
    snprintf(b, sizeof(b), "Battery: %.2fV", st.battV);
  row(4, b);
}

static const char* const DIRS[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
static const char* dirName(int deg) { return DIRS[((deg + 22) % 360) / 45]; }

static void screenRx() {
  char b[32];
  frame("LAST Rx", false);
  if (!st.lastRx.valid) {
    row(1, "  Belum terima paket");
    snprintf(b, sizeof(b), "Jumlah RX: %lu", (unsigned long)st.rxCount);
    row(4, b);
    return;
  }
  row(0, st.lastRx.call);
  if (st.lastRx.hasPos && st.fix) {
    snprintf(b, sizeof(b), "Jarak: %.1f km", st.lastRx.distKm);
    row(1, b);
    snprintf(b, sizeof(b), "Arah : %03d %s", st.lastRx.bearing, dirName(st.lastRx.bearing));
    row(2, b);
  } else {
    row(1, st.lastRx.hasPos ? "Jarak: perlu fix" : "Tiada kedudukan");
  }
  uint32_t age = (millis() - st.lastRx.ms) / 1000;
  if (age < 3600) snprintf(b, sizeof(b), "%lum %lus lalu", (unsigned long)age / 60, (unsigned long)age % 60);
  else snprintf(b, sizeof(b), "%luj lalu", (unsigned long)age / 3600);
  row(3, b);
  snprintf(b, sizeof(b), "Jumlah RX: %lu", (unsigned long)st.rxCount);
  row(4, b);
}

static void screenSys() {
  char b[32];
  frame("SISTEM", false);
  row(0, st.apMode ? "WiFi: AP " AP_SSID : "WiFi: STA");
  snprintf(b, sizeof(b), "IP: %s", st.ip);
  row(1, b);
  snprintf(b, sizeof(b), "Battery: %.2fV", st.battV);
  row(2, b);
  snprintf(b, sizeof(b), "TX:%lu  RX:%lu", (unsigned long)st.txCount, (unsigned long)st.rxCount);
  row(3, b);
  snprintf(b, sizeof(b), "v%s  up %luj%02lum", FW_VERSION, (unsigned long)(millis() / 3600000UL),
           (unsigned long)((millis() / 60000UL) % 60));
  row(4, b);
}

void displayUpdate() {
  oled.clearBuffer();
  switch (st.screen) {
    case 1: screenRx(); break;
    case 2: screenSys(); break;
    default: screenMain(); break;
  }
  oled.sendBuffer();
}
