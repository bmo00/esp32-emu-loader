// SHA-256 in plain C++, for the fingerprints and the checks of app images.
#pragma once
#include <stddef.h>
#include <stdint.h>

class Sha256 {
public:
  Sha256();
  void update(const void * data, size_t len);
  void final(uint8_t digest[32]);
private:
  void block(const uint8_t * p);
  uint32_t h[8];
  uint64_t bits;
  uint8_t buf[64];
  size_t used;
};
