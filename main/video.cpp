#include "video.h"

#include <string.h>

#include "catalog.h"

const VideoInfo VIDEO_INFO[VIDEO_COUNT] = {
  { "vga384_60", "VGA 384x288 60Hz", "1+Q" }, { "vga400_60", "VGA 400x300 60Hz", "2+Q" },
  { "vga720_60", "VGA 720x288 60Hz", "3+Q" }, { "vga384_50", "VGA 384x288 50Hz", "1+W" },
  { "vga400_50", "VGA 400x300 50Hz", "2+W" }, { "vga720_50", "VGA 720x288 50Hz", "3+W" },
  { "crt384", "CRT 384x288 50Hz", "1+E" },    { "crt384_2e", "CRT 384x288 50Hz", "2+E" },
  { "crt768", "CRT 768x288 50Hz", "3+E" },    { "vga720x576_50", "VGA 720x576 50Hz", "4+W" },
};

// Signal of each mode: the timing table of CPCESP 1.0 (tools/video_modes.py), as FabGL modelines.
// Doublescanned modes count lines in pairs, so odd porches are rounded by one line. The 720 and
// 768 wide modes are drawn with half the pixels at half the clock: the monitor gets the same
// signal. The menu is drawn in a 320x240 area in the middle; in CRT the area itself is moved for
// centering (screen.cpp), 4 points wider because it moves in steps of 4.
#define CRT_384 "\"384x288@50 15kHz\" 8 384 412 460 512 288 298 301 312 +HSync +VSync"

const VideoSignal VIDEO_SIGNAL[VIDEO_COUNT] = {
  { "\"384x288@60\" 17 384 400 432 480 288 290 295 300 +HSync +VSync DoubleScan", 320, 240 },
  { "\"400x300@60\" 20 400 420 484 528 300 300 302 314 +HSync +VSync DoubleScan", 320, 240 },
  { "\"720x288@60\" 16.3339 360 372 408 456 288 289 291 299 +HSync +VSync DoubleScan", 320, 240 },
  { "\"384x288@50\" 14.7736 384 416 440 472 288 290 293 312 +HSync +VSync DoubleScan", 320, 240 },
  { "\"400x300@50\" 16.5264 400 420 484 528 300 300 302 312 +HSync +VSync DoubleScan", 320, 240 },
  { "\"720x288@50\" 14.2729 360 372 408 456 288 299 301 312 +HSync +VSync DoubleScan", 320, 240 },
  { CRT_384, 324, 240 },
  { CRT_384, 324, 240 },
  { CRT_384, 324, 240 },  // 768 wide
  { "\"720x576@50\" 13.5217 360 366 398 432 288 290 293 312 -HSync -VSync DoubleScan", 320, 240 },
};

int videoFromKeys(int digit, char letter) {
  if (digit == 4) return letter == 'W' ? V_VGA720X576_50 : -1;
  if (digit < 1 || digit > 3) return -1;
  switch (letter) {
  case 'Q': return V_VGA384_60 + digit - 1;
  case 'W': return V_VGA384_50 + digit - 1;
  case 'E': return V_CRT384 + digit - 1;
  default: return -1;
  }
}

bool emulatorHasEasterEgg(const char * emulator, std::string const & version) {
  if (strcmp(emulator, "espectrum") == 0) return !versionBefore(version, "1.5");
  if (strcmp(emulator, "cpcesp") == 0) return !versionBefore(version, "1.0");
  return false;
}

bool emulatorHasCompositeSync(const char * emulator, std::string const & version) {
  return emulatorHasEasterEgg(emulator, version);  // the same versions so far
}

bool emulatorBootKeys(const char * emulator, std::string const & version, BootKeys keys, int & videomode,
                      int & aspect) {
  aspect = -1;
  // CPCESP: the same keys and modes as the loader
  if (strcmp(emulator, "cpcesp") == 0) {
    videomode = emulatorVideoMode(emulator, version, videoFromKeys(keys.digit, keys.letter));
    return videomode >= 0;
  }
  // ESPectrum and MSPX: 1 VGA 60 Hz, 2 VGA 50 Hz, 3 CRT; in VGA, Q is 4:3 and any other letter 16:9
  // (ESPectrum.cpp, bootKeyboard). 0+Z, which erases their settings, is not passed on.
  if (strcmp(emulator, "espectrum") == 0 || strcmp(emulator, "mspx") == 0) {
    if (keys.digit < 1 || keys.digit > 3 || !strchr("QWEZ", keys.letter)) return false;
    videomode = keys.digit - 1;
    aspect = videomode != 2 && keys.letter != 'Q';
    return true;
  }
  return false;
}

const char * emulatorNamespace(const char * emulator, std::string const & version) {
  // CPCESP up to 0.90.pr4 used "storage", as ESPectrum 1.4 (checked in the images)
  if (strcmp(emulator, "cpcesp") == 0) return versionBefore(version, "0.90.pr5") ? "storage" : "cpcesp";
  if (strcmp(emulator, "mspx") == 0) return "espectrum";
  if (strcmp(emulator, "espectrum") == 0) return releaseBefore(version, "1.5") ? "storage" : "espectrum";
  return nullptr;
}

int emulatorVideoMode(const char * emulator, std::string const & version, int mode) {
  if (mode < 0 || mode >= VIDEO_COUNT) return -1;
  // CPCESP: the row of its table of modes, the same number as the loader. 0.84 has another
  // table, still unknown; VGA 720x576 50Hz (9) only exists since 1.0.rc2: older ones get 720x288
  // 50Hz. 0.90.pr4 to pr8 only show 384x288 and 400x300 in VGA (their notes): 720 wide goes to
  // 384x288 at the same frequency, CRT is left as it is.
  if (strcmp(emulator, "cpcesp") == 0) {
    if (releaseBefore(version, "0.84.1")) return -1;
    if (!versionBefore(version, "0.90.pr4") && versionBefore(version, "0.90.pr9")) {
      if (mode >= V_CRT384 && mode <= V_CRT768) return -1;
      if (mode == V_VGA720_60) return V_VGA384_60;
      if (mode == V_VGA720_50 || mode == V_VGA720X576_50) return V_VGA384_50;
      return mode;
    }
    if (mode == V_VGA720X576_50 && versionBefore(version, "1.0.rc2")) return V_VGA720_50;
    return mode;
  }
  // ESPectrum and MSPX: 0 VGA 60 Hz, 1 VGA 50 Hz, 2 CRT 15 kHz; their resolution is their own
  if (strcmp(emulator, "espectrum") == 0 || strcmp(emulator, "mspx") == 0) {
    if (mode <= V_VGA720_60) return 0;
    if (mode >= V_CRT384 && mode <= V_CRT768) return 2;
    return 1;
  }
  return -1;
}
