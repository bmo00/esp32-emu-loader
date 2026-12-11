#include "netui.h"

#include <algorithm>

#include "esp_timer.h"

#include "emulators.h"
#include "fingerprint.h"
#include "input.h"

const KeyboardChoice KEYBOARDS[] = {
  { "us", "US", &fabgl::USLayout },           { "uk", "UK", &fabgl::UKLayout },
  { "es", "Español", &fabgl::SpanishLayout }, { "it", "Italiano", &fabgl::ItalianLayout },
  { "fr", "Français", &fabgl::FrenchLayout }, { "de", "Deutsch", &fabgl::GermanLayout },
  { "be", "Belge", &fabgl::BelgianLayout },   { "no", "Norsk", &fabgl::NorwegianLayout },
};
const int KEYBOARD_COUNT = sizeof(KEYBOARDS) / sizeof(KEYBOARDS[0]);

int keyboardFor(std::string const & code, Lang lang) {
  for (int i = 0; i < KEYBOARD_COUNT; ++i)
    if (code == KEYBOARDS[i].code) return i;
  static const int BY_LANG[LANG_COUNT] = { 0, 2, 0, 3, 4 };  // there is no Portuguese layout
  return BY_LANG[lang];
}

// Next key down; false if the app must restart (a new version of it arrived over the web)
bool NetUi::nextKey(fabgl::VirtualKeyItem & item) {
  for (;;) {
    if (webActivity().restart) return false;
    if (ps2->keyboard()->getNextVirtualKey(&item, 200) && item.down) {
      // the texts drawn next name the keys of what was pressed: a keyboard, a joystick or a pad
      keysChanged = followKeys();
      return true;
    }
  }
}

const char * NetUi::t(NStr s) { return keyed(NSTRINGS[s][lang]); }

void NetUi::frame(std::string const & title) {
  clear();
  const RGB888 stripes[4] = { RED, YELLOW, GREEN, CYAN };
  for (int i = 0; i < 4; ++i) box(0, i * 2, 320, 2, stripes[i], stripes[i], 0);
  image((320 - logo.w) / 2, 14, logo);
  centered(160, 48, title, AMBER);
  foot();
}

void NetUi::message(NStr s, RGB888 color) { message(std::string(t(s)), color); }

void NetUi::message(std::string const & text, RGB888 color) {
  frame(t(N_TITLE));
  messageBar = -1;
  if (latin1(text).size() <= 33)
    fitted(110, text, color);
  else
    wrapped(106, text, color);
}

void NetUi::step(std::string const & title, std::string const & detail) {
  frame(t(N_TITLE));
  messageBar = -1;
  fitted(100, title, WHITE);
  fitted(118, detail, GREY);
}

// "640 KB", "1.6 MB"
static std::string size(uint32_t n) {
  char b[16];
  if (n < 1000000)
    snprintf(b, sizeof(b), "%u KB", (unsigned)((n + 512) / 1024));
  else
    snprintf(b, sizeof(b), "%u.%u MB", (unsigned)(n / 1048576), (unsigned)(n % 1048576 * 10 / 1048576));
  return b;
}

std::string NetUi::versionsLine(ScanState state, int fresh) {
  if (state == SCAN_RUNNING) {
    // the step running and how far: "Looking for versions: CPCESP (3/5)"
    std::vector<ScanStep> steps = updatesSteps();
    for (size_t i = 0; i < steps.size(); ++i)
      if (steps[i].state == STEP_WORKING) {
        // the clock first: HTTPS needs the time to check the certificates
        if (steps[i].kind == TARGET_CLOCK) return t(N_SCAN_CLOCK_LONG);
        std::string what = steps[i].kind == TARGET_LIST ? t(N_SCAN_LIST) : targetTitle(steps[i].kind);
        return format(t(N_SEARCHING_IN),
                      (what + " (" + std::to_string(i + 1) + "/" + std::to_string(steps.size()) + ")").c_str());
      }
    return t(N_SEARCHING);
  }
  if (state != SCAN_DONE) return "";
  return fresh ? format(t(N_FOUND_NEW), fresh) : std::string(t(N_NONE_NEW));
}

