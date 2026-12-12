// Firmware catalogue built from the files on the card, one folder per emulator:
//   /.loader/firmwares/espectrum/ESPectrum.1.5.rc2.1.bin
//   /.loader/firmwares/cpcesp/CPCESP 0.84.1 alpha.bin
//   /.loader/firmwares/mspx/MSPX.0.27.683.alpha.bin
// Zip files are read too: each .bin inside one is a version, named after that .bin.
// .upg files (the app alone, as the emulators update themselves) too: named the same way, or, when
// the name has no version (firmware.upg), after the folder they are in (Patreon/1.5.pr3/firmware.upg
// is "1.5.pr3"); the fingerprint database gives the exact version.
// Subfolders (Releases, Prereleases...) are read too, up to three levels; other extensions (.upg)
// are ignored and any other folder gets its own entry.
#pragma once
#include <stdint.h>
#include <string>
#include <vector>

#include "versions.h"

#ifndef SD_ROOT
#define SD_ROOT "/sd"
#endif
// Folders of the loader on the card:
//   firmwares/<emulator>/           images, copied by the user
//   settings/<emulator>/<version>/  settings saved for each version; settings/<emulator>/ also holds
//                                   "last", "selected" and, for cpcesp, "arch"
//   cache/                          fingerprints and compatibility, rebuilt when missing
#define LOADER_DIR SD_ROOT "/.loader"
#define FIRMWARES_DIR LOADER_DIR "/firmwares"
#define SETTINGS_DIR LOADER_DIR "/settings"
#define CACHE_DIR LOADER_DIR "/cache"
// A new version of the loader, checked and left there by the WiFi mode (or copied by hand): the
// menu installs it at its next start (swap.h, updateLoader)
#define UPDATE_BIN LOADER_DIR "/update.bin"
#define NETWORK_START LOADER_DIR "/network.start"  // go to the WiFi mode once the update is installed
// A version chosen on the web page: "<id>\t<boot|flash>"; the menu flashes it at its next start,
// then starts it (boot) or goes back to the WiFi mode (flash)
#define BOOT_REQUEST LOADER_DIR "/boot.request"
#define LOADER_PROJECT "emu-loader-esp32"  // project name in the app description
// First version with one app for the menu and the WiFi mode in a 1856 KB partition: older ones are
// for another partition table and are never installed
#define LOADER_MIN_VERSION "1.0.0"

// Kind of release, from the version text: "alpha", "beta", "pr"/"pre" (prerelease), "rc"
// (release candidate); nothing of that is a release. The order is the sort order.
enum Stage { STAGE_ALPHA, STAGE_BETA, STAGE_PRERELEASE, STAGE_RC, STAGE_RELEASE, STAGE_COUNT };

// Fingerprint check (see fingerprint.h); PENDING until computed or when checks are off
enum Check { CHECK_PENDING, CHECK_UNKNOWN, CHECK_KNOWN, CHECK_OFFICIAL, CHECK_MISMATCH };

struct Version {
  std::string id;                  // "<emulator>/<file name without .bin>"; also its data folder
  std::string version;             // text shown to the user
  std::string path;                // full path of the file (.bin or .zip)
  mutable signed char stage;       // Stage: from the name, or from the fingerprint database when it knows the file
  mutable signed char compat;      // cache of isCompatible(): -1 not read yet
  mutable signed char check;       // Check
  mutable const char * dbVersion;  // version name from the fingerprint database, or nullptr
  std::string entry;               // name of the .bin inside the zip; empty for a plain .bin
  mutable short features;          // FEATURE_* of the image, from the database or found in it; -1 not read yet
  mutable signed char origin;      // Origin (fingerprint.h): where the database says it is published
  mutable uint32_t date;           // when the database says it was published, yyyymmdd; 0 if not known
  // An app alone (.upg, the update file of the emulators), without bootloader nor partition table:
  // its version is the one of the database (dbVersion); booting one it does not know asks first
  bool app() const;
  // Identifies the image in the caches: the path, plus the entry for zips
  std::string key() const { return entry.empty() ? path : path + "#" + entry; }
  // What the menu shows and what decides emulator-specific behaviour
  std::string shown() const { return dbVersion ? std::string(dbVersion) : version; }
};

struct Emulator {
  std::string key;  // folder: "espectrum", "cpcesp", "mspx", an extra emulator or any other
  std::string title;
  std::string system;
  std::string models;             // the computers it emulates, scrolled on the selected card of the menu
  std::vector<Version> versions;  // newest first
};

