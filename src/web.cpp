#include "web.h"
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266HTTPUpdateServer.h>
#include <ESP8266mDNS.h>
#include <ArduinoOTA.h>
#include <ArduinoJson.h>
#include "config.h"
#include "state.h"
#include "web_page.h"
#include "display.h"

static ESP8266WebServer server(80);
static ESP8266HTTPUpdateServer updater;
static uint32_t rebootAt = 0;

static void startAp() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, cfg.apPass);
  st.apMode = true;
  strncpy(st.ip, WiFi.softAPIP().toString().c_str(), sizeof(st.ip) - 1);
  Serial.printf("[WIFI] Mod AP %s, IP %s\n", AP_SSID, st.ip);
}

static void handleStatus() {
  JsonDocument d;
  uint32_t now = millis();
  d["version"] = FW_VERSION;
  d["fix"] = st.fix;
  d["sats"] = st.sats;
  d["lat"] = st.lat;
  d["lon"] = st.lon;
  d["speed"] = st.speedKmh;
  d["course"] = st.course;
  d["alt"] = st.altM;
  d["batt"] = st.battV;
  d["next"] = st.nextBeaconS;
  d["txCount"] = st.txCount;
  d["rxCount"] = st.rxCount;
  d["ap"] = st.apMode;
  d["ip"] = st.ip;
  d["uptime"] = now / 1000;
  if (st.lastRx.valid) {
    JsonObject r = d["lastRx"].to<JsonObject>();
    r["call"] = st.lastRx.call;
    r["dist"] = (st.lastRx.hasPos && st.fix) ? st.lastRx.distKm : -1;
    r["brg"] = st.lastRx.bearing;
    r["age"] = (now - st.lastRx.ms) / 1000;
  }
  for (int which = 0; which < 2; which++) {
    LogRing& lr = which ? st.rxLog : st.txLog;
    JsonArray a = d[which ? "rx" : "tx"].to<JsonArray>();
    for (uint8_t i = 0; i < lr.count; i++) {
      uint32_t t;
      const char* line = lr.get(i, &t);
      JsonObject o = a.add<JsonObject>();
      o["t"] = line;
      o["age"] = (now - t) / 1000;
    }
  }
  String out;
  serializeJson(d, out);
  server.send(200, "application/json", out);
}

static void handleGetConfig() {
  JsonDocument d;
  configToJson(cfg, d, false);
  String out;
  serializeJson(d, out);
  server.send(200, "application/json", out);
}

static void handlePostConfig() {
  JsonDocument d;
  if (deserializeJson(d, server.arg("plain"))) {
    server.send(400, "text/plain", "JSON tidak sah");
    return;
  }
  String err;
  bool wifiChanged = false;
  if (!configApplyJson(d.as<JsonVariantConst>(), err, wifiChanged)) {
    server.send(400, "text/plain", err);
    return;
  }
  if (wifiChanged) {
    server.send(200, "text/plain", "Disimpan. Tetapan WiFi berubah, reboot dalam 2 saat...");
    rebootAt = millis() + 2000;
  } else {
    server.send(200, "text/plain", "Tetapan disimpan.");
  }
}

void webBegin(bool forceAp) {
  WiFi.persistent(false);
  WiFi.hostname(HOSTNAME);
  if (forceAp || !cfg.wifiSsid[0]) {
    startAp();
  } else {
    WiFi.mode(WIFI_STA);
    WiFi.begin(cfg.wifiSsid, cfg.wifiPass);
    displayBoot("Sambung WiFi...");
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) {
      delay(100);
    }
    if (WiFi.status() == WL_CONNECTED) {
      st.apMode = false;
      strncpy(st.ip, WiFi.localIP().toString().c_str(), sizeof(st.ip) - 1);
      Serial.printf("[WIFI] STA disambung, IP %s\n", st.ip);
    } else {
      Serial.println("[WIFI] Gagal sambung, tukar ke mod AP");
      startAp();
    }
  }

  MDNS.begin(HOSTNAME);

  ArduinoOTA.setHostname(HOSTNAME);
  ArduinoOTA.setPassword(cfg.otaPass);
  ArduinoOTA.onStart([]() { displayBoot("Kemas kini OTA..."); });
  ArduinoOTA.begin();

  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", INDEX_HTML); });
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/config", HTTP_GET, handleGetConfig);
  server.on("/api/config", HTTP_POST, handlePostConfig);
  server.on("/api/beacon", HTTP_POST, []() {
    st.beaconRequest = true;
    server.send(200, "text/plain", "Beacon dijadualkan.");
  });
  server.on("/api/reboot", HTTP_POST, []() {
    server.send(200, "text/plain", "Reboot...");
    rebootAt = millis() + 1000;
  });
  server.onNotFound([]() { server.send(404, "text/plain", "Tiada"); });
  updater.setup(&server, "/update", "admin", cfg.otaPass);
  server.begin();
  MDNS.addService("http", "tcp", 80);
}

void webLoop() {
  server.handleClient();
  ArduinoOTA.handle();
  MDNS.update();
  if (rebootAt && (int32_t)(millis() - rebootAt) >= 0) ESP.restart();
}
