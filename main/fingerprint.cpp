#include "fingerprint.h"

#include "versions.h"
#ifdef ESP_PLATFORM
#include "esp_timer.h"

#include "logger.h"
#endif
#include <atomic>
#include <deque>
#include <new>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "firmware_db.inc"  // DB_REVISION and DB[]: the list built in (tools/firmware.db)

#define CACHE CACHE_DIR "/fingerprints.cache"

// ---- SHA-256 (FIPS 180-4)
// ---- The list of the card: only its lines that the built-in list does not have, or has otherwise
// (a few KB), and every entry of both in order for those who go through all of them
struct CardList {
  uint32_t revision = 0;
  int lines = 0;
  std::deque<std::string> texts;  // the emulators and versions of `extra` (a deque does not move them)
  std::vector<DbEntry> extra;
  std::vector<const DbEntry *> all;
};
static std::atomic<CardList *> card(nullptr);
// The lists used before: kept, as versions found before may point into them (a few KB each, and only a
// list sent or downloaded in this session replaces one). A pointer to the vector that keeps each
// list used before (never destroyed, like them: not even when the program ends)
static std::vector<CardList *> * retired = nullptr;
static void retire(CardList * next) {
  CardList * before = card.exchange(next);
  if (!before) return;
  if (!retired) retired = new (std::nothrow) std::vector<CardList *>;
  if (retired) retired->push_back(before);
}

static const int BUILT_IN = sizeof(DB) / sizeof(DB[0]);

int dbCount() {
  CardList * c = card;
  return c ? (int)c->all.size() : BUILT_IN;
}
DbEntry const & dbEntry(int i) {
  CardList * c = card;
  return c ? *c->all[i] : DB[i];
}

const DbEntry * dbFind(const uint8_t sha[32]) {
  CardList * c = card;
  if (c)
    for (auto const & e : c->extra)
      if (memcmp(e.sha, sha, 32) == 0) return &e;
  for (auto const & e : DB)
    if (memcmp(e.sha, sha, 32) == 0) return &e;
  return nullptr;
}

uint32_t dbBuiltInRevision() { return DB_REVISION; }
uint32_t dbRevision() {
  CardList * c = card;
  return c ? c->revision : DB_REVISION;
}
int dbLines() { return dbCount(); }
bool dbFromCard() { return card != nullptr; }

static bool hexDigest(const char * s, size_t n, uint8_t out[32]) {
  if (n != 64) return false;
  for (int i = 0; i < 32; ++i) {
    unsigned v = 0;
    for (int k = 0; k < 2; ++k) {
      char ch = s[i * 2 + k];
      int d = ch >= '0' && ch <= '9'   ? ch - '0'
              : ch >= 'a' && ch <= 'f' ? ch - 'a' + 10
              : ch >= 'A' && ch <= 'F' ? ch - 'A' + 10
                                       : -1;
      if (d < 0) return false;
      v = v * 16 + d;
    }
    out[i] = v;
  }
  return true;
}

// The names of the columns, as tools/make_db.py writes them
static int indexOf(std::string const & name, std::initializer_list<const char *> names) {
  int i = 0;
  for (const char * n : names) {
    if (name == n) return i;
    ++i;
  }
  return -1;
}

static int needsOf(std::string const & text) {
  if (text.empty()) return -1;
  static const struct {
    const char * name;
    int feature;
  } NEEDS[] = { { "psram", FEATURE_NEEDS_PSRAM },    { "zxplus", FEATURE_MCP_KEYBOARD },
                { "bluetooth", FEATURE_BLUETOOTH },  { "btslots", FEATURE_BT_SLOTS },
                { "spiffs", FEATURE_USES_SPIFFS },   { "db9", FEATURE_DB9_ADAPTER },
                { "rstbutton", FEATURE_RST_BUTTON }, { "btscanboot", FEATURE_BT_SCAN_BOOT } };
  int bits = 0;
  size_t p = 0;
  while (p <= text.size()) {
    size_t e = text.find('+', p);
    if (e == std::string::npos) e = text.size();
    std::string name = text.substr(p, e - p);
    p = e + 1;
    if (name == "none") continue;
    bool known = false;
    for (auto const & n : NEEDS)
      if (name == n.name) {
        bits |= n.feature;
        known = true;
      }
    if (!known) return -2;
  }
  return bits;
}

