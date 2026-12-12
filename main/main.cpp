// Entry point of the loader: starts the board, finds a video mode, reads the card and runs the menu
// until a version of an emulator boots. The WiFi mode (net/net_main.cpp) is the same app, started
// again by a restart (restart.h).
//
// Video mode at power on: 1, 2 or 3 held with Q (VGA 60 Hz), W (VGA 50 Hz) or E (CRT 15 kHz), or 4+W
// (VGA 720x576 50 Hz), as in CPCESP. V alone, the first start or video=auto try the modes in turn.
// Keys of the menu: arrows, PgUp/PgDn and Home/End choose, ENTER boots, F filter, V video mode,
// O options, B Bluetooth, W WiFi mode, C thanks, F1 help, DEL deletes the settings of the version,
// CTRL+ALT+DEL or F12 restart. The files on the card are described in catalog.h.
#include <algorithm>
#include <stdio.h>

#include "esp_heap_caps.h"
#include "esp_ota_ops.h"
#include "esp_timer.h"
#include "fabgl.h"

#include "board.h"
#include "bt.h"
#include "catalog.h"
#include "config.h"
#include "fault.h"
#include "faultlog.h"
#include "fingerprint.h"
#include "input.h"
#include "logger.h"
#include "menu.h"
#include "netmem.h"
#include "restart.h"
#include "sdcard.h"
#include "stats.h"
#include "swap.h"
#include "ui.h"
#include "vddsdio.h"
#include "zxkeyboard.h"

static constexpr int SAFE_CARD_KHZ = 19000;     // the SD clock ESPectrum uses on these boards
static constexpr int BOOT_KEYS_MS = 1500;       // how long the keys held at power on are read
static constexpr int SCAN_VIDEO = -2;           // bootKeys(): V alone, look for a mode
static constexpr int SCROLL_STEP_MS = 20;       // the computers scrolling on the selected card
static constexpr int STATS_MS = 500;            // the diagnosis panel (X) is updated twice a second
static constexpr int ARROW_LIT_MS = 150;        // an arrow of the version box lit after a key
static constexpr int MAX_WAIT_MS = 5000;        // longest wait for a key in the menu loop
static constexpr int BOOT_ERROR_MS = 10000;     // a failure of a boot asked by the web page stays on screen
static constexpr int RADIO_RESTART_MS = 20000;  // after a failed boot that stopped Bluetooth

static fabgl::PS2Controller PS2;
static Ui ui;
static Config config;

RTC_NOINIT_ATTR uint32_t loaderMode;
void networkMain();  // net/net_main.cpp: the WiFi mode, never returns

static int64_t nowMs() { return esp_timer_get_time() / 1000; }

// What the menu shows and works on.
struct MenuState {
  std::vector<Emulator> list;
  std::vector<int> ver;      // the version shown of each emulator
  int sel = 0;               // the emulator selected
  std::string loaded;        // id of the version in the emulator slot; empty if none
  int countdown = 0;         // seconds left before the auto boot; 0 when off
  bool preselected = false;  // the loaded version or default= was found: auto boot allowed
  BootKeys keys;             // the boot keys the selected version is booted with

  bool empty() const { return list.empty(); }  // no emulator images on the card
  Version const & selected() const { return list[sel].versions[ver[sel]]; }
  // full: the whole screen; otherwise only what changed
  void draw(bool full = true) const { ui.menu(list, ver, sel, loaded, countdown, full); }
};

// ---- Keyboard ----

static void waitKey() {
  bool down = false;
  PS2.keyboard()->emptyVirtualKeyQueue();
  do PS2.keyboard()->getNextVirtualKey(&down, -1);
  while (!down);
}

// Waits for a key pressed, at most `ms` (-1: no limit); false if none came.
static bool waitKeyFor(int ms) {
  bool down = false;
  for (int64_t until = nowMs() + ms; ms < 0 || nowMs() < until;)
    if (PS2.keyboard()->getNextVirtualKey(&down, 200) != fabgl::VK_NONE && down) return true;
  return false;
}

static bool ctrlAltDown() {
  auto kb = PS2.keyboard();
  return (kb->isVKDown(fabgl::VK_LCTRL) || kb->isVKDown(fabgl::VK_RCTRL)) &&
         (kb->isVKDown(fabgl::VK_LALT) || kb->isVKDown(fabgl::VK_RALT));
}

static bool isUpKey(fabgl::VirtualKey k) {
  return k == fabgl::VK_UP || k == fabgl::VK_PAGEUP || k == fabgl::VK_KP_PAGEUP || k == fabgl::VK_HOME ||
         k == fabgl::VK_KP_HOME;
}

static bool isDownKey(fabgl::VirtualKey k) {
  return k == fabgl::VK_DOWN || k == fabgl::VK_PAGEDOWN || k == fabgl::VK_KP_PAGEDOWN || k == fabgl::VK_END ||
         k == fabgl::VK_KP_END;
}

// ---- Start-up ----

static bool mountCard() { return sdMount(SAFE_CARD_KHZ); }

// Remounts the card with the clock of loader.ini, or back to the safe one if the card does not answer.
static void setCardClock(int kHz) {
  if (kHz != SAFE_CARD_KHZ) {
    sdUnmount();
    if (!sdMount(kHz)) {
      LOG("SD clock %d kHz failed, using %d", kHz, SAFE_CARD_KHZ);
      if (!mountCard()) restartToMenu();
    }
  }
  LOG("SD clock %d kHz", sdClockKHz());
}