bool NetUi::askLoader(std::string const & version) {
  auto draw = [&]() {
    frame(t(N_TITLE));
    messageBar = -1;
    fitted(100, format(t(N_LOADER_NEW), version.c_str()), GREEN);
    fitted(124, t(N_LOADER_ASK), GREY);
  };
  draw();
  fabgl::VirtualKeyItem item;
  for (;;) {
    if (!nextKey(item)) return false;
    if (keysChanged) draw();
    if (item.vk == fabgl::VK_RETURN || item.vk == fabgl::VK_KP_ENTER) return true;
    if (item.vk == fabgl::VK_ESCAPE) return false;
  }
}

bool NetUi::askFirstInstall(std::vector<std::string> const & list) {
  auto draw = [&]() {
    frame(t(N_TITLE));
    messageBar = -1;
    wrapped(84, t(N_FIRST_EMPTY), GREEN);
    for (size_t i = 0; i < list.size() && i < 4; ++i) fitted(112 + (int)i * 12, list[i], WHITE);
    fitted(170, t(N_FIRST_ASK), GREY);
  };
  draw();
  fabgl::VirtualKeyItem item;
  for (;;) {
    if (!nextKey(item)) return false;
    if (keysChanged) draw();
    if (item.vk == fabgl::VK_RETURN || item.vk == fabgl::VK_KP_ENTER) return true;
    if (item.vk == fabgl::VK_ESCAPE) return false;
  }
}

int NetUi::chooseOffer(ScanResult const & r, int sel) {
  static const NStr STATE[] = { N_STATE_NEW, N_STATE_ON_CARD, N_STATE_INSTALLED, N_STATE_OLDER };
  static const RGB888 STATE_COLOR[] = { GREEN, GREY, CYAN, GREY };
  // by Fit (fingerprint.h): what is the matter with a version on this board, in two lines
  static const NStr WHY[][2] = { { N_COUNT, N_COUNT },
                                 { N_FIT_WHY_UNKNOWN, N_FIT_WHY_UNKNOWN2 },
                                 { N_FIT_WHY_PSRAM, N_FIT_WHY_PSRAM2 },
                                 { N_FIT_WHY_KEYBOARD, N_FIT_WHY_KEYBOARD2 },
                                 { N_FIT_WHY_LAYOUT, N_FIT_WHY_LAYOUT2 } };
  auto tint = [](int fit) { return fit == FIT_UNKNOWN ? AMBER : RED; };
  int count = r.offers.size();
  const int ROWS = 8;  // under them, what is the matter with the one chosen
  if (sel >= count) sel = 0;
  for (;;) {
    clear();
    centered(160, 8, t(N_VERSIONS), AMBER);
    if (!count) centered(160, 60, t(N_VERSIONS_EMPTY), GREY, true);
    for (size_t e = 0; e < r.errors.size() && e < 2; ++e)
      centered(160, 20 + e * 10, r.errors[e].substr(0, 52), RED, true);
    int first = std::max(0, std::min(sel - ROWS / 2, count - ROWS));
    for (int row = 0; row < ROWS && first + row < count; ++row) {
      int i = first + row, y = 46 + row * 15;
      Offer const & o = r.offers[i];
      bool on = i == sel;
      if (on) box(8, y - 3, 304, 14, DARK, CYAN);
      text(14, y, targetTitle(o.target).substr(0, 10), on ? WHITE : GREY, true);
      // amber: not known to work on this board; red: known not to
      std::string v = (o.version + (o.prerelease ? " *" : "")).substr(0, 24);
      text(80, y, v, o.fit ? tint(o.fit) : on ? WHITE : GREY, true);
      std::string st = t(STATE[o.state]);
      int stX = 306 - (int)latin1(st).size() * 6;
      text(stX, y, st, STATE_COLOR[o.state], true);
      if (o.fit) {
        // said in words too, where it fits between the version and the state
        std::string label = t(o.fit == FIT_UNKNOWN ? N_FIT_UNKNOWN : N_FIT_NO);
        int x = std::max(176, 80 + ((int)latin1(v).size() + 2) * 6);
        if (x + (int)latin1(label).size() * 6 + 6 <= stX) text(x, y, label, tint(o.fit), true);
      }
    }
    if (first > 0) triangle(160, 39, 2, WHITE);
    if (first + ROWS < count) triangle(160, 166, 3, WHITE);
    int fit = count ? r.offers[sel].fit : 0;
    if (fit) {
      box(8, 171, 304, 28, BLACK, tint(fit));
      centered(160, 175, t(WHY[fit][0]), tint(fit), true);
      centered(160, 186, t(WHY[fit][1]), GREY, true);
    }
    centered(160, 204, t(N_VERSIONS_HELP), GREY, true);
    foot();
    fabgl::VirtualKeyItem item;
    if (!nextKey(item)) return -1;
    auto k = item.vk;
    if (k == fabgl::VK_UP && count)
      sel = (sel + count - 1) % count;
    else if (k == fabgl::VK_DOWN && count)
      sel = (sel + 1) % count;
    else if (k == fabgl::VK_PAGEUP)
      sel = std::max(0, sel - ROWS);
    else if (k == fabgl::VK_PAGEDOWN && count)
      sel = std::min(count - 1, sel + ROWS);
    else if (k == fabgl::VK_r || k == fabgl::VK_R || k == fabgl::VK_O)  // R, or START of a pad
      return CHOOSE_SCAN;
    else if (k == fabgl::VK_ESCAPE)
      return -1;
    else if ((k == fabgl::VK_RETURN || k == fabgl::VK_KP_ENTER) && count) {
      if (!fit) return sel;
      // not without saying so: it is downloaded all the same when that is what is wanted
      box(16, 84, 288, 64, BLACK, tint(fit), 2);
      centered(160, 92, t(WHY[fit][0]), tint(fit), true);
      centered(160, 108, t(N_FIT_ASK), WHITE, true);
      centered(160, 128, t(N_FIT_KEYS), CYAN, true);
      for (;;) {
        if (!nextKey(item)) return -1;
        if (keysChanged) {
          box(20, 124, 280, 12, BLACK, BLACK, 0);
          centered(160, 128, t(N_FIT_KEYS), CYAN, true);
        }
        if (item.vk == fabgl::VK_RETURN || item.vk == fabgl::VK_KP_ENTER) return sel;
        if (item.vk == fabgl::VK_ESCAPE) break;
      }
    }
  }
}

