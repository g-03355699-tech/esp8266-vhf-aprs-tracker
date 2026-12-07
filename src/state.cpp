#include "state.h"

State st;

void LogRing::add(const char* s) {
  strncpy(line[head], s, LOG_LEN - 1);
  line[head][LOG_LEN - 1] = 0;
  ms[head] = millis();
  head = (head + 1) % LOG_SIZE;
  if (count < LOG_SIZE) count++;
}

const char* LogRing::get(uint8_t i, uint32_t* t) const {
  if (i >= count) return nullptr;
  uint8_t idx = (head + LOG_SIZE - 1 - i) % LOG_SIZE;
  if (t) *t = ms[idx];
  return line[idx];
}
