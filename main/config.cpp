#include "config.h"

#include <algorithm>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <strings.h>
#include <sys/stat.h>

#include "catalog.h"
#include "text.h"
#include "themes.h"

#define INI SD_ROOT "/loader.ini"
#define TMP SD_ROOT "/loader.tmp"

static const char * const FILTER_KEY[FILTER_COUNT] = { "all", "release", "rc", "prerelease", "beta", "alpha" };

// The loader.ini written on a card without one: tools/loader.ini.example (tools/make_ini.py)
static const char * const TEMPLATE =
#include "loader_ini.inc"
    ;

// Keys whose value is everything after the =, comment characters included (network names and passwords)
static bool rawKey(std::string const & key) {
  return key == "wifi_ssid" || key == "wifi_password" || key == "ap_password";
}

// Splits "key = value ; comment"; false for comments, sections and empty lines
static bool parse(std::string const & line, std::string & key, std::string & value) {
  std::string s = trim(line.substr(0, line.find_first_of(";#")));
  size_t eq = s.find('=');
  if (eq == std::string::npos) return false;
  key = trim(s.substr(0, eq));
  key = toLower(key);
  if (rawKey(key)) {
    value = line.substr(line.find('=') + 1);
    while (!value.empty() && (value.back() == '\r' || value.back() == '\n')) value.pop_back();
  } else
    value = trim(s.substr(eq + 1));
  return true;
}

static std::string readAll(const char * path) {
  std::string s;
  FILE * f = fopen(path, "rb");
  if (!f) return s;
  char b[128];
  size_t r;
  while ((r = fread(b, 1, sizeof(b), f)) > 0 && s.size() < 65536) s.append(b, r);  // the reference file is ~6 KB
  fclose(f);
  return s;
}