// The video mode is only set once per boot: switching it while running proved unreliable, so the
// loader restarts into itself instead.
static void startVideo(VideoMode mode) {
  int64_t t = nowMs();
  ui.begin(&PS2, mode, config.centerX, config.centerY);
  LOG("video mode %d ready in %d ms, %u bytes free", mode, (int)(nowMs() - t), (unsigned)esp_get_free_heap_size());
}

// Without a card the settings are unknown: the message in VGA until a card answers, then a restart.
static void mountCardOrWait() {
  if (mountCard()) return;
  startVideo(VIDEO_VGA);
  ui.message(S_INSERT_SD);
  do vTaskDelay(pdMS_TO_TICKS(1000));
  while (!mountCard());
  restartToMenu();
}

// The board, the keyboards and joysticks, and the card. Returns when the keyboard started to be read;
// netFreed: the static memory of the WiFi code given to the heap (the menu does not use it).
static int64_t startBoard(BoardInfo & board, size_t & netFreed) {
  netFreed = netMemoryRelease();
  board = detectBoard();   // before PS/2: it uses GPIO 26 and 27 for a moment
  inputBegin(PS2, board);  // keyboard and joysticks (DB9 adapter)
  if (board.zxKeyboard || board.mcpKeyboard)
    zxStart(PS2.keyboard(), board.zxKeyboard ? ZX_SHIFT_REGISTER : ZX_MCP23017);  // into the same queue
  int64_t keyboardStart = nowMs();
  mountCardOrWait();
  return keyboardStart;
}

// loader.ini, and what the board found, given to the screens and to the rest of the loader.
static void applySettings(BoardInfo & board, size_t netFreed) {
  config.load();
  ui.lang = config.lang;
  setTheme(config.theme);
  ui.layout = config.menu;
  ui.filter = config.filter;
  ui.videoSync = config.videoSync;
  ui.verify = config.verify;
  logToCard(config.log);
  if (config.ps2Port2) inputStartPort1();  // the second PS/2 port, unless ps2_port2=off
  setCardClock(config.sdKHz);
  // reset reason (esp_system.h): 1 power on, 3 software, 4 panic, 5-7 watchdogs, 9 brownout
  esp_reset_reason_t reason = esp_reset_reason();
  LOG("version %s, autoboot %d s, video %d, try %d, reset reason %d", esp_ota_get_app_description()->version,
      config.autoboot, config.video, config.videoTry, (int)reason);
  if (reason == ESP_RST_PANIC || reason == ESP_RST_INT_WDT || reason == ESP_RST_TASK_WDT || reason == ESP_RST_WDT ||
      reason == ESP_RST_BROWNOUT)
    LOG("the loader was restarted by a fault (reason %d)", (int)reason);
  faultAtStart("menu");  // the fault that restarted it, to the log and to the card (faultlog.h)
  LOG("memory: %u bytes of the WiFi code given to the heap, %u free", (unsigned)netFreed,
      (unsigned)esp_get_free_heap_size());
  board.sdMiso = sdMisoPin();
  classifyBoard(board);
  ui.board = boardShortName(board) ? boardShortName(board) : "";
  ui.membrane = board.zxKeyboard || board.mcpKeyboard;
  ui.keyboard = inputKeyboard();  // port 0 answered its reset (port 1 may tell later)
  LOG("PS/2 keyboard %s", ui.keyboard ? "found" : "not found yet");
  hostBoard.psramKB = board.psramKB;
  dbStart();  // the list of known images of the card, when newer than the one built in
  hostBoard.board = board.board;
  hostBoard.espectrumPlus = board.board == BOARD_ESPECTRUM_PLUS;
  hostBoard.zxBoard = board.zxKeyboard || board.mcpKeyboard;
  LOG("%s", boardSummary(board).c_str());
}

// ---- Video mode ----