void NetUi::status(WifiStatus const & w, std::string const & apPassword, std::string const & hostname,
                   Activity const & a, bool full, std::string const & versions) {
  RGB888 versionsColor = versions.find_first_of("123456789") != std::string::npos ? GREEN : GREY;
  if (full) {
    statusBar = -1;
    frame(t(N_TITLE));
    centered(160, 203, t(N_HELP), GREY, true);
  }
  const int CHARS = 53;  // small font, whole width
  std::string first, second, state;
  RGB888 color = WHITE;
  switch (w.state) {
  case WIFI_ACCESS_POINT:
    first = format(t(N_OWN_NETWORK), w.ssid.c_str());
    second = format(t(N_PASSWORD), apPassword.c_str());
    break;
  case WIFI_CONNECTING:
    state = w.lost ? t(N_RECONNECTING) : format(t(N_CONNECTING), w.ssid.c_str());
    color = YELLOW;
    break;
  case WIFI_CONNECTED:
    state = format(t(N_CONNECTED), w.ssid.c_str());
    color = GREEN;
    break;
  case WIFI_FAILED:
    state = format(t(N_FAILED), w.ssid.c_str());
    color = RED;
    break;
  case WIFI_OFF:
    state = t(N_NO_NETWORK);
    color = AMBER;
    break;
  }
  if (w.state == WIFI_ACCESS_POINT) {
    line(0, 68, CHARS, first, WHITE, true);
    line(0, 80, CHARS, second, YELLOW, true);
  } else {
    line(0, 68, CHARS, state, color, true);
    line(0, 80, CHARS, "", WHITE, true);
  }
  bool reachable = !w.ip.empty();
  line(0, 98, CHARS, reachable ? t(N_OPEN_BROWSER) : "", GREY, true);
  line(0, 112, 40, reachable ? "http://" + hostname + ".local" : "", CYAN, false);
  line(0, 128, 40, reachable ? "http://" + w.ip : "", WHITE, false);

  // transfer in progress and the last things done
  bool busy = a.doing != N_COUNT;
  if (busy) {
    line(0, 150, CHARS, format(t(a.doing), a.name.c_str()), a.doing == N_UPDATING ? YELLOW : WHITE, true);
    int pc = a.total ? (int)((uint64_t)a.done * 100 / a.total) : 0;
    bar(40, 163, 240, 8, pc, statusBar);
    // under the bar, in the place of the oldest thing done: how much and how fast
    std::string s;
    if (a.doing != N_REWRITING && a.doing != N_UPDATING) {  // those count a percentage, or nothing
      s = size(a.done) + (a.total ? " / " + size(a.total) : "");
      int64_t ms = esp_timer_get_time() / 1000 - a.startedMs;
      if (ms > 500) s += "   " + std::to_string((unsigned)((uint64_t)a.done * 1000 / ms / 1024)) + " KB/s";
    }
    line(0, 172, CHARS, s, GREY, true);
  } else {
    line(0, 150, CHARS, versions, versionsColor, true);
    if (statusBar >= 0 || full) {
      box(40, 163, 240, 8, BLACK, BLACK, 0);
      statusBar = -1;
    }
  }
  for (int i = busy ? 1 : 0; i < 3; ++i) {
    int k = (int)a.events.size() - 3 + i;
    std::string s;
    RGB888 c = GREY;
    if (k >= 0) {
      s = format(t(a.events[k].what), a.events[k].name.c_str());
      if (a.events[k].what == N_REJECTED || a.events[k].what == N_LOADER_FAILED)
        c = RED;
      else if (k == (int)a.events.size() - 1)
        c = GREEN;
    }
    line(0, 172 + i * 10, CHARS, s, c, true);
  }
}

