// The emulators the loader knows: those built in (ESPectrum, CPCESP, MSPX) and up to 16 extra ones
// described in loader.ini (extra_emulator1 to extra_emulator16). An extra emulator only runs: the loader
// saves and restores its settings like those of the others, but writes none of them. Plain C++,
// tested on the PC (tests/).
#pragma once
#include <string>
#include <utility>
#include <vector>

static const int MAX_EXTRA_EMULATORS = 16;
static const int EXTRA_RELEASES = 5;  // releases looked at for each extra one (10 for the built-in ones)

struct EmulatorInfo {
  std::string key;     // its folder in /.loader/firmwares, lower case
  std::string title;   // name shown
  std::string system;  // computer emulated, under the name in the menu
  std::string models;  // the computers it emulates, scrolled on the selected card of the menu
  std::string repo;    // extra ones: GitHub owner/repo of its releases, empty: none
  // Extra ones: the files of its releases to offer, with the suffix added to the version
  // (<title>.<tag>[.<suffix>].<ext>); empty: the .bin and .zip files named after it
  std::vector<std::pair<std::string, std::string>> files;
  std::string web;  // extra ones: manifest of its web installer (net/manifest.h), empty: none
  bool extra = false;
};

// Built-in ones first, in their order, then the extra ones
std::vector<EmulatorInfo> const & emulators();
// Replaces the extra ones (loader.ini is read again)
void setExtraEmulators(std::vector<EmulatorInfo> const & extra);
// By folder name, not case sensitive; null if it is none of them
const EmulatorInfo * findEmulator(std::string const & key);
// Position in emulators(), or -1
int emulatorIndex(std::string const & key);

// The value of extra_emulatorN: <folder> | <name> | <system> | <models> | <owner/repo> | <files> |
// <web installer>, only the folder required; <files>: "<file name>[:<suffix>]" separated by commas. False if the folder is not a
// valid name (letters, digits, '-' and '_') or is a built-in one.
bool parseExtraEmulator(std::string const & value, EmulatorInfo & out);
