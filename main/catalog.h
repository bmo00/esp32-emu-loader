// Firmware catalogue built from the files on the card, one folder per emulator:
//   /.loader/firmwares/espectrum/ESPectrum.1.5.rc2.1.bin
//   /.loader/firmwares/cpcesp/CPCESP 0.84.1 alpha.bin
//   /.loader/firmwares/mspx/MSPX.0.27.683.alpha.bin
// Zip files are read too: each .bin inside one is a version, named after that .bin.
// Subfolders (Releases, Prereleases...) are read too, up to three levels; other extensions (.upg)
// are ignored and any other folder gets its own entry.
#pragma once
#include <string>
#include <vector>

#ifndef SD_ROOT
#define SD_ROOT "/sd"
#endif
// Folders of the loader on the card:
//   firmwares/<emulator>/           images, copied by the user
//   settings/<emulator>/<version>/  settings saved for each version; settings/<emulator>/ also holds
//                                   "last", "selected" and, for cpcesp, "arch"
//   cache/                          fingerprints and compatibility, rebuilt when missing
#define LOADER_DIR    SD_ROOT "/.loader"
#define FIRMWARES_DIR LOADER_DIR "/firmwares"
#define SETTINGS_DIR  LOADER_DIR "/settings"
#define CACHE_DIR     LOADER_DIR "/cache"

// kind of release, from the version text: "alpha", "beta", "pr"/"pre" (prerelease), "rc"
// (release candidate); nothing of that is a stable release. The order is the sort order.
enum Stage { STAGE_ALPHA, STAGE_BETA, STAGE_PRERELEASE, STAGE_RC, STAGE_STABLE, STAGE_COUNT };

// fingerprint check (see fingerprint.h); PENDING until computed or when checks are off
enum Check { CHECK_PENDING, CHECK_UNKNOWN, CHECK_KNOWN, CHECK_OFFICIAL, CHECK_MISMATCH };

struct Version {
  std::string id;       // "<emulator>/<file name without .bin>"; also its data folder
  std::string version;  // text shown to the user
  std::string path;     // full path of the file (.bin or .zip)
  signed char stage;    // Stage
  mutable signed char compat;  // cache of isCompatible(): -1 not read yet
  mutable signed char check;   // Check
  mutable const char * dbVersion;  // version name from the fingerprint database, or nullptr
  std::string entry;    // name of the .bin inside the zip; empty for a plain .bin
  // identifies the image in the caches: the path, plus the entry for zips
  std::string key() const { return entry.empty() ? path : path + "#" + entry; }
  // what the menu shows and what decides emulator-specific behaviour
  std::string shown() const { return dbVersion ? std::string(dbVersion) : version; }
};

struct Emulator {
  std::string key;      // "espectrum", "cpcesp", "mspx" or the stem of an unknown file
  std::string title;
  std::string system;
  std::vector<Version> versions;  // newest first
};

std::vector<Emulator> scanCatalog();
// false for old images that need SPIFFS; reads the file the first time (see saveCompatCache)
bool isCompatible(Version const & v);
// stores the answers on the card, if any file had to be read
void saveCompatCache(std::vector<Emulator> const & list);
std::string emulatorKey(std::string const & id);
// creates /emu and one folder per known emulator, if missing
void createFolders();
// true if the release numbers of version are lower than those of ref ("0.84" < "0.84.1");
// false if version has no numbers
bool releaseBefore(std::string const & version, const char * ref);
// true if both versions have the same first two release numbers ("1.5.rc5" and "1.5.rc6"):
// settings are only offered between those, as a new line may need clean ones (ESPectrum 1.5)
bool sameReleaseLine(std::string const & a, std::string const & b);
// version text of an id, "espectrum/ESPectrum.1.4.15" -> "1.4.15"
std::string versionOfId(std::string const & id);
// newest compatible stable version, or the newest one
int defaultVersion(Emulator const & e);
