#include "fingerprint.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static const DbEntry DB[] = {
#include "firmware_db.inc"
};

#define CACHE CACHE_DIR "/sha256.cache"

// ---- SHA-256 (FIPS 180-4)
static const uint32_t K[64] = {
  0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
  0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
  0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
  0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
  0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
  0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
  0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
  0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2,
};

static inline uint32_t rotr(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }

Sha256::Sha256() : h{ 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 },
                   bits(0), used(0) {}

void Sha256::block(const uint8_t * p) {
  uint32_t w[64];
  for (int i = 0; i < 16; ++i) w[i] = (uint32_t)p[i * 4] << 24 | p[i * 4 + 1] << 16 | p[i * 4 + 2] << 8 | p[i * 4 + 3];
  for (int i = 16; i < 64; ++i) {
    uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
    uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
    w[i] = w[i - 16] + s0 + w[i - 7] + s1;
  }
  uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], k = h[7];
  for (int i = 0; i < 64; ++i) {
    uint32_t t1 = k + (rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25)) + ((e & f) ^ (~e & g)) + K[i] + w[i];
    uint32_t t2 = (rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
    k = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
  }
  h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += k;
}

void Sha256::update(const void * data, size_t len) {
  const uint8_t * p = (const uint8_t *) data;
  bits += (uint64_t)len * 8;
  while (len) {
    size_t n = 64 - used < len ? 64 - used : len;
    memcpy(buf + used, p, n);
    used += n; p += n; len -= n;
    if (used == 64) { block(buf); used = 0; }
  }
}

void Sha256::final(uint8_t digest[32]) {
  uint64_t total = bits;
  uint8_t pad = 0x80;
  update(&pad, 1);
  pad = 0;
  while (used != 56) update(&pad, 1);
  uint8_t len[8];
  for (int i = 0; i < 8; ++i) len[i] = total >> (56 - i * 8);
  update(len, 8);
  for (int i = 0; i < 8; ++i)
    for (int j = 0; j < 4; ++j) digest[i * 4 + j] = h[i] >> (24 - j * 8);
}

// ---- database
const DbEntry * dbFind(const uint8_t sha[32]) {
  for (auto const & e : DB)
    if (memcmp(e.sha, sha, 32) == 0) return &e;
  return nullptr;
}

void classify(Version const & v, const uint8_t sha[32]) {
  std::string emulator = emulatorKey(v.id);
  const DbEntry * e = dbFind(sha);
  v.dbVersion = nullptr;
  if (e && emulator == e->emulator) {
    v.check = e->official ? CHECK_OFFICIAL : CHECK_KNOWN;
    v.dbVersion = e->version;
    return;
  }
  // a file in the wrong folder, or one whose name gives a version the database knows otherwise
  bool named = e != nullptr;
  for (auto const & d : DB)
    if (emulator == d.emulator && v.version == d.version) named = true;
  v.check = named ? CHECK_MISMATCH : CHECK_UNKNOWN;
}

// ---- cache: one line per file, "<size> <mtime> <sha256> <path>"; later lines win
static bool stamp(std::string const & path, unsigned long & size, unsigned long & mtime) {
  struct stat st;
  if (stat(path.c_str(), &st) != 0) return false;
  size = st.st_size; mtime = st.st_mtime;
  return true;
}

static bool fromHex(const char * s, uint8_t out[32]) {
  for (int i = 0; i < 32; ++i) {
    unsigned int b;
    if (sscanf(s + i * 2, "%2x", &b) != 1) return false;
    out[i] = b;
  }
  return true;
}

void loadFingerprints(std::vector<Emulator> & list) {
  FILE * f = fopen(CACHE, "rb");
  if (!f) return;
  char line[400];
  while (fgets(line, sizeof(line), f)) {
    unsigned long size, mtime;
    char hex[65];
    int used = 0;
    if (sscanf(line, "%lu %lu %64s %n", &size, &mtime, hex, &used) != 3 || !used) continue;
    std::string path = line + used;
    while (!path.empty() && (path.back() == '\n' || path.back() == '\r')) path.pop_back();
    uint8_t sha[32];
    if (!fromHex(hex, sha)) continue;
    for (auto & m : list)
      for (auto & v : m.versions) {
        unsigned long s, t;
        if (v.key() == path && stamp(v.path, s, t) && s == size && t == mtime) classify(v, sha);
      }
  }
  fclose(f);
}

static void remember(Version const & v, const uint8_t sha[32]) {
  unsigned long size, mtime;
  if (!stamp(v.path, size, mtime)) return;
  mkdir(LOADER_DIR, 0777);
  mkdir(CACHE_DIR, 0777);
  FILE * f = fopen(CACHE, "ab");
  if (!f) return;
  fprintf(f, "%lu %lu ", size, mtime);
  for (int i = 0; i < 32; ++i) fprintf(f, "%02x", sha[i]);
  fprintf(f, " %s\n", v.key().c_str());
  fclose(f);
}

// ---- worker
bool FingerprintWorker::idle(std::vector<Emulator> const & list) const {
  if (current) return false;
  for (auto const & m : list)
    for (auto const & v : m.versions)
      if (v.check == CHECK_PENDING) return false;
  return true;
}

void FingerprintWorker::stop() {
  file.close();
  current = nullptr;
}

Version const * FingerprintWorker::step(std::vector<Emulator> const & list, Version const * preferred, size_t budget) {
  if (!current) {
    if (preferred && preferred->check == CHECK_PENDING) current = preferred;
    for (auto const & m : list)
      for (auto const & v : m.versions)
        if (!current && v.check == CHECK_PENDING) current = &v;
    if (!current) return nullptr;
    sha = Sha256();
    offset = 0;
    if (!file.open(current->path, current->entry)) { current->check = CHECK_UNKNOWN; current = nullptr; return nullptr; }
  }
  // the digest is of the .bin, also when it is inside a zip
  static uint8_t chunk[4096];
  size_t done = 0;
  bool error = false;
  while (done < budget && offset < file.size()) {
    uint32_t n = file.size() - offset < sizeof(chunk) ? file.size() - offset : sizeof(chunk);
    if (!file.read(offset, chunk, n)) { error = true; break; }
    sha.update(chunk, n);
    offset += n;
    done += n;
  }
  if (!error && offset < file.size()) return nullptr;  // more to read
  Version const * v = current;
  stop();
  if (error) { v->check = CHECK_UNKNOWN; return v; }
  uint8_t digest[32];
  sha.final(digest);
  classify(*v, digest);
  remember(*v, digest);
  return v;
}
