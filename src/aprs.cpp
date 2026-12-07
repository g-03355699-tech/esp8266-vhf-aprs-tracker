#include "aprs.h"
#include <math.h>

static void fmtLat(char* o, double lat) {
  long m = lround(fabs(lat) * 6000.0);  // perseratus minit
  sprintf(o, "%02ld%02ld.%02ld%c", m / 6000, (m % 6000) / 100, m % 100, lat >= 0 ? 'N' : 'S');
}

static void fmtLon(char* o, double lon) {
  long m = lround(fabs(lon) * 6000.0);
  sprintf(o, "%03ld%02ld.%02ld%c", m / 6000, (m % 6000) / 100, m % 100, lon >= 0 ? 'E' : 'W');
}

static void base91(char* o, uint32_t v) {
  for (int i = 3; i >= 0; i--) {
    o[i] = (char)(v % 91 + 33);
    v /= 91;
  }
}

size_t aprsPosition(char* out, size_t n, const PosData& p, char symTable, char symCode,
                    bool compressed, bool withAlt, const char* comment) {
  bool moving = p.speedKn >= 1.0f;
  int k;
  if (!compressed) {
    char la[10], lo[11];
    fmtLat(la, p.lat);
    fmtLon(lo, p.lon);
    int crs = moving ? (p.course == 0 ? 360 : p.course) : 0;
    int spd = moving ? (int)lroundf(p.speedKn) : 0;
    if (spd > 999) spd = 999;
    k = snprintf(out, n, "!%s%c%s%c%03d/%03d", la, symTable, lo, symCode, crs, spd);
  } else {
    char t = symTable;
    if (t >= '0' && t <= '9') t = 'a' + (t - '0');  // overlay nombor -> a-j
    char yyyy[5] = {0}, xxxx[5] = {0};
    base91(yyyy, (uint32_t)lround(380926.0 * (90.0 - p.lat)));
    base91(xxxx, (uint32_t)lround(190463.0 * (180.0 + p.lon)));
    char c = 33, s = 33;
    if (moving) {
      c = (char)(((p.course % 360) / 4) + 33);
      int sv = (int)lround(log(p.speedKn + 1.0) / log(1.08));
      if (sv > 89) sv = 89;
      s = (char)(sv + 33);
    }
    // T: fix semasa (bit5), sumber RMC (bit4-3 = 11), asal perisian (010)
    char T = (char)(0x3A + 33);
    k = snprintf(out, n, "!%c%s%s%c%c%c%c", t, yyyy, xxxx, symCode, c, s, T);
  }
  if (k < 0 || (size_t)k >= n) return 0;
  if (withAlt) {
    long a = p.altFt;
    if (a < 0) k += snprintf(out + k, n - k, "/A=-%05ld", -a > 99999 ? 99999 : -a);
    else k += snprintf(out + k, n - k, "/A=%06ld", a > 999999 ? 999999 : a);
  }
  if ((size_t)k >= n) return 0;
  if (comment && *comment) {
    if (withAlt) out[k++] = ' ';
    k += snprintf(out + k, n - k, "%s", comment);
  }
  return (size_t)k < n ? (size_t)k : n - 1;
}

size_t aprsStatus(char* out, size_t n, const char* text) {
  int k = snprintf(out, n, ">%s", text);
  return (k > 0 && (size_t)k < n) ? (size_t)k : 0;
}

static int d2(const char* p) { return (p[0] - '0') * 10 + (p[1] - '0'); }

static bool parseUncompressed(const char* p, size_t len, double& lat, double& lon) {
  // DDMM.mmN/DDDMM.mmE
  if (len < 19) return false;
  char b[20];
  memcpy(b, p, 19);
  b[19] = 0;
  for (int i = 0; i < 19; i++) if (b[i] == ' ') b[i] = '0';  // ambiguiti kedudukan
  if (b[4] != '.' || b[14] != '.') return false;
  if (!(b[7] == 'N' || b[7] == 'S') || !(b[17] == 'E' || b[17] == 'W')) return false;
  static const uint8_t DIGITS[] = {0, 1, 2, 3, 5, 6, 9, 10, 11, 12, 13, 15, 16};
  for (uint8_t i : DIGITS)
    if (!isdigit(b[i])) return false;
  lat = d2(b) + (d2(b + 2) + d2(b + 5) / 100.0) / 60.0;
  lon = (b[9] - '0') * 100 + d2(b + 10) + (d2(b + 12) + d2(b + 15) / 100.0) / 60.0;
  if (b[7] == 'S') lat = -lat;
  if (b[17] == 'W') lon = -lon;
  return lat >= -90 && lat <= 90 && lon >= -180 && lon <= 180;
}

static bool parseCompressed(const char* p, size_t len, double& lat, double& lon) {
  if (len < 13) return false;
  uint32_t y = 0, x = 0;
  for (int i = 1; i <= 4; i++) {
    if (p[i] < 33 || p[i] > 123) return false;
    y = y * 91 + (p[i] - 33);
  }
  for (int i = 5; i <= 8; i++) {
    if (p[i] < 33 || p[i] > 123) return false;
    x = x * 91 + (p[i] - 33);
  }
  lat = 90.0 - y / 380926.0;
  lon = -180.0 + x / 190463.0;
  return lat >= -90 && lat <= 90 && lon >= -180 && lon <= 180;
}

bool aprsParsePosition(const uint8_t* info, size_t len, double& lat, double& lon) {
  if (len < 2) return false;
  const char* s = (const char*)info;
  size_t off;
  switch (s[0]) {
    case '!': case '=': off = 1; break;
    case '/': case '@': off = 8; break;  // ada cap masa 7 aksara
    default: return false;
  }
  if (len <= off) return false;
  const char* p = s + off;
  size_t rem = len - off;
  if (isdigit(p[0]) || p[0] == ' ') return parseUncompressed(p, rem, lat, lon);
  return parseCompressed(p, rem, lat, lon);
}

float distanceKm(double lat1, double lon1, double lat2, double lon2) {
  const double R = 6371.0, r = M_PI / 180.0;
  double dLat = (lat2 - lat1) * r, dLon = (lon2 - lon1) * r;
  double a = sin(dLat / 2) * sin(dLat / 2) +
             cos(lat1 * r) * cos(lat2 * r) * sin(dLon / 2) * sin(dLon / 2);
  return (float)(R * 2 * atan2(sqrt(a), sqrt(1 - a)));
}

int bearingDeg(double lat1, double lon1, double lat2, double lon2) {
  const double r = M_PI / 180.0;
  double y = sin((lon2 - lon1) * r) * cos(lat2 * r);
  double x = cos(lat1 * r) * sin(lat2 * r) - sin(lat1 * r) * cos(lat2 * r) * cos((lon2 - lon1) * r);
  int b = (int)lround(atan2(y, x) / r);
  return (b + 360) % 360;
}