// A mode by its name in loader.ini, or by the number CPCESP uses for it; -1 if it is none
static int videoIndex(std::string const & v) {
  for (int i = 0; i < VIDEO_COUNT; ++i)
    if (strcasecmp(v.c_str(), VIDEO_INFO[i].key) == 0) return i;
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
    if (stat(TMP, &st) == 0)
      rename(TMP, INI);
    else {
      FILE * f = fopen(INI, "wb");
      if (f) {
        fputs(TEMPLATE, f);
        fclose(f);
      }
      created = true;
    }
  }
  extraEmulators.clear();
  std::string text = readAll(INI), key, value;
  for (size_t p = 0; p < text.size();) {
    size_t e = text.find('\n', p);
    if (e == std::string::npos) e = text.size();
    if (parse(text.substr(p, e - p), key, value)) {
      if (key == "autoboot") {
        int n = atoi(value.c_str());
        autoboot = n < 0 ? 0 : (n > 600 ? 600 : n);
      } else if (key == "video") {
        if (videoIndex(value) >= 0) {
          video = (VideoMode)videoIndex(value);
          videoAuto = false;
        } else if (strcasecmp(value.c_str(), "auto") == 0)
          videoAuto = true;
      } else if (key == "video_try") {
        videoTry = videoIndex(value);
      } else if (key == "scan_seconds") {
        int n = atoi(value.c_str());
        scanSeconds = n < 2 ? 2 : (n > 10 ? 10 : n);
      } else if (key == "verify") {
        verify = atoi(value.c_str()) != 0;
      } else if (key == "joystick_sync") {
        joystickSync = atoi(value.c_str()) != 0;
      } else if (key == "reset_button_off") {
        resetButtonOff = atoi(value.c_str()) != 0;
      } else if (key == "csync") {
        compositeSync = atoi(value.c_str()) != 0;
      } else if (key == "easter_eggs") {
        easterEggs = atoi(value.c_str()) != 0;
      } else if (key == "menu") {
        int m = menuIndex(value);
        if (m >= 0) menu = m;
      } else if (key == "theme") {
        int t = themeIndex(value);
        if (t >= 0) theme = t;
      } else if (key == "board_sync") {
        boardSync = atoi(value.c_str()) != 0;
      } else if (key == "start_msg_off") {
        startMsgOff = atoi(value.c_str()) != 0;
      } else if (key == "loader_offer") {
        loaderOffer = atoi(value.c_str()) != 0;
      } else if (key == "bluetooth") {
        bluetooth = atoi(value.c_str()) != 0;
      } else if (key == "bluetooth_share") {
        bluetoothShare = atoi(value.c_str()) != 0;
      } else if (key == "screensaver") {
        screensaver = std::max(0, std::min(60, atoi(value.c_str())));
      } else if (key == "ps2_port2") {
        ps2Port2 = value != "off" && value != "0";
      } else if (key == "video_sync") {
        videoSync = atoi(value.c_str()) != 0;
      } else if (key == "log") {
        log = atoi(value.c_str()) != 0;
      } else if (key == "filter") {
        for (int i = 0; i < FILTER_COUNT; ++i)
          if (strcasecmp(value.c_str(), FILTER_KEY[i]) == 0) filter = (Filter)i;
      } else if (key == "default") {
        defaultBoot = value;
      } else if (key == "center_x") {
        centerX = offset(value);
      } else if (key == "center_y") {
        centerY = offset(value);
      } else if (key == "wifi_ssid") {
        wifiSsid = value;
      } else if (key == "wifi_password") {
        wifiPassword = value;
      } else if (key == "wifi_mode") {
        wifiAccessPoint = strcasecmp(value.c_str(), "ap") == 0;
      } else if (key == "ap_password") {
        apPassword = value;
      } else if (key == "hostname") {
        // letters, digits and '-' only, as mDNS names
        std::string h;
        for (char c : value)
          if (isalnum((unsigned char)c) || c == '-') h += tolower((unsigned char)c);
        if (!h.empty()) hostname = h.substr(0, 32);
      } else if (key == "update_repo") {
        if (!value.empty()) updateRepo = value;
      } else if (key == "repo_espectrum") {
        emulatorRepo[0] = value;
      } else if (key == "repo_cpcesp") {
        emulatorRepo[1] = value;
      } else if (key == "repo_mspx") {
        emulatorRepo[2] = value;
      } else if (key == "web_espectrum") {
        emulatorWeb[0] = value;
      } else if (key == "web_cpcesp") {
        emulatorWeb[1] = value;
      } else if (key == "web_mspx") {
        emulatorWeb[2] = value;
      } else if (key.compare(0, 14, "extra_emulator") == 0 && key.size() >= 15 && key.size() <= 16 &&
                 key.find_first_not_of("0123456789", 14) == std::string::npos && key[14] != '0' &&
                 atoi(key.c_str() + 14) <= MAX_EXTRA_EMULATORS && !value.empty()) {
        EmulatorInfo e;
        if (parseExtraEmulator(value, e)) extraEmulators.push_back(e);
      } else if (key == "update_channel") {
        updatePrereleases = strcasecmp(value.c_str(), "prerelease") == 0;
      } else if (key == "update_check") {
        updateCheck = atoi(value.c_str()) != 0;
      } else if (key == "db_update") {
        dbUpdate = atoi(value.c_str()) != 0;
      } else if (key == "keyboard") {
        keyboard = value;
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
  if (!boardSync) startMsgOff = false;  // without the board, some emulators find it at their start message
  setExtraEmulators(extraEmulators);
}

bool Config::save() const {
  const int KEYS = 31;
  const char * keys[KEYS] = { "autoboot",
                              "video",
                              "video_try",
                              "language",
                              "log",
                              "filter",
                              "video_sync",
                              "verify",
                              "wifi_ssid",
                              "wifi_password",
                              "wifi_mode",
                              "ap_password",
                              "keyboard",
                              "scan_seconds",
                              "center_x",
                              "center_y",
                              "update_channel",
                              "joystick_sync",
                              "screensaver",
                              "bluetooth",
                              "bluetooth_share",
                              "reset_button_off",
                              "easter_eggs",
                              "csync",
                              "theme",
                              "menu",
                              "board_sync",
                              "start_msg_off",
                              "loader_offer",
                              "update_check",
                              "db_update" };
  char number[12], scan[12], cx[12], cy[12], saver[12];
  snprintf(saver, sizeof(saver), "%d", screensaver);
  snprintf(number, sizeof(number), "%d", autoboot);
  snprintf(scan, sizeof(scan), "%d", scanSeconds);
  snprintf(cx, sizeof(cx), "%d", centerX);
  snprintf(cy, sizeof(cy), "%d", centerY);
  const char * values[KEYS] = { number,
                                videoAuto ? "auto" : VIDEO_INFO[video].key,
                                videoTry >= 0 ? VIDEO_INFO[videoTry].key : nullptr,
                                LANG_CODE[lang],
                                log ? "1" : "0",
                                FILTER_KEY[filter],
                                videoSync ? "1" : "0",
                                verify ? "1" : "0",
                                wifiSsid.c_str(),
                                wifiPassword.c_str(),
                                wifiAccessPoint ? "ap" : "station",
                                apPassword.c_str(),
                                keyboard.c_str(),
                                scan,
                                cx,
                                cy,
                                updatePrereleases ? "prerelease" : "release",
                                joystickSync ? "1" : "0",
                                saver,
                                bluetooth ? "1" : "0",
                                bluetoothShare ? "1" : "0",
                                resetButtonOff ? "1" : "0",
                                easterEggs ? "1" : nullptr,
                                compositeSync ? "1" : "0",
                                THEME_KEYS[theme],
                                MENU_KEYS[menu],
                                boardSync ? "1" : "0",
                                startMsgOff ? "1" : "0",
                                loaderOffer ? "1" : "0",
                                updateCheck ? "1" : "0",
                                dbUpdate ? "1" : "0" };
  bool done[KEYS] = {};

  // line by line from loader.ini to loader.tmp: a copy of the whole file (13 KB, and more while it
  // grows) did not fit next to Bluetooth on a board without PSRAM, and the loader stopped there
  FILE * f = fopen(TMP, "wb");
  if (!f) return false;
  FILE * in = fopen(INI, "rb");
  bool ok = true;
  std::string line, key, value;
  auto put = [&](std::string const & text) { ok = ok && fwrite(text.data(), 1, text.size(), f) == text.size(); };
  auto copy = [&]() {
    int found = -1;
    if (parse(line, key, value))
      for (int i = 0; i < KEYS; ++i)
        if (key == keys[i]) found = i;
    if (found < 0)
      put(line + "\n");
    else if (!done[found]) {
      done[found] = true;
      if (values[found]) put(std::string(keys[found]) + "=" + values[found] + "\n");
    }
    line.clear();
  };
  if (in) {
    char b[128];
    while (fgets(b, sizeof(b), in)) {
      size_t n = strlen(b);
      bool end = n && b[n - 1] == '\n';
      line.append(b, end ? n - 1 : n);
      if (end) copy();
    }
    if (!line.empty()) copy();
    fclose(in);
  }
  for (int i = 0; i < KEYS; ++i)
    if (!done[i] && values[i]) put(std::string(keys[i]) + "=" + values[i] + "\n");
  ok = (fclose(f) == 0) && ok;
  if (!ok) {
    remove(TMP);
    return false;
  }
  remove(INI);
  return rename(TMP, INI) == 0;
}
