#pragma once
#include <Arduino.h>

// SmartBeaconing: tentukan bila beacon kedudukan patut dihantar.
class SmartBeacon {
 public:
  // Panggil berkala. Pulangkan true jika beacon kedudukan patut dihantar sekarang.
  bool due(uint32_t nowMs, float speedKmh, int course, bool courseValid);
  // Panggil selepas beacon kedudukan dihantar.
  void sent(uint32_t nowMs, int course);
  // Saat hingga beacon berjadual seterusnya (anggaran).
  int32_t secondsToNext(uint32_t nowMs, float speedKmh) const;

 private:
  uint32_t rateFor(float speedKmh) const;
  uint32_t lastMs_ = 0;
  int lastCourse_ = 0;
  bool first_ = true;
};
