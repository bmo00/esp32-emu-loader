#include "config.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <string>
#include "catalog.h"

#define INI SD_ROOT "/loader.ini"
#define TMP SD_ROOT "/loader.tmp"

static const char * const FILTER_KEY[FILTER_COUNT] = { "all", "stable", "rc", "prerelease", "beta", "alpha" };

static const char * const TEMPLATE =
  "; RETROESPMachine loader settings\n"
  "[loader]\n"
  "; seconds before booting the loaded firmware (0 = wait for a key)\n"
  "autoboot=3\n"
  "; vga384_60 vga400_60 vga720_60 vga384_50 vga400_50 vga720_50 crt384 crt768 vga720x576_50,\n"
  "; or auto (try the modes one by one until ENTER is pressed)\n"
  "video=auto\n"
  "; seconds on each mode while trying them\n"
  "scan_seconds=3\n"
  "; 1 also sets the video mode in the emulators\n"
  "video_sync=1\n"
  "; 1 checks the firmware fingerprints (SHA-256)\n"
  "verify=0\n"
  "; en, es, pt, it or fr\n"
  "language=en\n"
  "; 1 writes messages to /loader.log\n"
  "log=0\n"
  "; versions shown: all, stable, rc, prerelease, beta or alpha (also the F key)\n"
  "filter=all\n"
  "; fixed auto boot, e.g. espectrum or espectrum/1.4.11 (empty = last loaded)\n"
  "default=\n"
  "; picture position in CRT mode, from -16 to 16\n"
  "center_x=0\n"
  "center_y=0\n"
  "; SD card clock in kHz (19000 is safe; up to 40000 may be faster on good cards)\n"
  "sd_khz=19000\n";

static std::string trim(std::string const & s) {
  size_t a = 0, b = s.size();
  while (a < b && isspace((unsigned char)s[a])) ++a;
  while (b > a && isspace((unsigned char)s[b - 1])) --b;
  return s.substr(a, b - a);
}

// splits "key = value ; comment"; false for comments, sections and empty lines
static bool parse(std::string const & line, std::string & key, std::string & value) {
  std::string s = trim(line.substr(0, line.find_first_of(";#")));
  size_t eq = s.find('=');
  if (eq == std::string::npos) return false;
  key = trim(s.substr(0, eq));
  value = trim(s.substr(eq + 1));
  for (auto & c : key) c = tolower((unsigned char)c);
  return true;
}

static std::string readAll(const char * path) {
  std::string s;
  FILE * f = fopen(path, "rb");
  if (!f) return s;
  char b[128]; size_t r;
  while ((r = fread(b, 1, sizeof(b), f)) > 0 && s.size() < 65536) s.append(b, r);  // the reference file is ~6 KB
  fclose(f);
  return s;
}

// names of loader.ini, the old "vga" and "crt", or the number used by CPCESP
static int videoIndex(std::string const & v) {
  for (int i = 0; i < VIDEO_COUNT; ++i)
    if (strcasecmp(v.c_str(), VIDEO_INFO[i].key) == 0) return i;
  if (strcasecmp(v.c_str(), "vga") == 0) return VIDEO_VGA;
  if (strcasecmp(v.c_str(), "crt") == 0) return VIDEO_CRT;
  if (v.size() == 1 && v[0] >= '0' && v[0] <= '9' && v[0] - '0' < VIDEO_COUNT) return v[0] - '0';
  return -1;
}

static int offset(std::string const & v) {
  int n = atoi(v.c_str());
  return n < -16 ? -16 : (n > 16 ? 16 : n);
}

