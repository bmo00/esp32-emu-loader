#include "catalog.h"
#include <ctype.h>
#include <stdlib.h>
#include <dirent.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <algorithm>
#include "binfile.h"

struct Known { const char * key; const char * title; const char * system; };  // key: also the folder name

static const Known KNOWN[] = {
  { "espectrum", "ESPectrum", "ZX Spectrum" },
  { "cpcesp",    "CPCESP",    "Amstrad CPC" },
  { "mspx",      "MSPX",      "MSX" },
};

static bool isSep(char c) { return c == '-' || c == '_' || c == '.' || c == ' '; }

static const Known * findKnown(const char * folder) {
  for (auto const & k : KNOWN)
    if (!strcasecmp(folder, k.key)) return &k;
  return nullptr;
}

// true if the file name starts with the emulator name
static bool hasPrefix(std::string const & stem, std::string const & key) {
  return strncasecmp(stem.c_str(), key.c_str(), key.size()) == 0;
}

std::string emulatorKey(std::string const & id) { return id.substr(0, id.find('/')); }

#define FIRMWARES FIRMWARES_DIR
static const char * const BASES[] = { FIRMWARES };

void createFolders() {
  mkdir(LOADER_DIR, 0777);
  mkdir(FIRMWARES, 0777);
  for (auto const & k : KNOWN) mkdir((std::string(FIRMWARES "/") + k.key).c_str(), 0777);
}

// Sortable form of a version such as "1.0rc1.hotfix1.villena" or "0.84.1 alpha"
struct Key {
  std::vector<unsigned long> release, pre;
  int stage;             // alpha 0, beta 1, pr 2, rc 3, final 4
  unsigned long hotfix;
};

static std::vector<unsigned long> numbers(const char * p) {
  std::vector<unsigned long> v;
  while (isdigit((unsigned char)*p)) {
    char * end;
    v.push_back(strtoul(p, &end, 10));
    p = end;
    if (*p == '.' && isdigit((unsigned char)p[1])) ++p;
  }
  return v;
}

static Key parseVersion(std::string s) {
  for (auto & c : s) c = tolower((unsigned char)c);
  Key k = { numbers(s.c_str()), {}, 4, 0 };
  static const char * const TAGS[] = { "alpha", "beta", "pr", "rc" };
  for (int i = 0; i < 4; ++i) {
    size_t p = s.find(TAGS[i]);
    if (p != std::string::npos) { k.stage = i; k.pre = numbers(s.c_str() + p + strlen(TAGS[i])); break; }
  }
  size_t h = s.find("hotfix");
  if (h != std::string::npos) k.hotfix = strtoul(s.c_str() + h + 6, nullptr, 10);
  return k;
}

bool releaseBefore(std::string const & version, const char * ref) {
  Key v = parseVersion(version);
  return !v.release.empty() && v.release < parseVersion(ref).release;
}

bool versionBefore(std::string const & version, const char * ref) {
  Key v = parseVersion(version), r = parseVersion(ref);
  if (v.release.empty()) return false;
  if (v.release != r.release) return v.release < r.release;
  if (v.stage != r.stage) return v.stage < r.stage;
  if (v.pre != r.pre) return v.pre < r.pre;
  return v.hotfix < r.hotfix;
}

bool sameReleaseLine(std::string const & a, std::string const & b) {
  std::vector<unsigned long> x = parseVersion(a).release, y = parseVersion(b).release;
  if (x.size() < 2 || y.size() < 2) return false;
  return x[0] == y[0] && x[1] == y[1];
}

static std::string versionOfStem(std::string const & key, std::string const & stem) {
  std::string version = stem;
  if (hasPrefix(stem, key) && stem.size() > key.size()) {
    size_t p = key.size();
    if (isSep(stem[p])) ++p;
    if (p < stem.size()) version = stem.substr(p);
  }
  return version;
}

std::string versionOfId(std::string const & id) {
  size_t slash = id.find('/');
  return slash == std::string::npos ? id : versionOfStem(id.substr(0, slash), id.substr(slash + 1));
}

static bool newer(Version const & a, Version const & b) {
  Key x = parseVersion(a.version), y = parseVersion(b.version);
  if (x.release != y.release) return x.release > y.release;
  if (x.stage != y.stage)     return x.stage > y.stage;
  if (x.pre != y.pre)         return x.pre > y.pre;
  if (x.hotfix != y.hotfix)   return x.hotfix > y.hotfix;
  // same version: the plain build goes before variants such as ".villena"
  if (a.version.size() != b.version.size()) return a.version.size() < b.version.size();
  return a.version < b.version;
}

// Old merged images (ESPectrum up to 1.0) have a SPIFFS partition, which this layout lacks
static bool hasNoSpiffs(Version const & v) {
  BinFile f;
  if (!f.open(v.path, v.entry)) return false;
  bool ok = true;
  uint8_t e[32];
  for (uint32_t o = 0x8000; o + 32 <= f.size() && f.read(o, e, 32) && e[0] == 0xAA && e[1] == 0x50; o += 32)
    if (e[2] == 0x01 && e[3] == 0x82) ok = false;
  return ok;
}

#define CACHE CACHE_DIR "/compat.cache"

static bool cacheDirty = false;

bool isCompatible(Version const & v) {
  if (v.compat < 0) {
    v.compat = hasNoSpiffs(v);
    cacheDirty = true;
  }
  return v.compat;
}

HostBoard hostBoard;

