#pragma once
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <cctype>
#include <cmath>
struct Stream { virtual size_t write(const uint8_t*, size_t n){return n;} };
