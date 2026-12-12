// User settings, stored in /loader.ini at the root of the card.
#pragma once
#include <string>
#include <vector>

#include "emulators.h"
#include "i18n.h"
#include "video.h"
// Versions shown: all, or one kind of release (Stage = STAGE_RELEASE + FILTER_RELEASE - filter)
enum Filter { FILTER_ALL, FILTER_RELEASE, FILTER_RC, FILTER_PRERELEASE, FILTER_BETA, FILTER_ALPHA, FILTER_COUNT };

struct Config {
  int autoboot = 3;  // seconds before booting the loaded firmware, 0 disables it
  VideoMode video = VIDEO_VGA;
  bool videoAuto = true;     // video=auto (default): look for a mode at start-up
  int scanSeconds = 3;       // time on each mode while looking for one, 2 to 10
  bool created = false;      // loader.ini did not exist: first start
  bool videoSync = true;     // also set this video mode in the emulators
  bool joystickSync = true;  // turn on the joystick adapter in the emulators when one was found
  bool resetButtonOff =
      false;                   // the next emulator booted with the setting gets no hardware reset button (rst_button=0)
  bool compositeSync = false;  // CRT modes: both sync pulses on the HSync pin (SCART), also in the emulators
  bool loaderOffer = true;     // the WiFi mode offers a newer loader found on GitHub
  int theme = 0;
  int menu =
      0;  // MenuLayout (themes.h): how the menu shows the emulators (menu=)               // the look of the screens (ThemeId, screen.h): theme=
  bool boardSync = true;       // tell the emulators the board (and its PSRAM) they run on, as they find it
  bool startMsgOff = false;    // the start message of the emulators (with its countdown) not shown: only
                               // with boardSync, as some find the board only while they show it
  bool easterEggs = false;     // unlock the easter eggs of the emulators that keep them in their settings
  int screensaver = 5;         // minutes without a key before the screen saver, 0 off
  bool bluetooth = true;       // Bluetooth pads in the menu, where the board has PSRAM
  bool bluetoothShare = true;  // the pairings go to ESPectrum and come back (btshare.h)
  bool ps2Port2 = true;        // ps2_port2=auto: listen on the second PS/2 port where it is free
  bool verify = true;          // check firmware fingerprints
  int videoTry = -1;           // mode waiting for confirmation, set by the V key
  Lang lang = LANG_EN;
  bool log = false;              // also write messages to /loader.log
  Filter filter = FILTER_ALL;    // which versions the menu shows
  std::string defaultBoot;       // fixed auto boot, empty for the loaded firmware
  int centerX = 0, centerY = 0;  // picture position in CRT mode, -16 to 16
  int sdKHz = 19000;             // SD card clock; 19000 is what ESPectrum uses on this board
  // WiFi transfer (WiFi mode)
  std::string wifiSsid, wifiPassword;
  bool wifiAccessPoint = false;  // own network instead of joining one
  std::string apPassword;        // of the own network; generated the first time it is used
  std::string hostname = "esp32loader";
  std::string keyboard;  // layout for typing: us, uk, es, it, fr, de; empty: from the language
  std::string updateRepo = "bmo00/emu-loader-esp32";  // GitHub "owner/repo" of the loader releases
  // GitHub repositories of the built-in emulators (espectrum, cpcesp, mspx); empty: none
  std::string emulatorRepo[3] = { "EremusOne/ESPectrum", "EremusOne/CPCESP_alpha", "" };
  // Manifests of the web installers of the built-in emulators (net/manifest.h); empty: none
  std::string emulatorWeb[3] = { "https://retroespmachine.com/firmware/espectrum/manifest.json",
                                 "https://retroespmachine.com/firmware/cpcesp/manifest.json",
                                 "https://zxespectrum.speccy.org/flash/mspx01.json" };
  // extra_emulator1 to extra_emulator16 (emulators.h); given to setExtraEmulators() by load()
  std::vector<EmulatorInfo> extraEmulators;
  bool updatePrereleases = false;  // update_channel=prerelease: also offer prereleases
  bool updateCheck = false;        // look for new versions of everything when the WiFi mode starts (else when asked)
  bool dbUpdate = true;            // the list of known images with each search of versions (fingerprint.h)

  void load();        // creates the file if it does not exist
  bool save() const;  // keeps the comments written by the user
};