// Keys held at power on, as in the emulators: 1, 2 or 3 and Q, W or E, or 4+W. Returns the mode,
// -1 if none, or SCAN_VIDEO for V alone.
static int bootKeys(int64_t until) {
  auto kb = PS2.keyboard();
  int digit = 0;
  char letter = 0;
  std::string seen;  // for the log: what the keyboard sent
  do {
    bool down = false;
    fabgl::VirtualKey k;
    while ((k = kb->getNextVirtualKey(&down, 0)) != fabgl::VK_NONE) {
      if (!down) continue;
      if (seen.size() < 60) seen += std::to_string((int)k) + " ";
      switch (k) {
      case fabgl::VK_1: digit = 1; break;
      case fabgl::VK_2: digit = 2; break;
      case fabgl::VK_3: digit = 3; break;
      case fabgl::VK_4: digit = 4; break;
      case fabgl::VK_q:
      case fabgl::VK_Q: letter = 'Q'; break;
      case fabgl::VK_w:
      case fabgl::VK_W: letter = 'W'; break;
      case fabgl::VK_e:
      case fabgl::VK_E: letter = 'E'; break;
      case fabgl::VK_v:
      case fabgl::VK_V: letter = 'V'; break;
      default: break;
      }
    }
    // a digit already down before the keyboard started sends no key: read its state too
    static const fabgl::VirtualKey DIGITS[] = { fabgl::VK_1, fabgl::VK_2, fabgl::VK_3, fabgl::VK_4 };
    for (int i = 0; i < 4; ++i)
      if (kb->isVKDown(DIGITS[i])) digit = i + 1;
    if (digit && letter && letter != 'V') {
      LOG("boot keys: %d+%c (keys %s)", digit, letter, seen.c_str());
      return videoFromKeys(digit, letter);
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  } while (nowMs() < until);
  LOG("boot keys: none complete, keyboard %s, keys seen: %s", kb->isKeyboardAvailable() ? "ok" : "not answering",
      seen.empty() ? "none" : seen.c_str());
  return letter == 'V' || kb->isVKDown(fabgl::VK_v) || kb->isVKDown(fabgl::VK_V) ? SCAN_VIDEO : -1;
}

// Tries the modes one by one, the most compatible first, until a key is pressed: any key or button,
// as the fire button of a joystick of one button is not ENTER, and whoever sees the picture keeps it.
static VideoMode scanVideo() {
  static const VideoMode ORDER[] = { V_VGA400_60, V_VGA720X576_50, V_VGA384_60, V_VGA384_50, V_VGA400_50,
                                     V_VGA720_60, V_VGA720_50,     V_CRT384,    V_CRT768 };
  const int count = sizeof(ORDER) / sizeof(ORDER[0]);
  ui.begin(&PS2, ORDER[0], config.centerX, config.centerY);
  ui.loadImages({});
  PS2.keyboard()->emptyVirtualKeyQueue();
  for (int i = 0;; i = (i + 1) % count) {
    if (i) ui.setMode(ORDER[i], config.centerX, config.centerY);
    LOG("video scan: %s", VIDEO_INFO[ORDER[i]].key);
    int64_t end = nowMs() + config.scanSeconds * 1000;
    for (int shown = -1;;) {
      int left = (int)((end - nowMs() + 999) / 1000);
      if (left <= 0) break;
      if (left != shown) ui.scanScreen(shown = left);
      bool down = false;
      auto k = PS2.keyboard()->getNextVirtualKey(&down, 100);
      if (down && k != fabgl::VK_NONE) return ORDER[i];
    }
  }
}

// Saves `mode` in loader.ini to be tried, and restarts to show it.
static void tryVideoMode(int mode) {
  if (mode < 0 || mode == config.video || (mode == V_CRT384 && config.video == V_CRT384_2E)) return;
  config.videoTry = mode;
  if (config.save()) restartToMenu();
  config.videoTry = -1;
}

static void saveVideoMode(VideoMode mode) {
  config.video = mode;
  config.videoAuto = false;
  config.save();
}

// Starts the video mode of this boot: the keys held at power on (they win over everything and need
// no confirmation: they are the way back to a picture), a mode being tried after the V key, a search
// of the modes, or the one of loader.ini. trying: the mode must be confirmed in the menu.
static VideoMode startVideoMode(int64_t keyboardStart, bool & trying) {
  int forced = bootKeys(keyboardStart + BOOT_KEYS_MS);
  bool scan = forced == SCAN_VIDEO || (forced < 0 && config.videoTry < 0 && (config.created || config.videoAuto));
  if (forced >= 0) {
    LOG("video mode %s forced with %s", VIDEO_INFO[forced].key, VIDEO_INFO[forced].keys);
    config.videoTry = -1;
    saveVideoMode((VideoMode)forced);
  }
  trying = config.videoTry >= 0;
  VideoMode mode = trying ? (VideoMode)config.videoTry : config.video;
  if (trying) {
    // forgotten before it is shown: a reset or a power cut goes back to the old mode
    config.videoTry = -1;
    config.save();
  }
  if (scan) {
    mode = scanVideo();
    LOG("video mode %s chosen in the search", VIDEO_INFO[mode].key);
    saveVideoMode(mode);
  } else
    startVideo(mode);
  if (config.created) {
    // the first start: the language, by its flag (then in the options, O)
    ui.loadImages({});
    ui.firstLanguage(config);
    ui.lang = config.lang;
    LOG("language %s chosen at the first start", LANG_CODE[config.lang]);
    config.save();
  }
  return mode;
}

// ---- Catalogue ----

static std::string cardSize() {
  uint64_t bytes = sdCapacity();
  char text[24];
  if (!bytes) return "OK";
  if (bytes >= 1000000000ull)
    snprintf(text, sizeof(text), "%u GB", (unsigned)((bytes + 500000000ull) / 1000000000ull));
  else
    snprintf(text, sizeof(text), "%u MB", (unsigned)(bytes / 1000000));
  return text;
}

// Moves the selected version to one the filter shows.
static void applyFilter(MenuState & m) {
  if (m.empty()) return;
  m.ver[m.sel] = snapVersion(visibleVersions(m.list[m.sel], ui.filter, m.loaded, ui.pinned), m.ver[m.sel]);
  saveCompatCache(m.list);
}

// The emulators on the card, with the start-up screen telling what is ready. Everything is read
// before asking about the video mode, so the menu appears right after the answer.
static void readCard(MenuState & m, VideoMode mode) {
  ui.splash();
  ui.splashRow(0, S_SPLASH_CARD, cardSize());
  ui.splashRow(1, S_SPLASH_BOARD, ui.board.empty() ? STRINGS[S_BOARD_SHORT_UNKNOWN][ui.lang] : ui.board, CYAN);
  ui.splashRow(2, S_SPLASH_VIDEO, VIDEO_INFO[mode].name, CYAN);
  ui.splashRow(3, S_SPLASH_EMULATORS, "");

  int64_t t = nowMs();
  ui.splashStep(S_STEP_CARD);
  createFolders();
  m.list = scanCatalog();  // the emulators with at least one image: one card each
  LOG("%d emulators found in %d ms", (int)m.list.size(), (int)(nowMs() - t));
  int versions = 0;
  for (auto const & e : m.list) versions += e.versions.size();
  ui.splashRow(3, S_SPLASH_EMULATORS, std::to_string(m.list.size()));
  ui.splashRow(4, S_SPLASH_VERSIONS, std::to_string(versions));
  ui.splashStep(S_STEP_LOGOS);
  ui.loadImages(m.list);
  // fingerprints and what each image needs, with the dates that put the versions in order: before
  // any version is chosen by its place
  ui.splashStep(S_STEP_FINGERPRINTS);
  loadFingerprints(m.list);

  // the version shown first: the loaded one, else the last booted or the default of each emulator;
  // default= in loader.ini wins over both
  m.loaded = loadedId();
  m.ver.assign(m.list.size(), 0);
  for (int i = 0; i < (int)m.list.size(); ++i) {
    int last = rememberedVersion(m.list[i]);
    m.ver[i] = last >= 0 ? last : defaultVersion(m.list[i]);
    for (int j = 0; j < (int)m.list[i].versions.size(); ++j)
      if (m.list[i].versions[j].id == m.loaded) {
        m.sel = i;
        m.ver[i] = j;
        m.preselected = true;
      }
  }
  if (!config.defaultBoot.empty()) {
    int e, v;
    if (findVersion(m.list, config.defaultBoot, e, v)) {
      m.sel = e;
      if (v >= 0) m.ver[e] = v;
      ui.pinned = m.list[e].versions[m.ver[e]].id;
      m.preselected = true;
    } else
      LOG("default=%s not found", config.defaultBoot.c_str());
  }
  applyFilter(m);
  LOG("card read in %d ms, loaded: %s", (int)(nowMs() - t), m.loaded.empty() ? "none" : m.loaded.c_str());
}

// ---- Booting ----

// reset_button_off is taken by the first emulator booted that has the setting (read in its image).
// It is saved as off before booting, since the emulator starts at once, and given back if the boot
// fails.
static bool takeResetButtonOff(Version const & v) {
  if (!config.resetButtonOff || v.features < 0 || !(v.features & FEATURE_RST_BUTTON)) return false;
  config.resetButtonOff = false;
  config.save();
  return true;
}

static void giveBackResetButtonOff(bool taken) {
  if (!taken) return;
  config.resetButtonOff = true;
  config.save();
}

// The answers of the menu while it flashes a version asked for on the web page: nobody may be at the
// board, so the questions answer themselves (the settings of another version are copied; damaged
// settings or images are not used, and the flashing stops).
struct WebAnswers : SwapUi {
  void step(Str s, std::string const & detail) override { ui.step(s, detail); }
  const char * translate(Str s) override { return ui.translate(s); }
  void progress(int percent) override { ui.progress(percent); }
  bool confirmCopy(std::string const & fromId) override {
    LOG("web: settings of %s copied", fromId.c_str());
    return true;
  }
  bool confirm(Str question) override {
    LOG("web: question %d answered no", (int)question);
    return false;
  }
  void notice(Str s) override { ui.notice(s); }
};

// Flashes the version `v` and, if `boot`, starts it (then it does not return); otherwise returns after
// flashing. reset_button_off goes to it when it has the setting.
static Failure launchVersion(Version const & v, SwapUi & answers, bool shareBluetooth, bool boot, BootKeys keys = {},
                             void (*quiet)() = nullptr) {
  LaunchSettings s;
  s.quiet = quiet;
  s.videoMode = config.videoSync ? config.video : -1;
  s.keys = keys;
  s.compositeSync = config.videoSync && isCrtMode(config.video) ? config.compositeSync : -1;
  s.joystick = config.joystickSync;
  s.bluetooth = shareBluetooth;
  s.resetButtonOff = takeResetButtonOff(v);
  s.easterEggs = config.easterEggs;
  s.boardSync = config.boardSync;
  s.startMsgOff = config.boardSync && config.startMsgOff;
  bool resetOff = s.resetButtonOff;
  Failure failure = launch(v, answers, s, boot);
  if (failed(failure)) giveBackResetButtonOff(resetOff);
  return failure;
}

// A version chosen on the web page of the WiFi mode (/api/boot): "<id>" boots it, "<id>\tflash"
// flashes it and goes back to the WiFi mode.
static void webRequest(MenuState & m) {
  FILE * f = fopen(BOOT_REQUEST, "rb");
  if (!f) return;
  char line[160] = "";
  if (!fgets(line, sizeof(line), f)) line[0] = 0;
  fclose(f);
  remove(BOOT_REQUEST);
  std::string request = line, id = request.substr(0, request.find('\t'));
  bool stay = request.find("\tflash") != std::string::npos;
  Version const * version = nullptr;
  for (auto const & e : m.list)
    for (auto const & v : e.versions)
      if (v.id == id) version = &v;
  LOG("web: %s %s%s", stay ? "flash" : "boot", id.c_str(), version ? "" : " (not found)");
  if (!version) {
    if (stay) restartToNetwork();
    return;
  }
  m.draw();
  WebAnswers answers;
  Failure failure = launchVersion(*version, answers, config.bluetoothShare && config.bluetooth, !stay);
  if (failed(failure)) {
    ui.error(failure);
    waitKeyFor(BOOT_ERROR_MS);
  }
  if (stay) restartToNetwork();  // flashed (or not, as the screen and the log say): back to the page
  m.loaded = loadedId();
}

// A new version of the loader left on the card by the WiFi mode (or the second step of its
// installation). Only returns when there is nothing to install, or on failure.
static void installLoaderUpdate(MenuState & m) {
  // nothing to do, as nearly always: the start-up screen stays (the menu was drawn here, and what
  // the start-up said next, "Starting Bluetooth", went over it)
  if (!loaderUpdatePending() && !restoreAfterUpdatePending()) return;
  m.draw();
  Failure f = updateLoader(ui);
  if (!failed(f)) f = restoreAfterUpdate(ui, LaunchSettings());
  if (failed(f)) {
    ui.error(f);
    waitKey();
  }
  m.loaded = loadedId();  // none after the first step of an update that failed later
  m.draw();
}

// The checks before booting the selected version; false if it must not boot now.
static bool readyToBoot(MenuState & m, FingerprintWorker & fingerprints) {
  if (m.empty()) return false;
  if (visibleVersions(m.list[m.sel], ui.filter, m.loaded, ui.pinned).empty()) return false;  // none of the kind
  Version const & v = m.selected();
  if (v.app()) {
    // an update file (.upg) is only known by its fingerprint: computed now if it is not yet, and one
    // the database does not know is only flashed if the user says so
    if (v.check == CHECK_PENDING) {
      ui.step(S_WAIT, v.shown());
      while (v.check == CHECK_PENDING && !fingerprints.skips(v) && !fingerprints.idle(m.list))
        fingerprints.step(m.list, &v, 65536);
    }
    LOG("update file %s: fingerprint %d, version %s", v.id.c_str(), v.check, v.shown().c_str());
    if (v.check != CHECK_OFFICIAL && v.check != CHECK_KNOWN && !ui.confirm(S_Q_FORCE)) return false;
  } else if (config.verify && v.check == CHECK_MISMATCH && !ui.confirm(S_Q_MISMATCH))
    return false;
  return true;
}

// The pads are let go and the radio stops: the flash is written with nothing else running. launch()
// calls it when its questions are answered (a Bluetooth pad answers them too).
static bool radioStopped = false;
static void stopRadio() {
  if (!bluetoothStop()) return;
  radioStopped = true;
  LOG("Bluetooth stopped");
}

// Flashes and boots the selected version; on failure says why and comes back to the menu.
static void bootSelected(MenuState & m, FingerprintWorker & fingerprints) {
  fingerprints.stop();  // the card is needed for flashing
  rememberVersion(m.selected().id);
  BtStatus bt = bluetoothStatus();
  bool radio = bt == BT_ON || bt == BT_STARTING;
  radioStopped = false;
  // Without PSRAM the memory Bluetooth took does not come back, and unzipping an image needs 47 KB of
  // the 47 left: the menu starts again and flashes it before Bluetooth, as a version chosen on the page
  // (not the one already in the emulator slot, which starts without opening its file)
  Version const & chosen = m.selected();
  if (radio && hostBoard.psramKB <= 0 && !chosen.entry.empty() && !inEmulatorSlot(chosen)) {
    FILE * f = fopen(BOOT_REQUEST, "wb");
    if (f) {
      fprintf(f, "%s\tboot\n", chosen.id.c_str());
      fclose(f);
      stopRadio();
      LOG("%s is in a zip: flashed after a restart, without Bluetooth", chosen.id.c_str());
      ui.step(S_WAIT);
      restartToMenu();
    }
  }
  ui.error(launchVersion(m.selected(), ui, config.bluetoothShare && radio, true, m.keys, stopRadio));
  // Bluetooth only comes back with a restart: after a key, or by itself (a pad cannot press one now)
  if (radioStopped) {
    waitKeyFor(RADIO_RESTART_MS);
    restartToMenu();
  }
  waitKey();
  m.loaded = loadedId();
  PS2.keyboard()->emptyVirtualKeyQueue();
  m.draw();
}

// ---- Menu loop ----

// What changes by itself while the menu waits for keys, logged and shown at the foot of the menu.
struct Watch {
  int btRevision = -1, btState = -1;
  bool btKeyboardPaired = false;

  // A keyboard the emulators read besides the membrane: a PS/2 one, or a Bluetooth one they get. With it
  // an emulator that does not read the membrane (MSPX) is not warned about (catalog.h, otherKeyboard).
  void otherKeyboard(MenuState const & m) {
    bool other =
        inputKeyboard() || (btKeyboardPaired && config.bluetooth && config.bluetoothShare && hostBoard.psramKB != 0);
    if (other == hostBoard.otherKeyboard) return;
    hostBoard.otherKeyboard = other;
    if (hostBoard.zxBoard) LOG("a keyboard besides the membrane: %s", other ? "yes" : "no");
    m.draw();
  }

  // Bluetooth pads connected or paired: logged, and the mark at the foot of the menu.
  void bluetooth(MenuState const & m) {
    if (bluetoothRevision() == btRevision) return;
    btRevision = bluetoothRevision();
    BtPad pads[BT_PADS_MAX];
    int count = bluetoothPads(pads), connected = 0;
    for (int i = 0; i < count; ++i) connected += pads[i].seat >= 0;
    BtStatus status = bluetoothStatus();
    int mark = status == BT_ON || status == BT_STARTING ? (bluetoothPairingLeft() > 0 ? 2 : 1) : 0;
    int state = (int)status * 10000 + mark * 1000 + count * 10 + connected;  // what the log says
    if (state != btState) {
      btState = state;
      for (int i = 0; i < count; ++i)
        if (pads[i].seat >= 0)
          LOG("Bluetooth %s %s: %s", pads[i].keyboard ? "keyboard" : "pad",
              pads[i].keyboard ? "" : std::to_string(pads[i].seat + 1).c_str(), pads[i].name);
      LOG("Bluetooth status %d%s, %d paired, %d connected, %u bytes free, largest block %u", (int)status,
          mark == 2 ? " (pairing)" : "", count, connected, (unsigned)esp_get_free_heap_size(),
          (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
    }
    bool keyboard = false;
    btKeyboardPaired = false;
    for (int i = 0; i < count; ++i) {
      keyboard = keyboard || (pads[i].keyboard && pads[i].seat >= 0);
      btKeyboardPaired = btKeyboardPaired || pads[i].keyboard;
    }
    otherKeyboard(m);
    if (mark != ui.btMark || connected != ui.btConnected || keyboard != ui.btKeyboard) {
      ui.btMark = mark;
      ui.btConnected = connected;
      ui.btKeyboard = keyboard;
      m.draw();
    }
  }

  // A joystick shows itself with its first button: logged and marked at the foot of the menu, whose
  // texts name the keys of what was used last, joystick or keyboard.
  void inputs(MenuState const & m) {
    bool mouse = inputMousePorts() != 0;
    if (inputPads() == ui.pads && inputPadTypes() == ui.padTypes && inputPadLast() == ui.pad &&
        inputPadKind() == ui.padKind && inputKeyboard() == ui.keyboard && mouse == ui.ps2Mouse)
      return;
    for (int p = 0; p < 2; ++p) {
      int type = inputPadTypes() >> (4 * p) & 15;
      if (type != (ui.padTypes >> (4 * p) & 15))
        LOG("joystick %d: %s", p + 1,
            type == PADTYPE_MEGADRIVE   ? "Mega Drive pad (DB9 adapter)"
            : type == PADTYPE_BLUETOOTH ? "Bluetooth pad"
                                        : "joystick (DB9 adapter)");
    }
    ui.pads = inputPads();
    ui.padTypes = inputPadTypes();
    ui.ps2Mouse = mouse;
    ui.pad = inputPadLast();
    ui.padKind = inputPadKind();
    if (inputKeyboard() && !ui.keyboard) LOG("PS/2 keyboard found");
    ui.keyboard = inputKeyboard();
    otherKeyboard(m);
    m.draw();
  }
};

static void showOptions() {
  ui.options(config);
  // saved and applied at once
  ui.lang = config.lang;
  ui.layout = config.menu;
  ui.verify = config.verify;
  ui.videoSync = config.videoSync;
  logToCard(config.log);
  if (!config.save()) {
    ui.error({ S_ERR_SAVE, "loader.ini" });
    waitKey();
  }
  LOG("options: language %s, verify %d, video sync %d, csync %d, joystick sync %d, board sync %d, start message off "
      "%d, "
      "log %d, loader offer %d, update check %d, prereleases %d, autoboot %d, screen saver %d min, scan %d s, center "
      "%d %d",
      LANG_CODE[config.lang], config.verify, config.videoSync, config.compositeSync, config.joystickSync,
      config.boardSync, config.startMsgOff, config.log, config.loaderOffer, config.updateCheck,
      config.updatePrereleases, config.autoboot, config.screensaver, config.scanSeconds, config.centerX,
      config.centerY);
}

// DEL deletes the settings saved for the selected version, after asking; CTRL+ALT+DEL restarts the
// loader, as ESPectrum does with the ESP32.
static void deleteSettings(MenuState & m) {
  if (ctrlAltDown()) restartToMenu();
  if (m.empty() || !ui.confirm(S_Q_RESET)) return;
  Failure f = resetSettings(m.selected());
  if (failed(f)) {
    ui.error(f);
    waitKey();
  } else
    ui.notice(S_RESET_DONE);
}

// A key pressed in the menu. Returns true if the selected version must boot; partial: only what
// changed has to be drawn again.
// A digit and a letter held together: the boot keys of the emulators (see BootKeys). Either can come
// last, but W alone opens the WiFi mode, so the digit first is the safe way.
static BootKeys bootKeysOf(fabgl::VirtualKey k) {
  static const char LETTERS[] = "QWEZ";
  static const fabgl::VirtualKey UPPER[] = { fabgl::VK_Q, fabgl::VK_W, fabgl::VK_E, fabgl::VK_Z };
  static const fabgl::VirtualKey LOWER[] = { fabgl::VK_q, fabgl::VK_w, fabgl::VK_e, fabgl::VK_z };
  static const fabgl::VirtualKey DIGITS[] = { fabgl::VK_1, fabgl::VK_2, fabgl::VK_3, fabgl::VK_4 };
  auto kb = PS2.keyboard();
  BootKeys keys;
  for (int i = 0; i < 4; ++i) {
    if (k == UPPER[i] || k == LOWER[i] || kb->isVKDown(UPPER[i]) || kb->isVKDown(LOWER[i])) keys.letter = LETTERS[i];
    if (k == DIGITS[i] || kb->isVKDown(DIGITS[i])) keys.digit = i + 1;
  }
  bool isDigit = std::find(std::begin(DIGITS), std::end(DIGITS), k) != std::end(DIGITS);
  bool isLetter = std::find(std::begin(UPPER), std::end(UPPER), k) != std::end(UPPER) ||
                  std::find(std::begin(LOWER), std::end(LOWER), k) != std::end(LOWER);
  return keys && (isDigit || isLetter) ? keys : BootKeys{};
}

// nothing: the key does nothing here (the screen stays as it is).
static bool handleKey(MenuState & m, fabgl::VirtualKey k, FingerprintWorker & fingerprints, bool & partial,
                      bool & nothing) {
  // a digit held and a letter: the selected version boots with them (W is then not the WiFi mode)
  m.keys = bootKeysOf(k);
  if (m.keys) {
    LOG("boot keys in the menu: %d+%c", m.keys.digit, m.keys.letter);
    return !m.empty();
  }
  int count = m.list.size();
  std::vector<int> visible;
  if (count > 0) visible = visibleVersions(m.list[m.sel], ui.filter, m.loaded, ui.pinned);
  auto move = [&](int delta, bool wrap) {
    if (count > 0) m.ver[m.sel] = stepVersion(visible, m.ver[m.sel], delta, wrap);
  };
  partial = true;
  switch (k) {
  // up to three cards, all on the screen, go round; a longer row that scrolls stops at its ends
  case fabgl::VK_LEFT:
    if (count > 3 && m.sel == 0) break;
    if (count > 0) m.sel = (m.sel + count - 1) % count;
    applyFilter(m);
    break;
  case fabgl::VK_RIGHT:
    if (count > 3 && m.sel == count - 1) break;
    if (count > 0) m.sel = (m.sel + 1) % count;
    applyFilter(m);
    break;
  case fabgl::VK_UP: move(-1, true); break;
  case fabgl::VK_DOWN: move(1, true); break;
  case fabgl::VK_PAGEUP:
  case fabgl::VK_KP_PAGEUP: move(-10, false); break;
  case fabgl::VK_PAGEDOWN:
  case fabgl::VK_KP_PAGEDOWN: move(10, false); break;
  case fabgl::VK_HOME:
  case fabgl::VK_KP_HOME: move(-(int)visible.size(), false); break;
  case fabgl::VK_END:
  case fabgl::VK_KP_END: move(visible.size(), false); break;
  case fabgl::VK_f:
  case fabgl::VK_F:
    ui.filter = config.filter = (Filter)((ui.filter + 1) % FILTER_COUNT);
    config.save();
    applyFilter(m);
    break;
  case fabgl::VK_F12: restartToMenu();  // ESP32 reset, as in ESPectrum
  case fabgl::VK_v:
  case fabgl::VK_V: {
    int chosen = ui.chooseVideo();
    if (ui.videoSync != config.videoSync) {
      config.videoSync = ui.videoSync;
      config.save();
    }
    tryVideoMode(chosen);
    partial = false;
    break;
  }
  case fabgl::VK_F1:
    ui.help();  // until a key that is not an arrow
    partial = false;
    break;
  case fabgl::VK_w:
  case fabgl::VK_W:
    fingerprints.stop();
    ui.step(S_NET_START);
    LOG("WiFi mode");
    logMemory("leaving the menu");
    restartToNetwork();  // the same app, started again with all the memory for WiFi
  case fabgl::VK_x:
  case fabgl::VK_X:
    // the diagnosis panel on or off; off, the screen is drawn again under it
    ui.statsShown = !ui.statsShown;
    LOG("diagnosis panel %s", ui.statsShown ? "on" : "off");
    partial = ui.statsShown;
    break;
  case fabgl::VK_c:
  case fabgl::VK_C:
    ui.credits();
    partial = false;
    break;
  case fabgl::VK_b:
  case fabgl::VK_B:
    ui.bluetooth(config);
    partial = false;
    break;
  case fabgl::VK_o:
  case fabgl::VK_O:
    showOptions();
    partial = false;
    break;
  case fabgl::VK_DELETE:
  case fabgl::VK_KP_DELETE:
  case fabgl::VK_BACKSPACE:  // DELETE on the membrane
    deleteSettings(m);
    partial = false;
    break;
  case fabgl::VK_RETURN:
  case fabgl::VK_KP_ENTER: return true;
  default: nothing = true; break;
  }
  return false;
}

// Waits for keys and does what they ask until a version boots (which does not return), meanwhile
// computing fingerprints, scrolling the selected card, counting down to the auto boot and running
// the screen saver.
static void runMenu(MenuState & m) {
  int64_t deadline = nowMs() + m.countdown * 1000;
  FingerprintWorker fingerprints;
  Watch watch;
  int64_t arrowUntil = 0;     // an arrow of the version box is lit until then
  int64_t lastKey = nowMs();  // for the screen saver
  int64_t scrollAt = nowMs();
  int64_t statsAt = 0;  // the diagnosis panel is updated then
  for (;;) {
    // fingerprints are computed in small steps while no key is waiting
    bool working = !fingerprints.idle(m.list);
    int wait = working ? 0 : m.countdown > 0 ? 100 : -1;
    if (arrowUntil) wait = std::max<int>(0, std::min<int64_t>(wait < 0 ? 1000 : wait, arrowUntil - nowMs()));
    // the screen saver after screensaver= minutes without a key (not while counting down to a boot)
    int64_t saverAt = config.screensaver && m.countdown <= 0 ? lastKey + config.screensaver * 60000LL : 0;
    if (saverAt) wait = std::max<int>(0, std::min<int64_t>(wait < 0 ? saverAt - nowMs() : wait, saverAt - nowMs()));
    wait = wait < 0 ? MAX_WAIT_MS : std::min(wait, MAX_WAIT_MS);
    wait = std::max<int>(0, std::min<int64_t>(wait, scrollAt - nowMs()));
    if (ui.statsShown) wait = std::max<int>(0, std::min<int64_t>(wait, statsAt - nowMs()));

    bool down = false;
    // the buttons of the pads do what they do in the menu while it waits, and answer in what it opens
    inputPadScreen(PADSCREEN_MENU);
    fabgl::VirtualKey k = PS2.keyboard()->getNextVirtualKey(&down, wait);
    inputPadScreen(PADSCREEN_OTHER);
    if (nowMs() >= scrollAt) {
      ui.scrollModels();
      scrollAt = nowMs() + SCROLL_STEP_MS;
    }
    watch.bluetooth(m);
    if (arrowUntil && nowMs() >= arrowUntil) {
      arrowUntil = 0;
      ui.versionArrows(-1);
    }
    if (k != fabgl::VK_NONE)
      lastKey = nowMs();
    else if (saverAt && nowMs() >= saverAt) {
      LOG("screen saver");
      ui.screensaver();
      lastKey = nowMs();
      m.draw();
      continue;
    }
    if (working && k == fabgl::VK_NONE) {
      Version const & shown = m.selected();
      // small steps: the computers on the selected card keep scrolling meanwhile
      Version const * finished = fingerprints.step(m.list, &shown, 8192);
      if (finished) {
        LOG("fingerprint %s: %d%s%s", finished->id.c_str(), finished->check, finished->dbVersion ? " " : "",
            finished->dbVersion ? finished->dbVersion : "");
        if (finished == &shown) m.draw(false);
      }
    }
    watch.inputs(m);
    if (ui.statsShown && nowMs() >= statsAt) {
      ui.statsPanel();
      statsAt = nowMs() + STATS_MS;
    }

    bool boot = false;
    if (k != fabgl::VK_NONE && down) {
      bool counting = m.countdown > 0;  // any key stops the auto boot: its line goes
      m.countdown = 0;
      bool partial = false, nothing = false;
      boot = handleKey(m, k, fingerprints, partial, nothing);
      if (!boot && nothing && !counting) {
        // a key that does nothing: nothing is drawn again (the screen blinked)
      } else if (!boot) {
        PS2.keyboard()->emptyVirtualKeyQueue();
        m.draw(!partial);
        ui.statsFramed = false;  // the panel goes over what was drawn, at once
        statsAt = 0;
        // the arrow of the way the version moved lights up for a moment, so the key is seen
        if (!m.empty() && (isUpKey(k) || isDownKey(k))) {
          ui.versionArrows(isUpKey(k) ? 2 : 3);
          arrowUntil = nowMs() + ARROW_LIT_MS;
        }
      }
    } else if (m.countdown > 0) {
      // measured against the clock, so key releases or slow redraws cannot stall it
      int left = (int)((deadline - nowMs() + 999) / 1000);
      if (left <= 0) {
        m.countdown = 0;
        boot = true;
      } else if (left != m.countdown) {
        m.countdown = left;
        ui.countdown(m.countdown);
      }
    }
    if (boot && !readyToBoot(m, fingerprints)) {
      boot = false;
      m.draw();
    }
    if (boot) bootSelected(m, fingerprints);
  }
}

extern "C" void app_main() {
  fixFlashVoltage();  // vddsdio.h: back to 3.3 V if the reset button left the PSRAM out
  if (loaderMode == LOADER_MODE_NETWORK) {
    loaderMode = 0;  // a reset from there comes back to the menu
    networkMain();
  }
  loaderMode = 0;

  BoardInfo board;
  size_t netFreed = 0;
  int64_t keyboardStart = startBoard(board, netFreed);
  applySettings(board, netFreed);
  bool trying = false;
  videoCompositeSync(config.compositeSync);
  VideoMode mode = startVideoMode(keyboardStart, trying);
  if (inputCheckMouse()) LOG("PS/2 mouse on port 0");

  // a loader update goes on at once, on a black screen: reading the card and the menu are for later
  if (loaderUpdatePending()) {
    ui.clear();
    Failure f = updateLoader(ui);  // restarts when it goes on
    if (failed(f)) {
      ui.error(f);
      waitKey();
    }
  }

  MenuState m;
  readCard(m, mode);
  logMemory("card read");
  installLoaderUpdate(m);
#ifdef LOADER_TEST_BLUETOOTH
  // test builds (tools/build_nopsram.sh): Bluetooth before the request of the page, so its memory is
  // measured from the WiFi mode (flash and stay), nobody at the board
  bluetoothBegin(true, nullptr, "");
  vTaskDelay(pdMS_TO_TICKS(8000));
  logMemory("test, Bluetooth on");
#endif
  webRequest(m);

  // Bluetooth pads, or their memory back to the heap; after the update above, which writes the flash
  // and restarts
#ifndef LOADER_TEST_BLUETOOTH
  // Without PSRAM an image inside a zip cannot be unzipped next to Bluetooth: the new ones get their
  // fingerprint, and what they need, now (once: the card keeps them)
  if (config.bluetooth && board.psramKB <= 0) {
    FingerprintWorker zips;
    for (auto const & e : m.list)
      for (auto const & v : e.versions) {
        if (v.entry.empty()) continue;
        if (v.check == CHECK_PENDING || v.features < 0) ui.splashStep(S_STEP_FINGERPRINTS);
        while ((v.check == CHECK_PENDING || v.features < 0) && !zips.skips(v) && !zips.idle(m.list))
          zips.step(m.list, &v, 65536);
      }
  }
  if (config.bluetooth) ui.splashStep(S_STEP_BLUETOOTH);
  bluetoothBegin(config.bluetooth, config.bluetoothShare ? emulatorSpace(m.loaded) : nullptr, m.loaded);
  // the start-up screen says so until it is on (half a second; 3 at most), then the menu
  for (int i = 0; i < 60 && bluetoothStatus() == BT_STARTING; ++i) vTaskDelay(pdMS_TO_TICKS(50));
#endif

  if (trying) {
    m.draw();
    PS2.keyboard()->emptyVirtualKeyQueue();
    if (!ui.confirmVideoMode()) restartToMenu();
    saveVideoMode(mode);
  }
  // auto boot only if something is loaded or default= is set, and not right after changing the video mode
  m.countdown = m.preselected && !trying ? config.autoboot : 0;
  m.draw();
  PS2.keyboard()->emptyVirtualKeyQueue();  // keys pressed while the screen was busy do nothing
  logMemory("menu");
  restartsComeBack();
  runMenu(m);
}
