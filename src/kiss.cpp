#include "kiss.h"

size_t kissEncode(uint8_t* out, size_t max, const uint8_t* data, size_t len) {
  size_t k = 0;
  auto put = [&](uint8_t b) { if (k < max) out[k] = b; k++; };
  put(KISS_FEND);
  put(0x00);  // port 0, arahan data
  for (size_t i = 0; i < len; i++) {
    if (data[i] == KISS_FEND) { put(KISS_FESC); put(KISS_TFEND); }
    else if (data[i] == KISS_FESC) { put(KISS_FESC); put(KISS_TFESC); }
    else put(data[i]);
  }
  put(KISS_FEND);
  return k <= max ? k : 0;
}

void kissSend(Stream& s, const uint8_t* data, size_t len) {
  uint8_t buf[600];
  size_t n = kissEncode(buf, sizeof(buf), data, len);
  if (n) s.write(buf, n);
}

bool KissDecoder::feed(uint8_t b) {
  if (b == KISS_FEND) {
    bool done = false;
    // buf_[0] = bait arahan; hanya terima bingkai data (nibble rendah 0)
    if (inFrame_ && len_ > 1 && (buf_[0] & 0x0F) == 0x00) {
      outLen_ = len_ - 1;
      memcpy(out_, buf_ + 1, outLen_);
      done = true;
    }
    inFrame_ = true;
    len_ = 0;
    esc_ = false;
    return done;
  }
  if (!inFrame_) return false;
  if (esc_) {
    esc_ = false;
    if (b == KISS_TFEND) b = KISS_FEND;
    else if (b == KISS_TFESC) b = KISS_FESC;
  } else if (b == KISS_FESC) {
    esc_ = true;
    return false;
  }
  if (len_ < sizeof(buf_)) buf_[len_++] = b;
  else inFrame_ = false;  // terlalu panjang, buang
  return false;
}