// Puts the versions of an emulator, sorted by version, in the order they were published: by the date
// of the fingerprint database; one without a date keeps its place by version, next to the one before
// it that has one (1.5.pr1 to pr3, undated, stay between 1.4.15 and 1.5.pr4)
void sortByDate(std::vector<Version> & versions);
std::vector<Emulator> scanCatalog(std::string const & only = "");  // only: the key of one emulator, or all
// The versions in one file of the card (a .bin, .upg or .zip) of the emulator `key`, as scanCatalog
// would list them: one Emulator, without versions when the file is not there
Emulator scanFile(std::string const & key, std::string const & path);
// Version::compat: what the partition table of an image allows
enum { COMPAT_SPIFFS = 0, COMPAT_OK = 1, COMPAT_UNREADABLE = 2 };
// False for images whose table has SPIFFS and for unreadable zip entries; reads the file the first
// time (see saveCompatCache)
bool isCompatible(Version const & v);
// What the menu calls "old partitions": SPIFFS in the table and used by the program (or not read yet),
// or a zip entry this loader cannot read
bool layoutBlocked(Version const & v);

// What an image needs, found in its text while its fingerprint is computed (fingerprint.h)
enum {
  FEATURE_NEEDS_PSRAM = 1,   // stops at start-up without PSRAM ("Failed to init external RAM!")
  FEATURE_MCP_KEYBOARD = 2,  // reads the membrane keyboard of the ESPectrum+ ("MCP23017")
  FEATURE_BLUETOOTH = 4,     // Bluetooth pads with Bluepad32 ("Bluepad32"): it can share the pairings
  FEATURE_BT_SLOTS = 8,      // binds pads to its joystick slots as ESPectrum 1.5 does ("btGP1MAC")
  FEATURE_USES_SPIFFS = 16,  // mounts a SPIFFS partition (ESP-IDF's "spiffs partition could not be found")
  FEATURE_DB9_ADAPTER = 32,  // has the DB9 adapter as its second PS/2 device ("Kbd / DB9 adapter")
  FEATURE_RST_BUTTON = 64,   // has the setting of a hardware reset button ("rst_button")
  FEATURE_BT_SCAN_BOOT = 128
};  // only connects the pads it has at start-up with its "Scan on boot" on ("btScanBoot")

// The board the loader runs on, as far as images care (set at start-up)
// psramKB -1: not known; zxBoard: ESPectrum or ESPectrum+ (membrane, no second PS/2 port);
// otherKeyboard: a keyboard the emulators read besides the membrane, a PS/2 one found or a Bluetooth
// one paired that they get (updated while the menu runs)
struct HostBoard {
  int board = -1;  // Board (board.h), -1 not known yet
  int psramKB = -1;
  bool espectrumPlus = false;
  bool zxBoard = false;
  bool otherKeyboard = false;
};
// Whether an emulator reads the keyboard of a board with a membrane: MSPX does not, up to now (PS/2
// only; its image has the text of the MCP23017, but does not read it)
bool readsZxKeyboard(std::string const & emulator, int features, bool espectrumPlus);
extern HostBoard hostBoard;

// Why a version cannot run on this board, or only partly
enum Problem {
  PROBLEM_NONE,
  PROBLEM_LAYOUT,  // old partition layout with SPIFFS: not flashed
  PROBLEM_PSRAM,   // needs PSRAM and the board has none: not flashed
  PROBLEM_KEYBOARD
};  // a membrane the image does not read, and no other keyboard: it boots, without a keyboard
Problem problem(Version const & v);
inline bool bootable(Version const & v) {
  Problem p = problem(v);
  return p == PROBLEM_NONE || p == PROBLEM_KEYBOARD;
}
// Stores the answers on the card, if any file had to be read
void saveCompatCache(std::vector<Emulator> const & list);
std::string emulatorKey(std::string const & id);
// Creates /.loader/firmwares and one folder per known emulator, if missing
void createFolders();
// True when the card has no emulator image (.bin, .upg or .zip) at all; stops at the first one found
bool catalogEmpty();
// Version text of an id, "espectrum/ESPectrum.1.4.15" -> "1.4.15"
std::string versionOfId(std::string const & id);
// Newest compatible release, or the newest one
int defaultVersion(Emulator const & e);
