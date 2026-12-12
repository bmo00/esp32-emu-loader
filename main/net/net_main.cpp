// WiFi mode of the loader: firmware files over WiFi, without taking the card out, and versions
// from GitHub. The same app as the menu, which starts it with the W key through a restart (restart.h),
// so it has all the memory; ESC, F12 or CTRL+ALT+DEL restart into the menu. It never touches the NVS
// partition, which holds the emulator settings.
#include <stdio.h>

#include "esp_heap_caps.h"
#include "esp_ota_ops.h"
#include "esp_random.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "fabgl.h"

#include "board.h"
#include "bt.h"
#include "capture.h"
#include "catalog.h"
#include "config.h"
#include "emulators.h"
#include "fault.h"
#include "faultlog.h"
#include "files.h"
#include "fingerprint.h"
#include "github.h"
#include "input.h"
#include "logger.h"
#include "netui.h"
#include "restart.h"
#include "sdcard.h"
#include "stats.h"
#include "swap.h"
#include "update.h"
#include "updates.h"
#include "web.h"
#include "wifi.h"
#include "zxkeyboard.h"

// Clock of the card while WiFi is on. On a TTGO VGA32 the card gives read errors at 19 MHz, and at
// 6-10 MHz while WiFi sends (measured with /api/readtest and downloads); 4 MHz had none.
static constexpr int CARD_KHZ = 4000;

static fabgl::PS2Controller PS2;
// The screen and settings of the WiFi mode, made when it starts: in the menu (the same app) they take
// no memory
struct NetState {
  NetUi ui;
  Config config;
};
static NetState * net;
static int keyboard = 0;

// The steps of the menu's work (swap.h) on the screen of the WiFi mode; nobody needs to answer
struct NetSteps : SwapUi {
  void step(Str s, std::string const & detail) override { net->ui.step(translate(s), detail); }
  const char * translate(Str s) override { return STRINGS[s][net->config.lang]; }
  void progress(int percent) override { net->ui.progress(percent); }
  bool confirmCopy(std::string const &) override { return true; }
  bool confirm(Str) override { return false; }
  void notice(Str s) override {
    net->ui.message(translate(s), AMBER);
    vTaskDelay(pdMS_TO_TICKS(2000));
  }
};

// The flash work of the menu also runs here when there is PSRAM: without it, the WiFi mode has not
// the memory for it and leaves it to the menu
static bool flashWorkHere() { return heap_caps_get_total_size(MALLOC_CAP_SPIRAM) > 0; }

static void waitKey() {
  bool down = false;
  PS2.keyboard()->emptyVirtualKeyQueue();
  do PS2.keyboard()->getNextVirtualKey(&down, 200);
  while (!down && !webActivity().restart);
}

static bool save() {
  cardLock();
  bool ok = net->config.save();
  cardUnlock();
  if (!ok) {
    net->ui.message(N_ERR_SAVE, RED);
    waitKey();
  }
  return ok;
}

static void startAccessPoint() {
  if (net->config.apPassword.size() < 8 || net->config.apPassword.size() > 63) {
    // no characters that look alike
    static const char ALPHABET[] = "abcdefghjkmnpqrstuvwxyz23456789";
    net->config.apPassword.clear();
    for (int i = 0; i < 10; ++i) net->config.apPassword += ALPHABET[esp_random() % (sizeof(ALPHABET) - 1)];
    save();
  }
  wifiAccessPoint(net->config.apPassword);
}