// One line of a list: "sha256,emulator,version,source,origin,stage,date,needs,layout"
static bool parseLine(std::string const & line, DbEntry & e, std::string & emulator, std::string & version) {
  std::vector<std::string> f;
  size_t p = 0;
  while (true) {
    size_t c = line.find(',', p);
    f.push_back(line.substr(p, c == std::string::npos ? std::string::npos : c - p));
    if (c == std::string::npos) break;
    p = c + 1;
  }
  while (f.size() < 9) f.push_back("");
  if (f.size() > 9 || !hexDigest(f[0].c_str(), f[0].size(), e.sha) || f[1].empty() || f[2].empty()) return false;
  emulator = f[1];
  version = f[2];
  int origin = indexOf(f[4], { "", "github", "patreon", "web", "private" });
  int stage = f[5].empty() ? versionKind(version) : indexOf(f[5], { "alpha", "beta", "prerelease", "rc", "release" });
  int needs = needsOf(f[7]);
  int layout = f[8].empty() ? -1 : indexOf(f[8], { "spiffs", "ok" });
  bool date = f[6].empty() || (f[6].size() == 8 && strspn(f[6].c_str(), "0123456789") == 8);
  if (origin < 0 || stage < 0 || needs < -1 || (!f[8].empty() && layout < 0) || !date ||
      (f[3] != "official" && f[3] != "known"))
    return false;
  e.official = f[3] == "official";
  e.origin = origin;
  e.stage = stage;
  e.date = f[6].empty() ? 0 : (uint32_t)strtoul(f[6].c_str(), nullptr, 10);
  e.needs = needs;
  e.layout = layout;
  return true;
}

static bool sameEntry(DbEntry const & a, DbEntry const & b) {
  return memcmp(a.sha, b.sha, 32) == 0 && strcmp(a.emulator, b.emulator) == 0 && strcmp(a.version, b.version) == 0 &&
         a.official == b.official && a.origin == b.origin && a.stage == b.stage && a.date == b.date &&
         a.needs == b.needs && a.layout == b.layout;
}

static const DbEntry * builtIn(const uint8_t sha[32]) {
  for (auto const & e : DB)
    if (memcmp(e.sha, sha, 32) == 0) return &e;
  return nullptr;
}

// Reads a list file; keep: the lines that differ from the built-in list go there
static bool readList(std::string const & path, DbFileInfo & info, CardList * keep) {
  info = DbFileInfo();
  FILE * f = fopen(path.c_str(), "rb");
  if (!f) {
    info.error = "not found";
    return false;
  }
  char buf[256];
  std::string line;
  int number = 0;
  bool ok = true;
  while (ok && fgets(buf, sizeof(buf), f)) {
    size_t n = strlen(buf);
    if (n && buf[n - 1] != '\n' && !feof(f)) {
      // longer than a line of an image: a comment (the columns are described in one), skipped to its end
      if (buf[0] != '#' || number == 0) {
        info.error = "line " + std::to_string(number + 1) + " too long";
        ok = false;
        break;
      }
      int c;
      while ((c = fgetc(f)) != EOF && c != '\n') continue;
      ++number;
      continue;
    }
    while (n && (buf[n - 1] == '\n' || buf[n - 1] == '\r')) buf[--n] = 0;
    line = buf;
    ++number;
    if (number == 1) {
      unsigned format = 0, revision = 0;
      if (sscanf(buf, "# esp32-emu-loader firmware.db format %u revision %u", &format, &revision) != 2) {
        info.error = "no header";
        ok = false;
      } else if ((info.format = format) != DB_FORMAT) {
        info.error = "format " + std::to_string(format);
        ok = false;
      }
      info.revision = revision;
      continue;
    }
    if (line.empty() || line[0] == '#') continue;
    DbEntry e = {};
    std::string emulator, version;
    if (!parseLine(line, e, emulator, version)) {
      info.error = "line " + std::to_string(number) + " not valid";
      ok = false;
      break;
    }
    ++info.lines;
    e.emulator = emulator.c_str();
    e.version = version.c_str();
    const DbEntry * same = builtIn(e.sha);
    if (same && sameEntry(*same, e)) continue;
    ++info.differ;
    if (keep) {
      keep->texts.push_back(emulator);
      e.emulator = keep->texts.back().c_str();
      keep->texts.push_back(version);
      e.version = keep->texts.back().c_str();
      keep->extra.push_back(e);
    }
  }
  fclose(f);
  if (ok && !info.lines) {
    info.error = "empty";
    ok = false;
  }
  return ok;
}