void NetUi::progress(int percent) { bar(40, 140, 240, 12, percent, messageBar); }

void NetUi::transfer(uint32_t done, uint32_t total, int ms) {
  progress(total ? (int)((uint64_t)done * 100 / total) : 0);
  std::string s = size(done) + (total ? " / " + size(total) : "");
  if (ms > 500) s += "   " + std::to_string((unsigned)((uint64_t)done * 1000 / ms / 1024)) + " KB/s";
  line(40, 158, 30, s, GREY, false);
}

void NetUi::searching(std::vector<ScanStep> const & steps, bool full) {
  if (full) {
    frame(t(N_SEARCHING));
    box(20, 64, 280, 148, BLACK, RGB888(85, 85, 85), 1);
  }
  // per step: title and state, the repository under them in small letters; five at a time, with
  // the one running among them
  int running = 0;
  for (size_t i = 0; i < steps.size(); ++i)
    if (steps[i].state != STEP_WAITING) running = i;
  int first = std::max(0, std::min(running - 2, (int)steps.size() - 5));
  static int shown = -1;
  if (full || first != shown) box(21, 65, 278, 146, BLACK, BLACK, 0);  // another five: the old rows go
  shown = first;
  for (int row = 0; row < 5 && first + row < (int)steps.size(); ++row) {
    ScanStep const & st = steps[first + row];
    int y = 70 + row * 29;
    std::string title = st.kind == TARGET_CLOCK  ? t(N_SCAN_CLOCK)
                        : st.kind == TARGET_LIST ? t(N_SCAN_LIST)
                                                 : targetTitle(st.kind);
    std::string state;
    RGB888 color = GREY;
    char b[64];
    switch (st.state) {
    case STEP_WAITING: state = t(N_SCAN_WAITING); break;
    case STEP_WORKING:
      state = st.bytes ? format(t(N_SCAN_RECEIVING), size(st.bytes).c_str()) : std::string(t(N_SCAN_CONNECTING));
      color = AMBER;
      break;
    case STEP_DONE:
      if (st.kind == TARGET_CLOCK) {
        state = "OK";
        color = GREEN;
        break;
      }
      snprintf(b, sizeof(b), t(N_SCAN_FOUND), st.fresh, st.offers);
      state = b;
      color = st.fresh ? GREEN : CYAN;
      break;
    case STEP_FAILED:
      state = t(N_SCAN_ERROR);
      color = RED;
      break;
    }
    line(30, y, 13, title, WHITE, false);
    int n = latin1(state).size();
    line(134, y, 19, std::string(std::max(0, 19 - n), ' ') + state, color, false);
    line(30, y + 14, 44, st.repo, GREY, true);
  }
}

// Signal strength as four bars
static int bars(int rssi) { return rssi > -55 ? 4 : rssi > -65 ? 3 : rssi > -75 ? 2 : 1; }

