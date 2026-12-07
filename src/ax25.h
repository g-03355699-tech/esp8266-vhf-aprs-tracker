#pragma once
#include <Arduino.h>

#define AX25_MAX_DIGIS 8

// Bina bingkai AX.25 UI tanpa FCS (VP-Digi tambah FCS).
// path: "WIDE1-1,WIDE2-1" atau "". Pulangkan panjang, 0 jika gagal.
size_t ax25Encode(uint8_t* out, size_t max, const char* dest, const char* srcCall,
                  uint8_t srcSsid, const char* path, const char* info);

struct Ax25Frame {
  char src[12];
  char dst[12];
  char path[100];
  const uint8_t* info;
  size_t infoLen;
};

// Nyahkod bingkai UI (tanpa FCS). false jika bukan bingkai UI sah.
bool ax25Decode(const uint8_t* in, size_t len, Ax25Frame& f);

// Format TNC2: SRC>DST,PATH:info
void ax25ToTnc2(const Ax25Frame& f, char* out, size_t n);
