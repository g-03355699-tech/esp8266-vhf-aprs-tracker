#pragma once
#include <Arduino.h>

#define KISS_FEND  0xC0
#define KISS_FESC  0xDB
#define KISS_TFEND 0xDC
#define KISS_TFESC 0xDD

// Tulis bingkai data KISS (port 0) ke stream. Pulangkan jumlah bait ditulis.
size_t kissEncode(uint8_t* out, size_t max, const uint8_t* data, size_t len);
void kissSend(Stream& s, const uint8_t* data, size_t len);

class KissDecoder {
 public:
  // Suap satu bait. true bila satu bingkai data lengkap sedia di frame()/frameLen().
  bool feed(uint8_t b);
  const uint8_t* frame() const { return out_; }
  size_t frameLen() const { return outLen_; }

 private:
  uint8_t buf_[330];
  uint8_t out_[330];
  size_t len_ = 0;
  size_t outLen_ = 0;
  bool inFrame_ = false;
  bool esc_ = false;
};
