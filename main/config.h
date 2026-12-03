// User settings, stored in /loader.ini at the root of the card.
#pragma once
#include <string>
#include "i18n.h"

#include "video.h"
// versions shown: all, or one kind of release (Stage = STAGE_STABLE + FILTER_STABLE - filter)
enum Filter { FILTER_ALL, FILTER_STABLE, FILTER_RC, FILTER_PRERELEASE, FILTER_BETA, FILTER_ALPHA, FILTER_COUNT };

struct Config {
  int autoboot = 3;              // seconds before booting the loaded firmware, 0 disables it
  VideoMode video = VIDEO_VGA;
  bool videoAuto = true;         // video=auto (default): look for a mode at start-up
  int scanSeconds = 3;           // time on each mode while looking for one, 2 to 10
  bool created = false;          // loader.ini did not exist: first start
  bool videoSync = true;         // also set this video mode in the emulators
  bool verify = false;           // check firmware fingerprints
  int videoTry = -1;             // mode waiting for confirmation, set by the V key
  Lang lang = LANG_EN;
  bool log = false;              // also write messages to /loader.log
  Filter filter = FILTER_ALL;    // which versions the menu shows
  std::string defaultBoot;       // fixed auto boot, empty for the loaded firmware
  int centerX = 0, centerY = 0;  // picture position in CRT mode, -16 to 16
  int sdKHz = 19000;             // SD card clock; 19000 is what ESPectrum uses on this board

  void load();                   // creates the file if it does not exist
  bool save() const;             // keeps the comments written by the user
};