void Config::load() {
  struct stat st;
  if (stat(INI, &st) != 0) {
    // recover from an interrupted save, or start from the template
    if (stat(TMP, &st) == 0) rename(TMP, INI);
    else {
      FILE * f = fopen(INI, "wb");
      if (f) { fputs(TEMPLATE, f); fclose(f); }
      created = true;
    }
  }
  std::string text = readAll(INI), key, value;
  for (size_t p = 0; p < text.size(); ) {
    size_t e = text.find('\n', p);
    if (e == std::string::npos) e = text.size();
    if (parse(text.substr(p, e - p), key, value)) {
      if (key == "autoboot") {
        int n = atoi(value.c_str());
        autoboot = n < 0 ? 0 : (n > 600 ? 600 : n);
      } else if (key == "video") {
        if (videoIndex(value) >= 0) { video = (VideoMode)videoIndex(value); videoAuto = false; }
        else if (strcasecmp(value.c_str(), "auto") == 0) videoAuto = true;
      } else if (key == "video_try") {
        videoTry = videoIndex(value);
      } else if (key == "scan_seconds") {
        int n = atoi(value.c_str());
        scanSeconds = n < 2 ? 2 : (n > 10 ? 10 : n);
      } else if (key == "verify") {
        verify = atoi(value.c_str()) != 0;
      } else if (key == "video_sync") {
        videoSync = atoi(value.c_str()) != 0;
      } else if (key == "log") {
        log = atoi(value.c_str()) != 0;
      } else if (key == "filter") {
        for (int i = 0; i < FILTER_COUNT; ++i)
          if (strcasecmp(value.c_str(), FILTER_KEY[i]) == 0) filter = (Filter)i;
        if (!strcasecmp(value.c_str(), "release_candidate")) filter = FILTER_RC;
        if (!strcasecmp(value.c_str(), "compatible")) filter = FILTER_ALL;  // older loaders
      } else if (key == "default") {
        defaultBoot = value;
      } else if (key == "center_x") {
        centerX = offset(value);
      } else if (key == "center_y") {
        centerY = offset(value);
      } else if (key == "sd_khz") {
        int n = atoi(value.c_str());
        sdKHz = n < 400 ? 400 : (n > 40000 ? 40000 : n);
      } else if (key == "language") {
        for (int i = 0; i < LANG_COUNT; ++i)
          if (strcasecmp(value.c_str(), LANG_CODE[i]) == 0) lang = (Lang)i;
      }
    }
    p = e + 1;
  }
}

bool Config::save() const {
  const int KEYS = 8;
  const char * keys[KEYS] = { "autoboot", "video", "video_try", "language", "log", "filter", "video_sync", "verify" };
  char number[12];
  snprintf(number, sizeof(number), "%d", autoboot);
  const char * values[KEYS] = { number, videoAuto ? "auto" : VIDEO_INFO[video].key, videoTry >= 0 ? VIDEO_INFO[videoTry].key : nullptr,
                                LANG_CODE[lang], log ? "1" : "0", FILTER_KEY[filter],
                                videoSync ? "1" : "0", verify ? "1" : "0" };
  bool done[KEYS] = {};

  std::string text = readAll(INI), out, key, value;
  for (size_t p = 0; p < text.size(); ) {
    size_t e = text.find('\n', p);
    if (e == std::string::npos) e = text.size();
    std::string line = text.substr(p, e - p);
    p = e + 1;
    int found = -1;
    if (parse(line, key, value))
      for (int i = 0; i < KEYS; ++i)
        if (key == keys[i]) found = i;
    if (found < 0) out += line + "\n";
    else if (!done[found]) {
      done[found] = true;
      if (values[found]) out += std::string(keys[found]) + "=" + values[found] + "\n";
    }
  }
  for (int i = 0; i < KEYS; ++i)
    if (!done[i] && values[i]) out += std::string(keys[i]) + "=" + values[i] + "\n";

  FILE * f = fopen(TMP, "wb");
  if (!f) return false;
  bool ok = fwrite(out.data(), 1, out.size(), f) == out.size();
  ok = (fclose(f) == 0) && ok;
  if (!ok) return false;
  remove(INI);
  return rename(TMP, INI) == 0;
}