Problem problem(Version const & v) {
  if (!isCompatible(v)) return PROBLEM_LAYOUT;
  if (v.features < 0) return PROBLEM_NONE;  // not read yet
  if ((v.features & FEATURE_NEEDS_PSRAM) && hostBoard.psramKB == 0) return PROBLEM_PSRAM;
  if (hostBoard.espectrumPlus && !(v.features & FEATURE_MCP_KEYBOARD)) return PROBLEM_KEYBOARD;
  return PROBLEM_NONE;
}

// one line per file: "0 <path>" or "1 <path>"
static void loadCompatCache(std::vector<Emulator> & list) {
  FILE * f = fopen(CACHE, "rb");
  if (!f) return;
  char line[320];
  while (fgets(line, sizeof(line), f)) {
    std::string s = line;
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back();
    if (s.size() < 3 || (s[0] != '0' && s[0] != '1')) continue;
    for (auto & m : list)
      for (auto & v : m.versions)
        if (v.key() == s.substr(2)) v.compat = s[0] - '0';
  }
  fclose(f);
}

void saveCompatCache(std::vector<Emulator> const & list) {
  if (!cacheDirty) return;
  mkdir(LOADER_DIR, 0777);
  mkdir(CACHE_DIR, 0777);
  FILE * f = fopen(CACHE, "wb");
  if (!f) return;
  for (auto const & m : list)
    for (auto const & v : m.versions)
      if (v.compat >= 0) fprintf(f, "%d %s\n", v.compat, v.key().c_str());
  fclose(f);
  cacheDirty = false;
}

static bool endsWith(std::string const & s, const char * end) {
  size_t n = strlen(end);
  return s.size() > n && strcasecmp(s.c_str() + s.size() - n, end) == 0;
}

// name: file name of the .bin; entry: its name inside the zip, empty for a plain file
static void addVersion(Emulator & m, std::string const & path, std::string const & entry,
                       std::string const & name, bool readable) {
  std::string stem = name.substr(0, name.size() - 4);
  std::string id = m.key + "/" + stem;
  if (id.size() >= 64) return;  // must fit in the state record
  std::string version = versionOfStem(m.key, stem);
  // the id names the settings folder, so it must be unique
  for (auto const & v : m.versions)
    if (strcasecmp(v.id.c_str(), id.c_str()) == 0) return;
  m.versions.push_back({ id, version, path, (signed char) parseVersion(version).stage,
                         (signed char) (readable ? -1 : 0), CHECK_PENDING, nullptr, entry, -1 });
}

static void addFile(Emulator & m, std::string const & path, std::string const & name) {
  if (endsWith(name, ".bin")) { addVersion(m, path, "", name, true); return; }
  if (!endsWith(name, ".zip")) return;
  std::vector<ZipEntry> entries;
  if (!zipEntries(path, entries)) return;
  for (auto const & e : entries) {
    std::string base = e.name.substr(e.name.rfind('/') + 1);
    // entries the loader cannot decompress are listed as not compatible
    if (endsWith(base, ".bin")) addVersion(m, path, e.name, base, zipSupported(e));
  }
}

static void scanDir(Emulator & m, std::string const & dir, int depth) {
  DIR * d = opendir(dir.c_str());
  if (!d) return;
  std::vector<std::string> subdirs;
  while (dirent * e = readdir(d)) {
    if (e->d_name[0] == '.') continue;
    if (e->d_type == DT_DIR) subdirs.push_back(dir + "/" + e->d_name);
    else addFile(m, dir + "/" + e->d_name, e->d_name);
  }
  closedir(d);  // closed before recursing: few files can be open at once
  if (depth > 0)
    for (auto const & s : subdirs) scanDir(m, s, depth - 1);
}

int defaultVersion(Emulator const & e) {
  for (int i = 0; i < (int)e.versions.size(); ++i)
    if (e.versions[i].stage == STAGE_STABLE && bootable(e.versions[i])) return i;
  return 0;
}

std::vector<Emulator> scanCatalog() {
  std::vector<Emulator> list;
  for (const char * base : BASES) {
    std::vector<std::string> folders;
    DIR * d = opendir(base);
    if (!d) continue;
    while (dirent * e = readdir(d))
      if (e->d_name[0] != '.' && e->d_type == DT_DIR) folders.push_back(e->d_name);
    closedir(d);
    for (auto const & name : folders) {
      const Known * k = findKnown(name.c_str());
      std::string key = k ? k->key : name;
      // the same emulator may be in several folders: one entry
      auto it = std::find_if(list.begin(), list.end(), [&](Emulator const & m) { return m.key == key; });
      if (it == list.end()) {
        list.push_back({ key, k ? k->title : name, k ? k->system : "", {} });
        it = list.end() - 1;
      }
      scanDir(*it, std::string(base) + "/" + name, 3);
    }
  }
  list.erase(std::remove_if(list.begin(), list.end(), [](Emulator const & m) { return m.versions.empty(); }), list.end());
  // known emulators first, in table order; the rest alphabetically
  auto rank = [](Emulator const & m) {
    int i = 0;
    for (auto const & k : KNOWN) { if (m.key == k.key) return i; ++i; }
    return i;
  };
  std::sort(list.begin(), list.end(), [&](Emulator const & a, Emulator const & b) {
    int ra = rank(a), rb = rank(b);
    return ra != rb ? ra < rb : a.key < b.key;
  });
  for (auto & m : list)
    std::sort(m.versions.begin(), m.versions.end(), newer);
  loadCompatCache(list);
  return list;
}