bool dbCheckFile(std::string const & path, DbFileInfo & info) { return readList(path, info, nullptr); }

void dbUseBuiltIn() { retire(nullptr); }

void dbStart() {
  DbFileInfo info;
  bool used = dbUseFile(DB_CARD, info);
#ifdef ESP_PLATFORM
  if (used)
    LOG("known images: the list of the card, revision %u (built in %u), %d lines, %d new or changed",
        (unsigned)info.revision, (unsigned)DB_REVISION, info.lines, info.differ);
  else if (info.error != "not found")
    LOG("known images: the list of the card is not used (%s, revision %u), the one built in is (%u)",
        info.error.c_str(), (unsigned)info.revision, (unsigned)DB_REVISION);
#else
  (void)used;
#endif
}

bool dbUseFile(std::string const & path, DbFileInfo & info) {
  CardList * next = new (std::nothrow) CardList;
  if (!next) {
    info.error = "no memory";
    return false;
  }
  if (!readList(path, info, next) || info.revision <= dbRevision()) {
    if (info.error.empty()) info.error = "not newer";
    delete next;
    return false;
  }
  next->revision = info.revision;
  next->lines = info.lines;
  // every entry: the built-in ones the card does not change, then those of the card
  for (auto const & e : DB) {
    bool changed = false;
    for (auto const & x : next->extra) changed = changed || memcmp(x.sha, e.sha, 32) == 0;
    if (!changed) next->all.push_back(&e);
  }
  for (auto const & x : next->extra) next->all.push_back(&x);
  retire(next);
  return true;
}

// firmware.json: {"format":1,"revision":2026121101,"lines":158,"size":17000,"sha256":"..."}
static bool jsonNumber(std::string const & s, const char * key, uint32_t & out) {
  std::string k = std::string("\"") + key + "\"";
  size_t p = s.find(k);
  if (p == std::string::npos) return false;
  p = s.find(':', p + k.size());
  if (p == std::string::npos) return false;
  ++p;
  while (p < s.size() && s[p] == ' ') ++p;
  if (p >= s.size() || s[p] < '0' || s[p] > '9') return false;
  out = (uint32_t)strtoul(s.c_str() + p, nullptr, 10);
  return true;
}

bool dbRemoteInfo(std::string const & json, DbRemote & out) {
  uint32_t format = 0, lines = 0;
  if (!jsonNumber(json, "format", format) || !jsonNumber(json, "revision", out.revision) ||
      !jsonNumber(json, "lines", lines) || !jsonNumber(json, "size", out.size))
    return false;
  out.format = format;
  out.lines = lines;
  size_t p = json.find("\"sha256\"");
  if (p == std::string::npos) return false;
  p = json.find('"', json.find(':', p) + 1);
  if (p == std::string::npos || p + 65 > json.size() || json[p + 65] != '"') return false;
  out.sha256 = json.substr(p + 1, 64);
  uint8_t d[32];
  return hexDigest(out.sha256.c_str(), 64, d);
}

// The version of a file name is the one of the database, maybe without its stage: "0.85" is "0.85 alpha"
static bool sameVersionName(std::string const & name, const char * known) {
  if (name == known) return true;
  std::string k(known);
  if (k.size() <= name.size() || k.compare(0, name.size(), name) != 0) return false;
  std::string rest = k.substr(name.size());
  return rest == " alpha" || rest == ".alpha" || rest == " beta" || rest == ".beta";
}

// What an image that needs `needs` (and whose table has SPIFFS) is on this board
static Fit fitOf(std::string const & emulator, int needs, bool spiffs, HostBoard const & board) {
  if (needs < 0) return FIT_UNKNOWN;
  if (spiffs && (needs & FEATURE_USES_SPIFFS)) return FIT_OLD_LAYOUT;
  if ((needs & FEATURE_NEEDS_PSRAM) && board.psramKB == 0) return FIT_NO_PSRAM;
  if (board.zxBoard && !readsZxKeyboard(emulator, needs, board.espectrumPlus)) return FIT_NO_KEYBOARD;
  return FIT_OK;
}