// Network list and password; false if nothing changed
static bool chooseNetwork() {
  for (;;) {
    net->ui.message(N_SCANNING);
    std::vector<Network> found = wifiScan();
    int c = net->ui.chooseNetwork(found, net->config.wifiAccessPoint ? "" : net->config.wifiSsid);
    if (webActivity().restart) return false;  // a new version of this app arrived: install it
    if (c == NetUi::CHOOSE_SCAN) continue;
    if (c < 0) return false;
    if (c == NetUi::CHOOSE_OWN) {
      net->config.wifiAccessPoint = true;
      save();
      startAccessPoint();
      return true;
    }
    std::string ssid, password;
    bool open = false;
    if (c == NetUi::CHOOSE_HIDDEN) {
      if (!net->ui.input(NSTRINGS[N_NAME_PROMPT][net->ui.lang], ssid, 32, false, keyboard) || ssid.empty()) continue;
    } else {
      ssid = found[c].ssid;
      open = found[c].open;
    }
    if (ssid == net->config.wifiSsid) password = net->config.wifiPassword;
    if (!open &&
        !net->ui.input(format(NSTRINGS[N_PASS_PROMPT][net->ui.lang], ssid.c_str()), password, 63, true, keyboard))
      continue;
    net->config.wifiSsid = ssid;
    net->config.wifiPassword = open ? "" : password;
    net->config.wifiAccessPoint = false;
    net->config.keyboard = KEYBOARDS[keyboard].code;
    save();
    wifiJoin(net->config.wifiSsid, net->config.wifiPassword);
    return true;
  }
}

[[noreturn]] static void backToMenu();

// U key: the versions on GitHub, and getting the one chosen
// Downloads offer c of the last search; a loader goes to the menu, which installs it
static void getOffer(int c) {
  Offer o;
  if (!updatesOffer(c, o)) return;
  net->ui.message(format(NSTRINGS[N_DOWNLOADING][net->ui.lang], o.file.c_str()));
  std::string err;
  int64_t start = esp_timer_get_time() / 1000, shown = 0;
  GetResult got = updatesGet(
      c,
      [&](uint32_t done, uint32_t total) {
        int64_t now = esp_timer_get_time() / 1000;
        if (now - shown < 250 && done < total) return;  // four times a second is enough
        shown = now;
        net->ui.transfer(done, total, (int)(now - start));
      },
      err, [&](NStr s) { net->ui.message(format(NSTRINGS[s][net->ui.lang], o.file.c_str())); });
  if (got == GET_UPDATE_SAVED) backToMenu();  // the menu installs it and comes back here
  if (got == GET_FAILED) {
    net->ui.message(format(NSTRINGS[N_GET_FAILED][net->ui.lang], (o.file + " (" + err + ")").c_str()), RED);
    vTaskDelay(pdMS_TO_TICKS(3000));
  }
}

// A card without emulators: the latest version of each built-in one, once, if wanted
static void firstInstall() {
  std::vector<size_t> picks = updatesFirstInstall();
  if (picks.empty()) return;
  std::vector<std::string> list;
  for (size_t i : picks) {
    Offer o;
    if (updatesOffer(i, o)) list.push_back(targetTitle(o.target) + " " + o.version);
  }
  LOG("WiFi mode: empty card, %d emulators offered", (int)picks.size());
  if (!net->ui.askFirstInstall(list)) return;
  std::string done;
  for (size_t k = 0; k < picks.size(); ++k) {
    getOffer(picks[k]);
    done += (done.empty() ? "" : ", ") + list[k];
  }
  net->ui.message(format(NSTRINGS[N_FIRST_DONE][net->ui.lang], done.c_str()), GREEN);
  vTaskDelay(pdMS_TO_TICKS(3000));
}

static void versionsScreen() {
  if (wifiStatus().state != WIFI_CONNECTED) {
    net->ui.message(N_NO_INTERNET, AMBER);
    vTaskDelay(pdMS_TO_TICKS(2500));
    return;
  }
  bool search = updatesState() != SCAN_DONE || updatesPartial();
  int sel = 0;
  for (;;) {
    if (search) {
      updatesScan();
      bool full = true;
      while (updatesState() == SCAN_RUNNING) {
        net->ui.searching(updatesSteps(), full);
        full = false;
        vTaskDelay(pdMS_TO_TICKS(200));
      }
      net->ui.searching(updatesSteps(), full);  // how it ended, a moment
      vTaskDelay(pdMS_TO_TICKS(500));
      search = false;
      // what it found, until ENTER (the versions) or ESC
      if (!net->ui.searchSummary(updatesSteps())) return;
    }
    PS2.keyboard()->emptyVirtualKeyQueue();
    int c = net->ui.chooseOffer(updatesResult(), sel);
    if (c < 0 || webActivity().restart) return;
    if (c == NetUi::CHOOSE_SCAN) {
      search = true;
      continue;
    }
    sel = c;
    getOffer(c);
  }
}

