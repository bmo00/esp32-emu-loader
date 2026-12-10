// Firmware fingerprints: SHA-256 of each .bin compared with a database built into the loader
// (tools/firmware_db.csv), and what each image needs (FEATURE_*, catalog.h), found in its text in
// the same read. The results are cached on the card, and the work is done in small steps while
// the menu waits for keys. Plain C++, tested on the PC (tests/).
#pragma once
#include <stdint.h>
#include <string>
#include <vector>

#include "binfile.h"
#include "catalog.h"
#include "sha256.h"

// Where an image is published (the origin column of tools/firmware_db.csv)
enum Origin { ORIGIN_NONE, ORIGIN_GITHUB, ORIGIN_PATREON, ORIGIN_WEB, ORIGIN_PRIVATE, ORIGIN_COUNT };

struct DbEntry {
  uint8_t sha[32];
  const char * emulator;
  const char * version;
  bool official;   // same file as the official download
  uint8_t origin;  // Origin
  uint8_t stage;   // Stage (catalog.h): alpha, beta, prerelease, release candidate or release
  uint32_t date;   // when it was published, yyyymmdd; 0 if not known
};

const DbEntry * dbFind(const uint8_t sha[32]);
// Every entry, for the web page (it recognises a file before sending it)
int dbCount();
DbEntry const & dbEntry(int i);
// The fingerprint of one file now (a file received over WiFi), cached as the worker does
void fingerprintFile(std::string const & emulator, std::string const & path);

// Sets check, dbVersion and origin of a version from its digest
void classify(Version const & v, const uint8_t sha[32]);

// Applies the cached digests of files that did not change since
void loadFingerprints(std::vector<Emulator> & list);

// Computes pending digests a piece at a time: the preferred version first, then the rest.
class FingerprintWorker {
public:
  FingerprintWorker() = default;
  FingerprintWorker(FingerprintWorker const &) = delete;
  FingerprintWorker & operator=(FingerprintWorker const &) = delete;
  ~FingerprintWorker() { stop(); }
  // Works for about 'budget' bytes. Returns the version finished in this step, or nullptr.
  Version const * step(std::vector<Emulator> const & list, Version const * preferred, size_t budget = 32768);
  bool idle(std::vector<Emulator> const & list) const;  // nothing left to do
  // Left for another start: no memory to unzip it now (without PSRAM, next to Bluetooth)
  bool skips(Version const & v) const;
  void stop();  // closes the open file (before flashing)
private:
  Version const * current = nullptr;
  std::vector<Version const *> skipped;
  BinFile file;
  uint32_t offset = 0;
  Sha256 sha;
#ifdef ESP_PLATFORM
  int64_t started = 0;  // when the file was opened, for the log
#endif
  int found = 0;               // FEATURE_* seen so far
  size_t tailLength = 0;       // end of the previous piece, kept at the start of the buffer
  uint8_t * buffer = nullptr;  // only while a file is hashed: tail, then the piece read
};
