// Firmware fingerprints: SHA-256 of each .bin compared with a database built into the loader
// (tools/firmware.db), or a newer one on the card (/.loader/firmware.db, from the WiFi mode), and what
// each image needs (FEATURE_*, catalog.h), found in its text in
// the same read. The results are cached on the card, and the work is done in small steps while
// the menu waits for keys. Plain C++, tested on the PC (tests/).
#pragma once
#include <stdint.h>
#include <string>
#include <vector>

#include "binfile.h"
#include "catalog.h"
#include "sha256.h"

// Where an image is published (the origin column of tools/firmware.db)
enum Origin { ORIGIN_NONE, ORIGIN_GITHUB, ORIGIN_PATREON, ORIGIN_WEB, ORIGIN_PRIVATE, ORIGIN_COUNT };

struct DbEntry {
  uint8_t sha[32];
  const char * emulator;
  const char * version;
  bool official;   // same file as the official download
  uint8_t origin;  // Origin
  uint8_t stage;   // Stage (catalog.h): alpha, beta, prerelease, release candidate or release
  uint32_t date;   // when it was published, yyyymmdd; 0 if not known
  int16_t needs;   // FEATURE_* of the image (catalog.h), read by tools/make_db.py; -1: not read
  int8_t layout;   // COMPAT_OK or COMPAT_SPIFFS, its partition table; -1: not read
};

const DbEntry * dbFind(const uint8_t sha[32]);

// The list of known images. Built in, and on the card (DB_CARD) when its revision is newer: the WiFi
// mode gets it from the web installer (updates.h), or it is sent from the web page.
#define DB_CARD LOADER_DIR "/firmware.db"
static constexpr int DB_FORMAT = 1;  // what this loader reads: tools/make_db.py FORMAT
// What a list file holds: its format and revision, how many lines, and how many the built-in list
// does not have or has otherwise; error: why it cannot be used
struct DbFileInfo {
  int format = 0;
  uint32_t revision = 0;
  int lines = 0, differ = 0;
  std::string error;
};
// Reads a list file and checks every line of it; false (and error) if it cannot be used
bool dbCheckFile(std::string const & path, DbFileInfo & info);
// Uses the list of the card (path) when it is good and newer than the one in use; true if it is used now.
// The list used before stays in memory (a few KB), as versions found before point into it.
bool dbUseFile(std::string const & path, DbFileInfo & info);
// Back to the list built in (the file of the card is the caller's to delete)
void dbUseBuiltIn();
// The list in use: its revision, lines, and whether it is the one of the card
uint32_t dbRevision();
uint32_t dbBuiltInRevision();
int dbLines();
bool dbFromCard();
// At start-up: the list of the card if it is newer, and a line of the log about it
void dbStart();
// What the web installer says of the list it publishes (firmware.json): format, revision, lines, size,
// SHA-256 in hex; false if the text is not that
struct DbRemote {
  int format = 0;
  uint32_t revision = 0;
  int lines = 0;
  uint32_t size = 0;
  std::string sha256;
};
bool dbRemoteInfo(std::string const & json, DbRemote & out);

// Whether a version suits a board, before its image is on the card (a version found on GitHub or in a
// web installer): what the database says of that version of the emulator. FIT_UNKNOWN: not in it.
enum Fit {
  FIT_OK,
  FIT_UNKNOWN,      // not in the database: never tried here, something may not work
  FIT_NO_PSRAM,     // it needs PSRAM and the board has none: it will not start
  FIT_NO_KEYBOARD,  // it does not read the keyboard of this board (a membrane): PS/2 or Bluetooth only
  FIT_OLD_LAYOUT    // partitions with SPIFFS that it uses: this loader cannot start it
};
Fit versionFit(std::string const & emulator, std::string const & version, HostBoard const & board);
// The same for a file on the card, by the fingerprint the cache has of it: a version already there is
// known by its image, whatever its name (old releases on GitHub give no SHA-256, and their names are not
// those of the database). FIT_UNKNOWN when the cache has not got it or the database does not know it.
Fit fileFit(std::string const & emulator, std::string const & path, HostBoard const & board);
// The SHA-256 the cache keeps of a file, if it is still the same file (size and time); false if none
bool cachedDigest(std::string const & path, uint8_t sha[32]);
// Every entry, for the web page (it recognises a file before sending it)
int dbCount();
DbEntry const & dbEntry(int i);
// The fingerprint of one file now (a file received over WiFi), cached as the worker does
void fingerprintFile(std::string const & emulator, std::string const & path);

// Sets check, dbVersion and origin of a version from its digest, and what it needs and its partition
// layout when the database has them. True then: the image need not be read for that
bool classify(Version const & v, const uint8_t sha[32]);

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
