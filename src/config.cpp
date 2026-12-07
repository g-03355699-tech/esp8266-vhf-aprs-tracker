#include "config.h"
#include <LittleFS.h>

Config cfg;
static const char* CFG_FILE = "/config.json";

static void copyStr(char* dst, size_t n, const char* src) {
  strncpy(dst, src ? src : "", n - 1);
  dst[n - 1] = 0;
}

void configDefaults(Config& c) {
  memset(&c, 0, sizeof(c));
  copyStr(c.callsign, sizeof(c.callsign), "9M2IBR");
  c.ssid = 9;
  c.symTable = '/';
  c.symCode = '>';
  copyStr(c.path, sizeof(c.path), "WIDE1-1,WIDE2-1");
  copyStr(c.comment, sizeof(c.comment), "ESP8266 VHF Tracker");
  copyStr(c.statusText, sizeof(c.statusText), "Tracker aktif");
  c.compressed = false;
  c.sendAlt = true;
  c.slowSpeed = 5;
  c.fastSpeed = 80;
  c.slowRate = 1800;
  c.fastRate = 120;
  c.turnMin = 28;
  c.turnSlope = 26;
  c.turnTime = 30;
  c.minInterval = 30;
  c.statusInterval = 30;
  c.battInComment = true;
  c.battInStatus = true;
  c.battCal = 1.0f;
  c.buzzEnabled = true;
  c.buzzTx = true;
  c.buzzRx = true;
  c.tzOffset = 8;
  copyStr(c.apPass, sizeof(c.apPass), "aprs1234");
  copyStr(c.otaPass, sizeof(c.otaPass), "aprs1234");
}

bool callsignValid(const char* s) {
  size_t n = strlen(s);
  if (n < 3 || n > 6) return false;
  bool digit = false;
  for (size_t i = 0; i < n; i++) {
    char ch = s[i];
    if (isdigit(ch)) digit = true;
    else if (!(ch >= 'A' && ch <= 'Z')) return false;
  }
  return digit;
}

static bool pathValid(const char* p) {
  // Kosong dibenarkan. Setiap elemen: CALL atau CALL-N, maks 8 elemen.
  if (!*p) return true;
  char buf[32];
  copyStr(buf, sizeof(buf), p);
  int count = 0;
  for (char* tok = strtok(buf, ","); tok; tok = strtok(nullptr, ",")) {
    if (++count > 8) return false;
    char* dash = strchr(tok, '-');
    size_t clen = dash ? (size_t)(dash - tok) : strlen(tok);
    if (clen < 1 || clen > 6) return false;
    for (size_t i = 0; i < clen; i++)
      if (!(isdigit(tok[i]) || (tok[i] >= 'A' && tok[i] <= 'Z'))) return false;
    if (dash) {
      int n = atoi(dash + 1);
      if (n < 0 || n > 15 || !isdigit(dash[1])) return false;
    }
  }
  return true;
}

static bool printableAscii(const char* s) {
  for (; *s; s++) if (*s < 0x20 || *s > 0x7E || *s == '|' || *s == '~') return false;
  return true;
}

static bool validate(const Config& c, String& err) {
  if (!callsignValid(c.callsign)) { err = "Callsign tidak sah"; return false; }
  if (c.ssid > 15) { err = "SSID mesti 0-15"; return false; }
  bool tableOk = c.symTable == '/' || c.symTable == '\\' ||
                 (c.symTable >= '0' && c.symTable <= '9') ||
                 (c.symTable >= 'A' && c.symTable <= 'Z');
  if (!tableOk) { err = "Jadual simbol tidak sah"; return false; }
  if (c.symCode < 0x21 || c.symCode > 0x7E) { err = "Kod simbol tidak sah"; return false; }
  if (!pathValid(c.path)) { err = "Laluan tidak sah"; return false; }
  if (!printableAscii(c.comment) || !printableAscii(c.statusText)) { err = "Komen/status ada aksara tidak sah"; return false; }
  if (c.minInterval < MIN_INTERVAL_FLOOR) { err = "Selang minimum sekurang-kurangnya 30 s"; return false; }
  if (c.slowSpeed >= c.fastSpeed) { err = "Kelajuan perlahan mesti < laju"; return false; }
  if (c.fastRate < c.minInterval || c.slowRate < c.fastRate) { err = "Kadar beacon tidak sah"; return false; }
  if (c.turnMin < 5 || c.turnTime < c.minInterval) { err = "Tetapan belok tidak sah"; return false; }
  if (c.battCal < 0.5f || c.battCal > 2.0f) { err = "Kalibrasi bateri 0.5-2.0"; return false; }
  if (c.tzOffset < -12 || c.tzOffset > 14) { err = "Zon masa -12 hingga +14"; return false; }
  if (strlen(c.apPass) < 8) { err = "Kata laluan AP min 8 aksara"; return false; }
  if (strlen(c.otaPass) < 4) { err = "Kata laluan OTA min 4 aksara"; return false; }
  return true;
}