Fit versionFit(std::string const & emulator, std::string const & version, HostBoard const & board) {
  // every image of that version (the whole one and its app): what any of them needs
  int needs = -1;
  bool spiffs = false;
  for (int i = 0, n = dbCount(); i < n; ++i) {
    DbEntry const & d = dbEntry(i);
    if (emulator != d.emulator || d.needs < 0 || !sameVersionName(version, d.version)) continue;
    needs = needs < 0 ? d.needs : needs | d.needs;
    spiffs = spiffs || d.layout == COMPAT_SPIFFS;
  }
  return fitOf(emulator, needs, spiffs, board);
}

Fit fileFit(std::string const & emulator, std::string const & path, HostBoard const & board) {
  uint8_t sha[32];
  if (!cachedDigest(path, sha)) return FIT_UNKNOWN;
  const DbEntry * d = dbFind(sha);
  if (!d || emulator != d->emulator) return FIT_UNKNOWN;
  return fitOf(emulator, d->needs, d->layout == COMPAT_SPIFFS, board);
}

bool classify(Version const & v, const uint8_t sha[32]) {
  std::string emulator = emulatorKey(v.id);
  const DbEntry * e = dbFind(sha);
  v.dbVersion = nullptr;
  v.origin = ORIGIN_NONE;
  v.date = 0;
  v.stage = versionKind(v.version);  // from the name, unless the database knows the file
  if (e && emulator == e->emulator) {
    v.check = e->official ? CHECK_OFFICIAL : CHECK_KNOWN;
    v.dbVersion = e->version;
    v.origin = e->origin;
    v.date = e->date;
    v.stage = e->stage;
    // read once from the image itself by tools/make_db.py: not looked for again in the file (a zip
    // has to be unzipped for it, which does not fit next to Bluetooth without PSRAM)
    if (e->layout >= 0) v.compat = e->layout;
    if (e->needs >= 0) v.features = e->needs;
    return e->needs >= 0;
  }
  // a file in the wrong folder, or one whose name gives a version the database knows otherwise
  bool named = e != nullptr;
  for (int i = 0, n = dbCount(); i < n && !named; ++i)
    if (emulator == dbEntry(i).emulator && sameVersionName(v.version, dbEntry(i).version)) named = true;
  v.check = named ? CHECK_MISMATCH : CHECK_UNKNOWN;
  return false;
}

