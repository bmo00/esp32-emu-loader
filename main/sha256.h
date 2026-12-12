// SHA-256, for the fingerprints and the checks of app images. On the board it is the one of
// mbedTLS, which uses the SHA accelerator of the ESP32 (CONFIG_MBEDTLS_HARDWARE_SHA); the tests on a
// computer use the plain C++ one. Both give the same digest.
#pragma once
#include <stddef.h>
#include <stdint.h>
#ifdef ESP_PLATFORM
#include "mbedtls/sha256.h"
#endif

class Sha256 {
public:
  Sha256();
  ~Sha256();
  // The accelerator keeps the state of a digest in progress: an object is not copied, but reset
  Sha256(Sha256 const &) = delete;
  Sha256 & operator=(Sha256 const &) = delete;
  void reset();  // a new digest; also lets the accelerator go
  void update(const void * data, size_t len);
  void final(uint8_t digest[32]);

private:
#ifdef ESP_PLATFORM
  mbedtls_sha256_context ctx;
#else
  void block(const uint8_t * p);
  uint32_t h[8];
  uint64_t bits;
  uint8_t buf[64];
  size_t used;
#endif
};