[[noreturn]] static void backToMenu() {
  net->ui.message(N_BACK);
  LOG("WiFi mode: back to the menu");
  webStop();  // waits for a transfer in progress
  // nothing may write the log while the card is unmounted: WiFi events would, from their own task
  logToCard(false);
  wifiEnd();
  cardLock();
  sdUnmount();
  zxStop();
  fabgl::PS2Controller::end();
  restartToMenu();
}

void networkMain() {
  // no Bluetooth in the WiFi mode: its memory back to the heap, before anything asks for some
  bluetoothBegin(false, nullptr, "");
  net = new NetState;               // never freed: the WiFi mode ends with a restart
  BoardInfo board = detectBoard();  // before PS/2: it uses GPIO 26 and 27 for a moment
  inputBegin(PS2, board);           // keyboard and joysticks (DB9 adapter)
  if (board.zxKeyboard || board.mcpKeyboard)
    zxStart(PS2.keyboard(), board.zxKeyboard ? ZX_SHIFT_REGISTER : ZX_MCP23017);
  if (!sdMount(CARD_KHZ)) restartToMenu();  // the loader asks for the card
  net->config.load();
  logToCard(net->config.log);
  if (net->config.ps2Port2) inputStartPort1();         // second PS/2 port, unless ps2_port2=off
  if (inputCheckMouse()) LOG("PS/2 mouse on port 0");  // no boot keys here: at once
  // reset reason (esp_system.h): 1 power on, 3 software, 4 panic, 5-7 watchdogs, 9 brownout
  LOG("WiFi mode %s, %u bytes free, reset reason %d", esp_ota_get_app_description()->version,
      (unsigned)esp_get_free_heap_size(), (int)esp_reset_reason());
  faultAtStart("wifi");  // the fault that restarted it, to the log and to the card (faultlog.h)
  board.sdMiso = sdMisoPin();
  classifyBoard(board);
  LOG("%s", boardSummary(board).c_str());
  webSetBoard(boardName(board) ? boardName(board) : "");
  webSetPsram(board.psramKB);
  hostBoard.psramKB = board.psramKB;  // for the versions found: whether each one suits this board
  dbStart();                          // the list of known images of the card, when newer
  hostBoard.board = board.board;
  hostBoard.espectrumPlus = board.board == BOARD_ESPECTRUM_PLUS;
  hostBoard.zxBoard = board.zxKeyboard || board.mcpKeyboard;
  webSetConfig(&net->config);
  webSetUpdateRepo(net->config.updateRepo);
  UpdateSettings us;
  us.loaderRepo = net->config.updateRepo;
  for (int i = 0; i < (int)emulators().size(); ++i) {
    bool extra = emulators()[i].extra;
    us.emulatorRepo.push_back(extra ? emulators()[i].repo : net->config.emulatorRepo[i]);
    us.emulatorWeb.push_back(extra ? emulators()[i].web : net->config.emulatorWeb[i]);
  }
  us.prereleases = net->config.updatePrereleases;
  us.dbUpdate = net->config.dbUpdate;
  {
    std::string const & repo = net->config.updateRepo;  // the web installer of the loader publishes the list
    size_t slash = repo.find('/');
    if (slash != std::string::npos && slash > 0 && slash + 1 < repo.size())
      us.listUrl = "https://" + repo.substr(0, slash) + ".github.io/" + repo.substr(slash + 1) + "/";
  }
  updatesConfigure(us);
  net->ui.lang = net->config.lang;
  setTheme(net->config.theme);
  net->ui.membrane = board.zxKeyboard || board.mcpKeyboard;
  net->ui.board = boardShortName(board) ? boardShortName(board) : "";
  net->ui.keyboard = inputKeyboard();
  videoCompositeSync(net->config.compositeSync);
  net->ui.begin(&PS2, net->config.video, net->config.centerX, net->config.centerY);
  captureLock(cardLock, cardUnlock);  // screenshots share the card with the web server
  keyboard = keyboardFor(net->config.keyboard, net->config.lang);
  PS2.keyboard()->setLayout(KEYBOARDS[keyboard].layout);
  for (auto const & e : emulators()) removePartial(e.key);  // left by an interrupted transfer
  remove(LOADER_DIR "/update" UPLOAD_SUFFIX);
  // after an update: the emulator that was loaded goes back to its place (the menu does it without PSRAM)
  if (flashWorkHere()) {
    NetSteps steps;
    Failure f = restoreAfterUpdate(steps, LaunchSettings());
    if (failed(f)) {
      net->ui.message(std::string(steps.translate(f.message)) + " " + f.detail, RED);
      vTaskDelay(pdMS_TO_TICKS(4000));
    }
  }

  githubReserve();
  if (!wifiBegin(net->config.hostname) || !webStart(net->config.lang, CARD_KHZ)) {
    LOG("WiFi mode: wifi or web server failed, %u bytes free, internal %u", (unsigned)esp_get_free_heap_size(),
        (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
    net->ui.message(N_NO_MEMORY, RED);
    waitKey();
    backToMenu();
  }
  if (net->config.wifiAccessPoint)
    startAccessPoint();
  else if (!net->config.wifiSsid.empty())
    wifiJoin(net->config.wifiSsid, net->config.wifiPassword);
  else
    chooseNetwork();
  LOG("WiFi mode ready, %u bytes free", (unsigned)esp_get_free_heap_size());
  restartsComeBack();
  logMemory("WiFi mode");

  bool full = true;
  uint32_t serial = ~0u;
  WifiStatus last;
  int64_t redraw = 0, statsAt = 0;
  PS2.keyboard()->emptyVirtualKeyQueue();
  for (;;) {
    WifiStatus w = wifiStatus();
    Activity a = webActivity();
    if (inputPads() != net->ui.pads || inputPadTypes() != net->ui.padTypes ||
        (inputMousePorts() != 0) != net->ui.ps2Mouse) {
      net->ui.pads = inputPads();
      net->ui.padTypes = inputPadTypes();
      net->ui.ps2Mouse = inputMousePorts() != 0;
      full = true;
    }
    if (inputKeyboard() != net->ui.keyboard) {
      net->ui.keyboard = inputKeyboard();
      full = true;
    }
    if (inputPadLast() != net->ui.pad || inputPadKind() != net->ui.padKind) {
      net->ui.pad = inputPadLast();
      net->ui.padKind = inputPadKind();
      full = true;
    }  // key names of what was used
    int64_t now = esp_timer_get_time() / 1000;
    bool changed = w.state != last.state || w.ip != last.ip || w.ssid != last.ssid || w.lost != last.lost;
    // once the network is joined: everything with update_check, else the loader alone with
    // loader_offer (quick). Without a network nothing is looked for.
    static bool searched = false, offered = false;
    static int emptyCard = -1;  // no emulator images: the first search is of everything, to offer them
    if (emptyCard < 0) emptyCard = catalogEmpty();
    if (!searched && (net->config.updateCheck || net->config.loaderOffer || emptyCard) && w.state == WIFI_CONNECTED) {
      searched = true;
      updatesScan(!net->config.updateCheck && !emptyCard);
    }
    ScanState vs = updatesState();
    // a newer loader found: asked once, on the screen (the web page shows it too)
    if (!offered && searched && emptyCard == 1 && vs == SCAN_DONE) {
      emptyCard = 0;
      firstInstall();
      full = true;
    }
    if (!offered && searched && net->config.loaderOffer && vs == SCAN_DONE) {
      offered = true;
      int loader = -1;
      std::string version;
      updatesVisit([&](ScanResult const & r) {
        for (size_t i = 0; i < r.offers.size() && loader < 0; ++i)
          if (r.offers[i].target == TARGET_LOADER && r.offers[i].state == OFFER_NEW) {
            loader = i;
            version = r.offers[i].version;
          }
      });
      if (loader >= 0) {
        LOG("WiFi mode: loader %s offered", version.c_str());
        if (net->ui.askLoader(version)) getOffer(loader);
        full = true;
      }
    }
    uint32_t rserial;
    int fresh;
    updatesSummary(rserial, fresh);
    uint32_t vserial = rserial * 4 + vs;
    static uint32_t shownVersions = ~0u;
    if (vserial != shownVersions) {
      shownVersions = vserial;
      changed = true;
    }
    if (full || changed || (a.serial != serial && now >= redraw)) {
      net->ui.keysOn = PADSCREEN_WIFI;  // its texts name the buttons of this screen (U is A, N is MODE)
      net->ui.status(w, net->config.apPassword, net->config.hostname, a, full,
                     updatesPartial() ? "" : net->ui.versionsLine(vs, fresh));
      net->ui.keysOn = PADSCREEN_OTHER;
      full = false;
      last = w;
      serial = a.serial;
      redraw = now + 200;           // progress at most five times a second
      net->ui.statsFramed = false;  // the diagnosis panel goes over it again
      statsAt = 0;
    }
    if (net->ui.statsShown && now >= statsAt) {
      net->ui.statsPanel();
      statsAt = now + 500;
    }
    if (a.restart) {
      vTaskDelay(pdMS_TO_TICKS(1500));  // the page gets its answer
      if (flashWorkHere()) {
        // step 1 of the update here, without going through the menu: it restarts into the new
        // loader, or comes back on failure
        webStop();
        NetSteps steps;
        Failure f = updateLoader(steps);
        if (failed(f)) {
          LOG("WiFi mode: update failed");
          net->ui.message(std::string(steps.translate(f.message)) + " " + f.detail, RED);
          vTaskDelay(pdMS_TO_TICKS(4000));
        }
      }
      backToMenu();
    }
    bool down = false;
    // the buttons of the pads do what they do on this screen while it waits (A versions, MODE networks)
    inputPadScreen(PADSCREEN_WIFI);
    auto k = PS2.keyboard()->getNextVirtualKey(&down, 100);
    inputPadScreen(PADSCREEN_OTHER);
    if (k == fabgl::VK_NONE || !down) continue;
    auto kb = PS2.keyboard();
    bool ctrlAlt = (kb->isVKDown(fabgl::VK_LCTRL) || kb->isVKDown(fabgl::VK_RCTRL)) &&
                   (kb->isVKDown(fabgl::VK_LALT) || kb->isVKDown(fabgl::VK_RALT));
    if (k == fabgl::VK_ESCAPE || k == fabgl::VK_F12 || (ctrlAlt && (k == fabgl::VK_DELETE || k == fabgl::VK_KP_DELETE)))
      backToMenu();
    if (k == fabgl::VK_u || k == fabgl::VK_U) {
      versionsScreen();
      full = true;
      PS2.keyboard()->emptyVirtualKeyQueue();
    }
    if (k == fabgl::VK_x || k == fabgl::VK_X) {  // the diagnosis panel (stats.h), as in the menu
      net->ui.statsShown = !net->ui.statsShown;
      full = !net->ui.statsShown;  // off: the screen is drawn again under it
    }
    if (k == fabgl::VK_n || k == fabgl::VK_N) {
      chooseNetwork();
      PS2.keyboard()->setLayout(KEYBOARDS[keyboard].layout);
      full = true;
      PS2.keyboard()->emptyVirtualKeyQueue();
    }
  }
}