int NetUi::chooseNetwork(std::vector<Network> const & list, std::string const & current) {
  int count = list.size() + 2, sel = 0;
  for (int i = 0; i < (int)list.size(); ++i)
    if (list[i].ssid == current) sel = i;
  const int ROWS = 9;
  for (;;) {
    clear();
    centered(160, 10, t(N_NETWORKS), AMBER);
    if (list.empty()) centered(160, 30, t(N_NONE_FOUND), GREY, true);
    int first = std::max(0, std::min(sel - ROWS / 2, count - ROWS));
    for (int r = 0; r < ROWS && first + r < count; ++r) {
      int i = first + r, y = 46 + r * 16;
      bool on = i == sel;
      if (on) box(12, y - 3, 296, 15, DARK, CYAN);
      if (i < (int)list.size()) {
        Network const & n = list[i];
        text(24, y, n.ssid.substr(0, 34), n.ssid == current ? GREEN : on ? WHITE : GREY, true);
        for (int b = 0; b < 4; ++b)
          box(268 + b * 5, y + 8 - b * 2, 3, 2 + b * 2, b < bars(n.rssi) ? WHITE : RGB888(85, 85, 85),
              b < bars(n.rssi) ? WHITE : RGB888(85, 85, 85), 0);
        if (!n.open) {  // padlock
          box(254, y + 3, 7, 6, AMBER, AMBER, 0);
          box(255, y, 5, 4, on ? DARK : BLACK, AMBER, 1);
        }
      } else
        text(24, y, t(i == (int)list.size() ? N_HIDDEN : N_ACCESS_POINT), CYAN, true);
    }
    if (first > 0) triangle(160, 38, 2, WHITE);
    if (first + ROWS < count) triangle(160, 192, 3, WHITE);
    centered(160, 204, t(N_LIST_HELP), GREY, true);
    foot();
    fabgl::VirtualKeyItem item;
    if (!nextKey(item)) return -1;
    auto k = item.vk;
    if (k == fabgl::VK_UP)
      sel = (sel + count - 1) % count;
    else if (k == fabgl::VK_DOWN)
      sel = (sel + 1) % count;
    else if (k == fabgl::VK_PAGEUP)
      sel = std::max(0, sel - ROWS);
    else if (k == fabgl::VK_PAGEDOWN)
      sel = std::min(count - 1, sel + ROWS);
    else if (k == fabgl::VK_r || k == fabgl::VK_R || k == fabgl::VK_O)  // R, or START of a pad
      return CHOOSE_SCAN;
    else if (k == fabgl::VK_ESCAPE)
      return -1;
    else if (k == fabgl::VK_RETURN || k == fabgl::VK_KP_ENTER)
      return sel < (int)list.size() ? sel : sel == (int)list.size() ? CHOOSE_HIDDEN : CHOOSE_OWN;
  }
}

// The keyboard of the screen under the line of text: 4 rows of 10 characters (28 x 20 pixels each) and
// its keys, the place of the cursor framed
static constexpr int OSK_X = 20, OSK_Y = 56, OSK_W = 28, OSK_H = 20;

// One place of the keyboard of the screen: a character, or a key of the row under them
void NetUi::drawOskPlace(Osk const & k, int row, int col, bool shown) {
  bool on = k.row == row && k.col == col;
  if (row < OSK_ROWS) {
    int x = OSK_X + col * OSK_W, y = OSK_Y + row * OSK_H;
    box(x, y, OSK_W - 2, OSK_H - 2, on ? DARK : BLACK, on ? CYAN : RGB888(85, 85, 85));
    text(x + (OSK_W - 2 - 8) / 2, y + 3, std::string(1, oskChar(k.page, row, col)), on ? WHITE : GREY);
    return;
  }
  // the keys: shift, symbols and the space take two places, delete, show, ESC (out, nothing written) and
  // OK one
  static const int FIRST[OSK_KEYS + 1] = { 0, 2, 4, 6, 7, 8, 9, 10 };
  std::string label = col == OSK_SHIFT     ? (k.page == OSK_UPPER ? "abc" : "ABC")
                      : col == OSK_SYMBOLS ? (k.page == OSK_SYMBOL ? "abc" : "#+=")
                      : col == OSK_SPACE   ? std::string(t(N_OSK_SPACE))
                      : col == OSK_DELETE  ? "<-"
                      : col == OSK_SHOW    ? (shown ? "***" : "abc")
                      : col == OSK_EXIT    ? "ESC"
                                           : "OK";
  int x = OSK_X + FIRST[col] * OSK_W, w = (FIRST[col + 1] - FIRST[col]) * OSK_W - 2, y = OSK_Y + OSK_ROWS * OSK_H;
  RGB888 own = col == OSK_OK ? GREEN : col == OSK_EXIT ? RED : CYAN;  // OK and ESC stand out
  box(x, y, w, OSK_H - 2, on ? DARK : BLACK, on ? CYAN : own == CYAN ? RGB888(85, 85, 85) : own);
  centered(x + w / 2, y + 5, label, on ? WHITE : own, true);
}