void configToJson(const Config& c, JsonDocument& doc, bool withSecrets) {
  doc["callsign"] = c.callsign;
  doc["ssid"] = c.ssid;
  doc["symTable"] = String(c.symTable);
  doc["symCode"] = String(c.symCode);
  doc["path"] = c.path;
  doc["comment"] = c.comment;
  doc["statusText"] = c.statusText;
  doc["compressed"] = c.compressed;
  doc["sendAlt"] = c.sendAlt;
  doc["slowSpeed"] = c.slowSpeed;
  doc["fastSpeed"] = c.fastSpeed;
  doc["slowRate"] = c.slowRate;
  doc["fastRate"] = c.fastRate;
  doc["turnMin"] = c.turnMin;
  doc["turnSlope"] = c.turnSlope;
  doc["turnTime"] = c.turnTime;
  doc["minInterval"] = c.minInterval;
  doc["statusInterval"] = c.statusInterval;
  doc["battInComment"] = c.battInComment;
  doc["battInStatus"] = c.battInStatus;
  doc["battCal"] = c.battCal;
  doc["buzzEnabled"] = c.buzzEnabled;
  doc["buzzTx"] = c.buzzTx;
  doc["buzzRx"] = c.buzzRx;
  doc["tzOffset"] = c.tzOffset;
  doc["wifiSsid"] = c.wifiSsid;
  // Kata laluan tidak dihantar ke pelayar; medan kosong = kekalkan nilai lama.
  doc["wifiPass"] = withSecrets ? c.wifiPass : "";
  doc["apPass"] = withSecrets ? c.apPass : "";
  doc["otaPass"] = withSecrets ? c.otaPass : "";
}

template <typename T>
static void getNum(JsonVariantConst v, const char* key, T& out) {
  if (v[key].is<float>() || v[key].is<long>()) out = v[key].as<T>();
}
static void getBool(JsonVariantConst v, const char* key, bool& out) {
  if (v[key].is<bool>()) out = v[key].as<bool>();
}
static void getStr(JsonVariantConst v, const char* key, char* out, size_t n, bool keepIfEmpty = false) {
  if (!v[key].is<const char*>()) return;
  const char* s = v[key].as<const char*>();
  if (keepIfEmpty && !*s) return;
  copyStr(out, n, s);
}
static void getChar(JsonVariantConst v, const char* key, char& out) {
  if (v[key].is<const char*>()) {
    const char* s = v[key].as<const char*>();
    if (*s) out = s[0];
  }
}

static void loadFrom(JsonVariantConst v, Config& c) {
  getStr(v, "callsign", c.callsign, sizeof(c.callsign));
  for (char* p = c.callsign; *p; p++) *p = toupper(*p);
  getNum(v, "ssid", c.ssid);
  getChar(v, "symTable", c.symTable);
  getChar(v, "symCode", c.symCode);
  getStr(v, "path", c.path, sizeof(c.path));
  for (char* p = c.path; *p; p++) *p = toupper(*p);
  getStr(v, "comment", c.comment, sizeof(c.comment));
  getStr(v, "statusText", c.statusText, sizeof(c.statusText));
  getBool(v, "compressed", c.compressed);
  getBool(v, "sendAlt", c.sendAlt);
  getNum(v, "slowSpeed", c.slowSpeed);
  getNum(v, "fastSpeed", c.fastSpeed);
  getNum(v, "slowRate", c.slowRate);
  getNum(v, "fastRate", c.fastRate);
  getNum(v, "turnMin", c.turnMin);
  getNum(v, "turnSlope", c.turnSlope);
  getNum(v, "turnTime", c.turnTime);
  getNum(v, "minInterval", c.minInterval);
  getNum(v, "statusInterval", c.statusInterval);
  getBool(v, "battInComment", c.battInComment);
  getBool(v, "battInStatus", c.battInStatus);
  getNum(v, "battCal", c.battCal);
  getBool(v, "buzzEnabled", c.buzzEnabled);
  getBool(v, "buzzTx", c.buzzTx);
  getBool(v, "buzzRx", c.buzzRx);
  getNum(v, "tzOffset", c.tzOffset);
  getStr(v, "wifiSsid", c.wifiSsid, sizeof(c.wifiSsid));
  getStr(v, "wifiPass", c.wifiPass, sizeof(c.wifiPass), true);
  getStr(v, "apPass", c.apPass, sizeof(c.apPass), true);
  getStr(v, "otaPass", c.otaPass, sizeof(c.otaPass), true);
}

bool configSave() {
  JsonDocument doc;
  configToJson(cfg, doc, true);
  File f = LittleFS.open(CFG_FILE, "w");
  if (!f) return false;
  serializeJson(doc, f);
  f.close();
  return true;
}

bool configLoad() {
  configDefaults(cfg);
  if (!LittleFS.begin()) {
    LittleFS.format();
    if (!LittleFS.begin()) return false;
  }
  File f = LittleFS.open(CFG_FILE, "r");
  if (!f) return configSave();
  JsonDocument doc;
  DeserializationError e = deserializeJson(doc, f);
  f.close();
  if (e) return configSave();
  Config tmp = cfg;
  loadFrom(doc.as<JsonVariantConst>(), tmp);
  String err;
  if (validate(tmp, err)) cfg = tmp;
  else Serial.printf("[CFG] Fail tetapan rosak (%s), guna lalai\n", err.c_str());
  return true;
}

bool configApplyJson(JsonVariantConst v, String& err, bool& wifiChanged) {
  Config tmp = cfg;
  loadFrom(v, tmp);
  if (!validate(tmp, err)) return false;
  wifiChanged = strcmp(tmp.wifiSsid, cfg.wifiSsid) || strcmp(tmp.wifiPass, cfg.wifiPass) ||
                strcmp(tmp.apPass, cfg.apPass) || strcmp(tmp.otaPass, cfg.otaPass);
  cfg = tmp;
  if (!configSave()) { err = "Gagal simpan ke LittleFS"; return false; }
  return true;
}
