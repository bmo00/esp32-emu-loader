#include "video.h"
#include <string.h>
#include "catalog.h"

const VideoInfo VIDEO_INFO[VIDEO_COUNT] = {
  { "vga384_60",      "VGA 384x288 60Hz", "1+Q" },
  { "vga400_60",      "VGA 400x300 60Hz", "2+Q" },
  { "vga720_60",      "VGA 720x288 60Hz", "3+Q" },
  { "vga384_50",      "VGA 384x288 50Hz", "1+W" },
  { "vga400_50",      "VGA 400x300 50Hz", "2+W" },
  { "vga720_50",      "VGA 720x288 50Hz", "3+W" },
  { "crt384",         "CRT 384x288 50Hz", "1+E" },
  { "crt384_2e",      "CRT 384x288 50Hz", "2+E" },
  { "crt768",         "CRT 768x288 50Hz", "3+E" },
  { "vga720x576_50",  "VGA 720x576 50Hz", "4+W" },
};

int videoFromKeys(int digit, char letter) {
  if (digit == 4) return letter == 'W' ? V_VGA720X576_50 : -1;
  if (digit < 1 || digit > 3) return -1;
  switch (letter) {
    case 'Q': return V_VGA384_60 + digit - 1;
    case 'W': return V_VGA384_50 + digit - 1;
    case 'E': return V_CRT384 + digit - 1;
    default:  return -1;
  }
}

const char * emulatorNamespace(const char * emulator, std::string const & version) {
  if (strcmp(emulator, "cpcesp") == 0) return "cpcesp";
  if (strcmp(emulator, "mspx") == 0) return "espectrum";
  if (strcmp(emulator, "espectrum") == 0) return releaseBefore(version, "1.5") ? "storage" : "espectrum";
  return nullptr;
}

int emulatorVideoMode(const char * emulator, std::string const & version, int mode) {
  if (mode < 0 || mode >= VIDEO_COUNT) return -1;
  // CPCESP: the row of its table of modes, the same number as the loader. 0.84 has another
  // table, still unknown; VGA 720x576 50Hz (9) only exists since 1.0: older ones get 720x288 50Hz.
  if (strcmp(emulator, "cpcesp") == 0) {
    if (releaseBefore(version, "0.84.1")) return -1;
    if (mode == V_VGA720X576_50 && releaseBefore(version, "1.0")) return V_VGA720_50;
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
