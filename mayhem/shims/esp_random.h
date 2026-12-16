// Host stand-in for ESP-IDF's esp_random.h, used only by the fuzz/test build of
// components/DigitalDoorKey (src/homekey/Profile.cpp, src/auth/AttestationAuth.cpp include it
// unconditionally). Randomness comes from libsodium, which the harnesses make deterministic.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <sodium/randombytes.h>
static inline void esp_fill_random(void *buf, size_t len) { randombytes_buf(buf, len); }
static inline uint32_t esp_random(void) { return randombytes_random(); }
