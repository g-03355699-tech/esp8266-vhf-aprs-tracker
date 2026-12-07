#include "ax25.h"

static bool parseCallSsid(const char* s, char* call, uint8_t* ssid) {
  const char* dash = strchr(s, '-');
  size_t n = dash ? (size_t)(dash - s) : strlen(s);
  if (n < 1 || n > 6) return false;
  memcpy(call, s, n);
  call[n] = 0;
  *ssid = dash ? (uint8_t)atoi(dash + 1) : 0;
  return *ssid <= 15;
}

static void putAddr(uint8_t* o, const char* call, uint8_t ssid, bool last) {
  size_t n = strlen(call);
  for (size_t i = 0; i < 6; i++) {
    char ch = i < n ? (char)toupper(call[i]) : ' ';
    o[i] = (uint8_t)ch << 1;
  }
  o[6] = 0x60 | ((ssid & 0x0F) << 1) | (last ? 0x01 : 0x00);
}

size_t ax25Encode(uint8_t* out, size_t max, const char* dest, const char* srcCall,
                  uint8_t srcSsid, const char* path, const char* info) {
  char digis[AX25_MAX_DIGIS][7];
  uint8_t digiSsid[AX25_MAX_DIGIS];
  int nd = 0;

  char buf[64];
  strncpy(buf, path ? path : "", sizeof(buf) - 1);
  buf[sizeof(buf) - 1] = 0;
  for (char* tok = strtok(buf, ","); tok; tok = strtok(nullptr, ",")) {
    if (nd >= AX25_MAX_DIGIS) return 0;
    if (!parseCallSsid(tok, digis[nd], &digiSsid[nd])) return 0;
    nd++;
  }

  char dcall[7];
  uint8_t dssid;
  if (!parseCallSsid(dest, dcall, &dssid)) return 0;

  size_t infoLen = strlen(info);
  size_t need = 7 * (2 + nd) + 2 + infoLen;
  if (need > max) return 0;

  uint8_t* p = out;
  putAddr(p, dcall, dssid, false);           p += 7;
  putAddr(p, srcCall, srcSsid, nd == 0);     p += 7;
  for (int i = 0; i < nd; i++) {
    putAddr(p, digis[i], digiSsid[i], i == nd - 1);
    p += 7;
  }
  *p++ = 0x03;   // UI
  *p++ = 0xF0;   // tiada lapisan 3
  memcpy(p, info, infoLen);
  return need;
}

static void addrToStr(const uint8_t* a, char* out, bool showH) {
  int k = 0;
  for (int i = 0; i < 6; i++) {
    char ch = (char)(a[i] >> 1);
    if (ch != ' ') out[k++] = ch;
  }
  out[k] = 0;
  uint8_t ssid = (a[6] >> 1) & 0x0F;
  if (ssid) sprintf(out + k, "-%u", ssid);
  if (showH && (a[6] & 0x80)) strcat(out, "*");
}

bool ax25Decode(const uint8_t* in, size_t len, Ax25Frame& f) {
  f.path[0] = 0;
  size_t pos = 0;
  int idx = 0;
  bool last = false;
  while (!last) {
    if (pos + 7 > len || idx >= 2 + AX25_MAX_DIGIS) return false;
    const uint8_t* a = in + pos;
    last = a[6] & 0x01;
    if (idx == 0) addrToStr(a, f.dst, false);
    else if (idx == 1) addrToStr(a, f.src, false);
    else {
      char d[12];
      addrToStr(a, d, true);
      if (strlen(f.path) + strlen(d) + 2 >= sizeof(f.path)) return false;
      strcat(f.path, ",");
      strcat(f.path, d);
    }
    pos += 7;
    idx++;
  }
  if (idx < 2 || pos + 2 > len) return false;
  if (in[pos] != 0x03 || in[pos + 1] != 0xF0) return false;
  pos += 2;
  f.info = in + pos;
  f.infoLen = len - pos;
  return true;
}

void ax25ToTnc2(const Ax25Frame& f, char* out, size_t n) {
  int k = snprintf(out, n, "%s>%s%s:", f.src, f.dst, f.path);
  if (k < 0 || (size_t)k >= n) { out[n - 1] = 0; return; }
  for (size_t i = 0; i < f.infoLen && (size_t)k < n - 1; i++) {
    char ch = (char)f.info[i];
    out[k++] = (ch >= 0x20 && ch < 0x7F) ? ch : '.';
  }
  out[k] = 0;
}