// ---- cache: one line per file, "<size> <mtime> <sha256> <path>"; later lines win
static bool stamp(std::string const & path, unsigned long & size, unsigned long & mtime) {
  struct stat st;
  if (stat(path.c_str(), &st) != 0) return false;
  size = st.st_size;
  mtime = st.st_mtime;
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

// Texts that tell what an image needs
static const struct {
  const char * text;
  int feature;
} MARKS[] = {
  { "Failed to init external RAM!", FEATURE_NEEDS_PSRAM },
  // ESP-IDF stops with this one too, where the image keeps variables in PSRAM: ESPectrum 1.5 pr4 and
  // later, MSPX, CPCESP 0.90 and later (a black screen on a board without it)
  { "needed for external .bss segment", FEATURE_NEEDS_PSRAM },
  { "MCP23017", FEATURE_MCP_KEYBOARD },
  { "Bluepad32", FEATURE_BLUETOOTH },
  { "btGP1MAC", FEATURE_BT_SLOTS },
  { "spiffs partition could not be found", FEATURE_USES_SPIFFS },
  { "Kbd / DB9 adapter", FEATURE_DB9_ADAPTER },
  { "rst_button", FEATURE_RST_BUTTON },
  { "btScanBoot", FEATURE_BT_SCAN_BOOT },
};
// Written with the features in the cache, times 256: the texts above were all looked for. Raise it
// when a text is added or what the cache holds is wrong: the images read before are read again once
static constexpr int MARKS_VERSION = 8;

void loadFingerprints(std::vector<Emulator> & list) {
  FILE * f = fopen(CACHE, "rb");
  if (!f) return;
  // Each version once: its key in the cache and the size and time of its file (one file for every
  // entry of a zip). Asked for at each line of the cache, with some 200 lines and 60 versions, they
  // were most of the time the card took to be read (1.7 s of 2.6 for the list of the web page).
  struct Ref {
    Version * version;
    std::string key;
    unsigned long size, mtime;
  };
  std::vector<Ref> refs;
  std::string file;
  unsigned long fileSize = 0, fileTime = 0;
  bool there = false;
  for (auto & m : list)
    for (auto & v : m.versions) {
      if (v.path != file) {
        file = v.path;
        there = stamp(file, fileSize, fileTime);
      }
      if (there) refs.push_back({ &v, v.key(), fileSize, fileTime });
    }
  setvbuf(f, nullptr, _IOFBF, 4096);  // whole sectors of the card, not the 128 bytes of the default
  char line[400];
  while (fgets(line, sizeof(line), f)) {
    // "<size> <mtime> <sha256> <features> <path>", read by hand: sscanf took a millisecond a line
    char *p = line, *end;
    unsigned long size = strtoul(p, &end, 10);
    if (end == p || *end != ' ') continue;
    unsigned long mtime = strtoul(p = end + 1, &end, 10);
    if (end == p || *end != ' ') continue;
    const char * hex = end + 1;
    if (strlen(hex) < 66 || hex[64] != ' ') continue;
    int features = (int)strtol(p = (char *)hex + 65, &end, 10);
    if (end == p || *end != ' ') continue;
    char * path = end + 1;
    size_t length = strlen(path);
    while (length && (path[length - 1] == '\n' || path[length - 1] == '\r')) path[--length] = 0;
    uint8_t sha[32];
    bool parsed = false;
    for (auto & r : refs) {
      if (r.size != size || r.mtime != mtime || r.key.size() != length || r.key != path) continue;
      if (!parsed && !fromHex(hex, sha)) break;
      parsed = true;
      Version & v = *r.version;
      if (!classify(v, sha)) v.features = features >> 8 == MARKS_VERSION ? features & 0xFF : -1;
    }
  }
  fclose(f);
  for (auto & m : list) sortByDate(m.versions);  // as published, now that the dates are known
}

bool cachedDigest(std::string const & path, uint8_t sha[32]) {
  unsigned long size, mtime;
  FILE * f = stamp(path, size, mtime) ? fopen(CACHE, "rb") : nullptr;
  if (!f) return false;
  bool found = false;
  char line[400];
  while (fgets(line, sizeof(line), f)) {
    // "<size> <mtime> <sha256> <features> <path>": the last line of the file wins, as in loadFingerprints
    char *p = line, *end;
    if (strtoul(p, &end, 10) != size || *end != ' ') continue;
    if (strtoul(p = end + 1, &end, 10) != mtime || *end != ' ') continue;
    const char * hex = end + 1;
    if (strlen(hex) < 66 || hex[64] != ' ') continue;
    strtol(p = (char *)hex + 65, &end, 10);
    if (end == p || *end != ' ') continue;
    char * name = end + 1;
    size_t length = strlen(name);
    while (length && (name[length - 1] == '\n' || name[length - 1] == '\r')) name[--length] = 0;
    if (path == name && fromHex(hex, sha)) found = true;
  }
  fclose(f);
  return found;
}

static void remember(Version const & v, const uint8_t sha[32], int features) {
  unsigned long size, mtime;
  if (!stamp(v.path, size, mtime)) return;
  mkdir(LOADER_DIR, 0777);
  mkdir(CACHE_DIR, 0777);
  FILE * f = fopen(CACHE, "ab");
  if (!f) return;
  fprintf(f, "%lu %lu ", size, mtime);
  for (int i = 0; i < 32; ++i) fprintf(f, "%02x", sha[i]);
  fprintf(f, " %d %s\n", features | MARKS_VERSION << 8, v.key().c_str());
  fclose(f);
}

// ---- worker
bool FingerprintWorker::skips(Version const & v) const {
  for (Version const * s : skipped)
    if (s == &v) return true;
  return false;
}

bool FingerprintWorker::idle(std::vector<Emulator> const & list) const {
  if (current) return false;
  for (auto const & m : list)
    for (auto const & v : m.versions)
      if ((v.check == CHECK_PENDING || v.features < 0) && !skips(v)) return false;
  return true;
}

// Texts looked for may span two pieces: the end of a piece stays before the next one
// TAIL: what is kept of a piece for the next one, longer than any text of MARKS
static const size_t TAIL = 64, PIECE = 4096;

void FingerprintWorker::stop() {
  sha.reset();  // lets the SHA accelerator go
  file.close();
  current = nullptr;
  delete[] buffer;
  buffer = nullptr;
}

Version const * FingerprintWorker::step(std::vector<Emulator> const & list, Version const * preferred, size_t budget) {
  if (!current) {
    auto pending = [this](Version const & v) { return (v.check == CHECK_PENDING || v.features < 0) && !skips(v); };
    if (preferred && pending(*preferred)) current = preferred;
    for (auto const & m : list)
      for (auto const & v : m.versions)
        if (!current && pending(v)) current = &v;
    if (!current) return nullptr;
    sha.reset();
#ifdef ESP_PLATFORM
    started = esp_timer_get_time();
#endif
    offset = 0;
    found = 0;
    tailLength = 0;
    buffer = new (std::nothrow) uint8_t[TAIL + PIECE];
    if (!buffer) {
      current = nullptr;
      return nullptr;
    }  // no memory now: tried again in a later step
    if (!file.open(current->path, current->entry)) {
      delete[] buffer;
      buffer = nullptr;
      if (file.noMemory)
        // not read: what it needs is not known, which is not the same as needing nothing
        skipped.push_back(current);
      else {
        current->check = CHECK_UNKNOWN;
        current->features = 0;
      }
      current = nullptr;
      return nullptr;
    }
  }
  // the digest is of the .bin, also when it is inside a zip
  size_t done = 0;
  bool error = false;
  while (done < budget && offset < file.size()) {
    uint32_t n = file.size() - offset < PIECE ? file.size() - offset : PIECE;
    uint8_t * piece = buffer + tailLength;  // read right after the end of the previous piece
    if (!file.read(offset, piece, n)) {
      error = true;
      break;
    }
    sha.update(piece, n);
    // the texts, also when one is split between two pieces
    uint8_t * joined = buffer;
    size_t total = tailLength + n;
    for (auto const & m : MARKS) {
      size_t len = strlen(m.text);
      if (found & m.feature) continue;
      for (size_t i = 0; i + len <= total; ++i)
        if (joined[i] == (uint8_t)m.text[0] && memcmp(joined + i, m.text, len) == 0) {
          found |= m.feature;
          break;
        }
    }
    tailLength = total < TAIL ? total : TAIL;
    memmove(buffer, joined + total - tailLength, tailLength);
    offset += n;
    done += n;
  }
  if (!error && offset < file.size()) return nullptr;  // more to read
  Version const * v = current;
  uint8_t digest[32];
  if (!error) sha.final(digest);  // before stop(), which resets the digest to let the accelerator go
  stop();
  if (error) {
    v->check = CHECK_UNKNOWN;
    v->features = 0;
    return v;
  }
#ifdef ESP_PLATFORM
  uint32_t ms = (esp_timer_get_time() - started) / 1000;
  LOG("fingerprint %s: %u KB in %u ms (%u KB/s)", v->id.c_str(), (unsigned)(offset / 1024), (unsigned)ms,
      (unsigned)(ms ? offset / ms * 1000 / 1024 : 0));
#endif
  if (!classify(*v, digest)) v->features = found;
  remember(*v, digest, found);
  return v;
}

void fingerprintFile(std::string const & emulator, std::string const & path) {
  std::vector<Emulator> list(1);
  list[0].key = emulator;
  std::string name = path.substr(path.rfind('/') + 1), stem = name.substr(0, name.rfind('.'));
  Version v = { emulator + "/" + stem, stem, path, STAGE_RELEASE, -1, CHECK_PENDING, nullptr, "", -1, 0, 0 };
  list[0].versions.push_back(v);
  FingerprintWorker worker;
  // a few hundred steps of 64 KB at most; a step without memory is tried again a few times
  for (int i = 0; i < 400 && !worker.idle(list); ++i) worker.step(list, &list[0].versions[0], 65536);
}