void NetUi::drawOsk(Osk const & k, bool shown) {
  for (int r = 0; r <= OSK_KEY_ROW; ++r)
    for (int c = 0; c < (r == OSK_KEY_ROW ? OSK_KEYS : OSK_COLS); ++c) drawOskPlace(k, r, c, shown);
}

bool NetUi::input(std::string const & title, std::string & value, size_t maxLength, bool secret, int & keyboard) {
  std::string s = value;
  bool shown = !secret;
  Osk k;
  ps2->keyboard()->setLayout(KEYBOARDS[keyboard].layout);
  clear();
  centered(160, 8, title, AMBER, latin1(title).size() > 38);
  ps2->keyboard()->emptyVirtualKeyQueue();
  // only what changed is drawn again: drawing the whole keyboard at each key made it flicker
  std::string drawnText = "\x01";
  Osk drawn = k;
  bool drawnShown = shown, whole = true;
  int drawnHelp = -1;
  foot();
  for (;;) {
    std::string v = shown ? s : std::string(s.size(), '*');
    if (v != drawnText) {
      drawnText = v;
      // the end of the text stays visible
      const int CHARS = 36;
      if ((int)v.size() > CHARS - 1) v = v.substr(v.size() - (CHARS - 1));
      box(10, 26, 300, 22, BLACK, CYAN, 2);
      text(16, 31, v + "_", WHITE);
    }
    if (whole || k.page != drawn.page || shown != drawnShown)
      drawOsk(k, shown);
    else if (k.row != drawn.row || k.col != drawn.col) {
      drawOskPlace(k, drawn.row, drawn.col, shown);
      drawOskPlace(k, k.row, k.col, shown);
    }
    drawn = k;
    drawnShown = shown;
    whole = false;
    // the keys of what was used last: the joystick on the keyboard of the screen, or a keyboard
    bool pad = inputPadLast();
    bool bt = pad && inputPadKind() == PADKIND_BLUETOOTH;
    int help = pad ? (bt ? -3 : -2) : keyboard;
    if (help != drawnHelp) {
      drawnHelp = help;
      box(0, 160, 320, 30, BLACK, BLACK, 0);
      std::string h = t(pad ? N_OSK_HELP : N_INPUT_HELP);
      // a Bluetooth pad shows or hides the password with SELECT, its button where a DB9 pad has MODE
      if (bt && h.find("MODE") != std::string::npos) h.replace(h.find("MODE"), 4, "SELECT");
      centered(160, 164, h, GREY, true);
      if (!pad) centered(160, 178, format(t(N_LAYOUT), KEYBOARDS[keyboard].name), GREY, true);
    }
    fabgl::VirtualKeyItem item;
    if (!nextKey(item)) return false;
    pad = inputPadLast();
    OskResult r = OSK_NOTHING;
    switch (item.vk) {
    case fabgl::VK_UP: oskMove(k, 0, -1); break;
    case fabgl::VK_DOWN: oskMove(k, 0, 1); break;
    case fabgl::VK_LEFT: oskMove(k, -1, 0); break;
    case fabgl::VK_RIGHT: oskMove(k, 1, 0); break;
    case fabgl::VK_RETURN:
    case fabgl::VK_KP_ENTER:
      // A writes the place of the cursor; ENTER of a keyboard accepts the text
      r = pad ? oskPress(k, s, maxLength, shown) : OSK_ACCEPT;
      break;
    case fabgl::VK_ESCAPE: r = pad ? oskBack(s) : OSK_CANCEL; break;
    case fabgl::VK_BACKSPACE:
      if (!s.empty()) s.pop_back();
      break;
    case fabgl::VK_TAB: shown = !shown; break;
    case fabgl::VK_F2:
      keyboard = (keyboard + 1) % KEYBOARD_COUNT;
      ps2->keyboard()->setLayout(KEYBOARDS[keyboard].layout);
      break;
    default:
      if (pad && item.vk == fabgl::VK_O)
        r = OSK_ACCEPT;  // START
      else if (pad && item.vk == fabgl::VK_W)
        shown = !shown;  // MODE: it was writing a W
      // printable ASCII only: names with other characters can be written in loader.ini
      else if (!pad && item.ASCII >= 32 && item.ASCII < 127 && s.size() < maxLength)
        s += (char)item.ASCII;
      break;
    }
    if (r == OSK_ACCEPT) {
      value = s;
      return true;
    }
    if (r == OSK_CANCEL) return false;
  }
}
