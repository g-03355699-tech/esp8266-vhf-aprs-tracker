#include "beacon.h"
#include "config.h"

uint32_t SmartBeacon::rateFor(float v) const {
  if (v <= cfg.slowSpeed) return cfg.slowRate;
  if (v >= cfg.fastSpeed) return cfg.fastRate;
  uint32_t r = (uint32_t)((float)cfg.fastRate * cfg.fastSpeed / v);
  return r > cfg.slowRate ? cfg.slowRate : r;
}

bool SmartBeacon::due(uint32_t now, float v, int course, bool courseValid) {
  if (first_) return true;  // beacon pertama sebaik fix diperoleh
  uint32_t elapsed = (now - lastMs_) / 1000;
  if (elapsed >= rateFor(v)) return true;

  // Corner pegging: hanya bila bergerak melebihi kelajuan perlahan
  if (courseValid && v > cfg.slowSpeed && elapsed >= cfg.turnTime) {
    int diff = abs(course - lastCourse_) % 360;
    if (diff > 180) diff = 360 - diff;
    float threshold = cfg.turnMin + cfg.turnSlope / v;
    if (diff > threshold) return true;
  }
  return false;
}

void SmartBeacon::sent(uint32_t now, int course) {
  lastMs_ = now;
  lastCourse_ = course;
  first_ = false;
}

int32_t SmartBeacon::secondsToNext(uint32_t now, float v) const {
  if (first_) return 0;
  int32_t left = (int32_t)rateFor(v) - (int32_t)((now - lastMs_) / 1000);
  return left < 0 ? 0 : left;
}
