#pragma once
#include <Arduino.h>

struct PosData {
  double lat;
  double lon;
  int course;      // darjah 0-359
  float speedKn;   // knot
  long altFt;      // kaki
};

// Laporan kedudukan tanpa masa ("!"). compressed = format base91.
size_t aprsPosition(char* out, size_t n, const PosData& p, char symTable, char symCode,
                    bool compressed, bool withAlt, const char* comment);

// Laporan status (">teks")
size_t aprsStatus(char* out, size_t n, const char* text);

// Parse kedudukan daripada medan info (!, =, /, @; biasa atau termampat).
bool aprsParsePosition(const uint8_t* info, size_t len, double& lat, double& lon);

float distanceKm(double lat1, double lon1, double lat2, double lon2);
int bearingDeg(double lat1, double lon1, double lat2, double lon2);
