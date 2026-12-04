#include "ui.h"
#include "menu.h"
#include "demo.h"
#include <new>
#include "esp_heap_caps.h"
#include <stdio.h>
#include <string.h>
#include <algorithm>
#include "esp_timer.h"
#include "esp_ota_ops.h"

void Ui::loadImages(std::vector<Emulator> const & list) {
  if (!logo.data) {  // may be called first without emulators (video mode search)
    logo = loadImage("logo");
    for (int i = 0; i < LANG_COUNT; ++i) flags[i] = loadImage(std::string("flag_") + LANG_CODE[i]);
  }
  for (auto const & e : list) art.push_back(loadImage(e.key));
}








void Ui::message(Str s) {
  clear();
  image((320 - logo.w) / 2, 14, logo);
  centered(160, 110, tr(s), WHITE, true);
  version();
}

// 7x9 joystick: knob, stick and base
void Ui::padMark(int x, int y) {
  box(x + 2, y, 3, 2, CYAN, CYAN, 0);
  box(x + 3, y + 2, 1, 4, GREY, GREY, 0);
  box(x, y + 6, 7, 3, CYAN, CYAN, 0);
  box(x + 5, y + 5, 1, 1, RED, RED, 0);  // fire button
}

// filter of the menu by its short name: "Filter" when every version shows
const char * Ui::filterName(int f) {
  static const char * const SHORT[FILTER_COUNT] = { nullptr, nullptr, "RC", "PR", nullptr, nullptr };
  if (f == FILTER_ALL) return tr(S_F_FILTER);
  if (SHORT[f]) return SHORT[f];
  return tr(f == FILTER_STABLE ? S_STAGE_STABLE : f == FILTER_BETA ? S_STAGE_BETA : S_STAGE_ALPHA);
}

// Keys and what they do, two rows of four columns above the stripe: keys in cyan, then the
// function; each column as wide as its longest key and function in this language and keyboard,
// the space left shared between the columns. The filter is shown in its cell, amber when on.
void Ui::keysGrid() {
  enum { EMU, VER, BOOT, HELP, VID, OPT, WIFI, FILTER, CELLS };
  const char * key[CELLS] = { "", "", pad ? "A" : lang == LANG_FR ? "ENTRÉE" : "ENTER", membrane && !pad ? "EDIT" : "F1",
                              "V", pad ? "START" : "O", pad ? "MODE" : "W", "F" };
  const char * label[CELLS] = { tr(S_H_EMULATOR), tr(S_H_VERSION), tr(S_H_BOOT), tr(S_F_HELP),
                                tr(S_F_VIDEO), tr(S_H_OPTIONS), "WiFi", "" };
  auto width = [&](int c) { return c == EMU || c == VER ? 14 : (int) latin1(key[c]).size() * 6; };
  int filterChars = 0;  // as wide as the longest filter name: the grid does not move when it changes
  for (int f = 0; f < FILTER_COUNT; ++f) filterChars = std::max(filterChars, (int) latin1(filterName(f)).size());
  int keyW[4], cellW[4], total = 0;
  for (int c = 0; c < 4; ++c) {
    int top = c, bottom = c + 4;
    keyW[c] = std::max(width(top), width(bottom));
    int labels = std::max((int) latin1(label[top]).size(), bottom == FILTER ? filterChars : (int) latin1(label[bottom]).size());
    cellW[c] = keyW[c] + 4 + labels * 6;
    total += cellW[c];
  }
  int gap = std::max(4, (316 - total) / 3), x = 2 + std::max(0, (316 - total - 3 * gap) / 2);
  box(0, 186, 320, 27, BLACK, BLACK, 0);
  for (int c = 0; c < 4; ++c) {
    for (int r = 0; r < 2; ++r) {
      int cell = c + r * 4, y = r ? 202 : 190;
      if (cell == EMU) { triangle(x + 3, y + 4, 0, CYAN); triangle(x + 11, y + 4, 1, CYAN); }
      else if (cell == VER) { triangle(x + 3, y + 4, 2, CYAN); triangle(x + 11, y + 4, 3, CYAN); }
      else text(x, y, key[cell], CYAN, true);
      if (cell == FILTER) { filterX = x + keyW[c] + 4; filterChars_ = filterChars; }
      else text(x + keyW[c] + 4, y, label[cell], GREY, true);
    }
    x += cellW[c] + gap;
  }
  filterShown = -1;
}

// the filter cell, when the filter changes
void Ui::filterCell() {
  if (filterShown == filter || filterX < 0) return;
  filterShown = filter;
  line(filterX, 202, filterChars_, "", GREY, true);
  text(filterX, 202, filterName(filter), filter == FILTER_ALL ? GREY : AMBER, true);
}

// "Select an emulator", or the auto boot countdown in its place
void Ui::countdown(int seconds) {
  if (subtitle == seconds) return;
  subtitle = seconds;
  line(0, 48, 40, seconds > 0 ? format(tr(S_AUTOBOOT), seconds) : std::string(tr(S_SELECT)), seconds > 0 ? YELLOW : GREY, false);
}

// the arrows of the version box: lit (white) for a moment when the version changes
void Ui::versionArrows(int lit) {
  RGB888 base = arrowsShown ? AMBER : BLACK;
  triangle(14, 162, 2, lit == 2 ? WHITE : base);
  triangle(14, 174, 3, lit == 3 ? WHITE : base);
}

// 12x7 keyboard: frame, three rows of keys
void Ui::keyboardMark(int x, int y) {
  box(x, y, 12, 7, BLACK, CYAN);
  for (int r = 0; r < 2; ++r)
    for (int k = 0; k < 4; ++k) box(x + 2 + k * 2 + r, y + 2 + r * 2, 1, 1, GREY, GREY, 0);
  box(x + 3, y + 5, 6, 1, GREY, GREY, 0);  // space bar
}

void Ui::splash() {
  clear();
  const RGB888 stripes[4] = { RED, YELLOW, GREEN, CYAN };
  for (int i = 0; i < 4; ++i) {
    box(0, i * 2, 320, 2, stripes[i], stripes[i], 0);
    box(0, 216 + i * 2, 320, 2, stripes[3 - i], stripes[3 - i], 0);
  }
  image((320 - logo.w) / 2, 14, logo);
  centered(160, 50, tr(S_SPLASH_TITLE), AMBER);
  box(28, 72, 264, 130, BLACK, RGB888(85, 85, 85), 1);
  version();
}

void Ui::splashRow(int row, Str label, std::string const & value, RGB888 color) {
  // "label ........ value": the value at the right, dots between them
  const int X0 = 40, X1 = 280, y = 82 + row * 22;
  std::string name = latin1(tr(label)), shown = latin1(value.empty() ? "..." : value);
  if (shown.size() > 18) shown.resize(18);
  int vx = X1 - (int) shown.size() * 8, dx = X0 + (int) name.size() * 8 + 8;
  box(X0, y, X1 - X0, 13, BLACK, BLACK, 0);
  text(X0, y, tr(label), WHITE);
  if (vx - 8 > dx) text(dx, y, std::string((vx - 8 - dx) / 8, '.'), RGB888(85, 85, 85));
  text(vx, y, shown, value.empty() ? AMBER : color);
}

void Ui::menu(std::vector<Emulator> const & list, std::vector<int> const & ver, int sel,
              std::string const & loaded, int seconds, bool full) {
  if (full) {
    clear();
    const RGB888 stripes[4] = { RED, YELLOW, GREEN, CYAN };
    for (int i = 0; i < 4; ++i) box(0, i * 2, 320, 2, stripes[i], stripes[i], 0);
    image((320 - logo.w) / 2, 14, logo);
    subtitle = -1;  // drawn below, with the countdown if there is one
    box(4, 151, 312, 34, BLACK, AMBER);
    keysGrid();
    // the Spectrum stripe, then the foot: marks, board and version; video mode and site under them
    for (int i = 0; i < 4; ++i) box(0, 214 + i, 320, 1, stripes[i], stripes[i], 0);
    int x = 34;  // the marks end there, right before the board name
    for (int p = 1; p >= 0; --p)
      if (pads >> p & 1) { x -= 7; padMark(x, 220); x -= 3; }
    if (keyboard) { x -= 12; keyboardMark(x, 221); }
    text(38, 220, board.empty() ? tr(S_BOARD_SHORT_UNKNOWN) : board, WHITE, true);
    text(38, 230, VIDEO_INFO[mode].name, GREY, true);
    text(318 - 19 * 6, 230, "retroespmachine.com", CYAN, true);
    std::string v = std::string("v") + esp_ota_get_app_description()->version;
    text(318 - (int) v.size() * 6, 220, v, GREY, true);
    for (auto & k : cardKey) k = -1;
  }

  // three cards, scrolling if there are more emulators; only the ones that changed are drawn
  int count = list.size();
  int first = std::max(0, std::min(sel - 1, count - 3));
  int shown = std::min(count, 3);
  int x0 = (320 - (shown * 100 + (shown - 1) * 4)) / 2;
  for (int i = 0; i < shown; ++i) {
    int n = first + i, x = x0 + i * 104;
    bool on = n == sel;
    Emulator const & e = list[n];
    int nv = visibleVersions(e, filter, loaded, pinned).size();  // what the filter lets through
    int key = ((n * 2 + on) * FILTER_COUNT + filter) * 1000 + nv;
    if (cardKey[i] == key) continue;
    cardKey[i] = key;
    box(x, 66, 100, 80, on ? DARK : BLACK, on ? CYAN : RGB888(85, 85, 85), on ? 3 : 1);
    if (art[n].data) image(x + (100 - art[n].w) / 2, 72 + (32 - art[n].h) / 2, art[n]);
    else centered(x + 50, 82, e.title.substr(0, 11), WHITE);
    centered(x + 50, 112, e.system, on ? WHITE : GREY, true);
    centered(x + 50, 128, format(tr(nv == 1 ? S_VERSIONS_ONE : S_VERSIONS_MANY), nv), on ? CYAN : GREY, true);
  }
  triangle(1, 106, 0, first > 0 ? WHITE : BLACK);
  triangle(318, 106, 1, first + shown < count ? WHITE : BLACK);

  // version box: its lines are written over the old ones
  Emulator const & e = list[sel];
  Version const & v = e.versions[ver[sel]];
  std::vector<int> visible = visibleVersions(e, filter, loaded, pinned);
  arrowsShown = visible.size() > 1;
  versionArrows(-1);
  const char * kindName = tr((Str)(S_STAGE_ALPHA + STAGE_STABLE + FILTER_STABLE - filter));
  if (visible.empty()) {  // nothing of this kind for this emulator
    line(24, 155, 34, format(tr(S_NO_VERSIONS), kindName), AMBER, false);
    line(22, 171, 47, "", GREY, true);
    countdown(seconds);
    filterCell();
    return;
  }
  line(24, 155, 34, std::string(tr(S_VERSION)) + ": " + v.shown().substr(0, 24), WHITE, false);
  char pos[40];
  int at = std::find(visible.begin(), visible.end(), ver[sel]) - visible.begin();
  if (visible.size() < e.versions.size())
    snprintf(pos, sizeof(pos), "%d/%d (%d)", at + 1, (int)visible.size(), (int)e.versions.size());
  else
    snprintf(pos, sizeof(pos), "%d/%d", at + 1, (int)visible.size());
  // second line in pieces of different colours: position, kind, loaded, fingerprint
  // icon: 0 none, 1 tick, 2 cross, 3 dots (fingerprint: verified, known, unknown or wrong, pending)
  struct Piece { std::string text; RGB888 color; int icon; };
  std::vector<Piece> pieces;
  pieces.push_back({ pos, GREY, 0 });
  Problem p = problem(v);
  static const Str PROBLEM_TEXT[] = { S_COUNT, S_OLD_LAYOUT, S_NEEDS_PSRAM, S_NO_ZX_KEYBOARD };
  if (p == PROBLEM_NONE) pieces.push_back({ tr((Str)(S_STAGE_ALPHA + v.stage)), GREY, 0 });
  else pieces.push_back({ tr(PROBLEM_TEXT[p]), p == PROBLEM_KEYBOARD ? AMBER : RED, 0 });
  if (v.id == loaded) pieces.push_back({ tr(S_LOADED), GREEN, 0 });
  if (verify) {
    static const int ICON[] = { 3, 2, 1, 1, 2 };  // by Check
    static const RGB888 ICON_COLOR[] = { GREY, RED, AMBER, GREEN, RED };
    pieces.push_back({ "  ", ICON_COLOR[(int)v.check], ICON[(int)v.check] });
  }
  // small font, inside the box and right of the arrows (x 10-18), which it would cover
  const int X0 = 22, CHARS = 47;
  int length = 0;
  for (size_t i = 0; i < pieces.size(); ++i) length += latin1(pieces[i].text).size() + (i ? 5 : 0);
  if (length > CHARS) length = CHARS;
  int x = X0, left = (CHARS - length) / 2;
  line(x, 171, left, "", GREY, true);
  x += left * 6;
  // the mark goes last and always whole: a line too long loses text, not the mark (a mark cut at
  // the end was drawn past the part of the line that is cleared, and stayed on the screen)
  const int END = X0 + CHARS * 6;
  int markWidth = verify ? (5 + 2) * 6 : 0;
  for (size_t i = 0; i < pieces.size(); ++i) {
    bool mark = pieces[i].icon != 0;
    int end = mark ? END : END - markWidth;
    if (i) {
      if (x + 30 > end) continue;
      line(x, 171, 5, "-", GREY, true);
      x += 30;
    }
    int n = std::min<int>(latin1(pieces[i].text).size(), (end - x) / 6);
    if (n <= 0) continue;
    line(x, 171, n, pieces[i].text, pieces[i].color, true);
    if (mark) icon(x + 2, 172, pieces[i].icon, pieces[i].color);
    x += n * 6;
  }
  if (x < END) line(x, 171, (END - x) / 6, "", GREY, true);

  countdown(seconds);
  filterCell();
}

// 8x8 marks for the fingerprint: 1 tick, 2 cross, 3 dots
void Ui::icon(int x, int y, int kind, RGB888 color) {
  if (kind == 1) {
    static const int TICK[][2] = { {0,4},{1,5},{2,6},{3,5},{4,4},{5,3},{6,2},{7,1} };
    for (auto const & p : TICK) box(x + p[0], y + p[1], 1, 2, color, color, 0);
  } else if (kind == 2) {
    for (int i = 0; i < 7; ++i) { box(x + i, y + i, 2, 1, color, color, 0); box(x + 6 - i, y + i, 2, 1, color, color, 0); }
  } else for (int i = 0; i < 3; ++i) box(x + i * 3, y + 6, 1, 1, color, color, 0);
}

void Ui::scanScreen(int seconds) {
  clear();
  // a frame on the edge of the drawing area shows whether the picture is complete
  box(0, 0, 320, 240, BLACK, WHITE, 2);
  image((320 - logo.w) / 2, 16, logo);
  centered(160, 62, tr(S_SCAN_TITLE), GREY, true);
  centered(160, 100, VIDEO_INFO[mode].name, CYAN);
  centered(160, 120, VIDEO_INFO[mode].keys, GREY, true);
  fitted(150, tr(S_SCAN_PRESS), YELLOW);
  box(40, 186, 240, 12, BLACK, BLACK, 0);
  centered(160, 186, format(tr(S_SCAN_NEXT), seconds), GREY, true);
  version();
}


void Ui::credits() {
  // only allocated while it runs: the menu needs the memory for the screen
  Demo * demo = new (std::nothrow) Demo;
  printf("loader: demo needs %u bytes, %s (largest free block %u)\n", (unsigned) sizeof(Demo),
         demo ? "ok" : "not enough memory", (unsigned) heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
  if (!demo) return;
  demo->begin(fabgl::FONT_8x13.data, lang);
  uint8_t lut[64];
  for (int i = 0; i < 64; ++i) lut[i] = vga.createRawPixel(RGB222(i & 3, i >> 2 & 3, i >> 4 & 3));
  clear();
  ps2->keyboard()->emptyVirtualKeyQueue();
  int lx = ox + (320 - logo.w) / 2;
  uint8_t * logoPixels = logo.data ? (uint8_t *) malloc(logo.w * logo.h) : nullptr;
  if (logoPixels && !expandImage(logo, logoPixels)) { free(logoPixels); logoPixels = nullptr; }
  int64_t start = esp_timer_get_time();
  for (;;) {
    demo->frame((esp_timer_get_time() - start) / 1000);
    // straight into the frame buffer: chunky pixels doubled, logo on top at full resolution
    for (int y = 0; y < 240; ++y) {
      uint8_t * row = vga.getScanline(oy + y);
      const uint8_t * src = demo->px + (y >> 1) * Demo::W;
      for (int x = 0; x < 320; ++x) row[(ox + x) ^ 2] = lut[src[x >> 1]];
      if (logoPixels && y >= 6 && y < 6 + logo.h) {
        const uint8_t * l = logoPixels + (y - 6) * logo.w;
        for (int x = 0; x < logo.w; ++x)
          if (l[x] >> 6) row[(lx + x) ^ 2] = lut[l[x] & 63];
      }
    }
    bool down = false;
    auto k = ps2->keyboard()->getNextVirtualKey(&down, 0);
    if (k != fabgl::VK_NONE && down) break;
    vTaskDelay(1);  // lets the idle task run
  }
  delete demo;
  free(logoPixels);
  clear();
}

void Ui::help() {
  clear();
  centered(160, 10, tr(S_KEYS), AMBER);
  static const char * const KEY[] = { "", "", "PgUp PgDn", "Home End", "ENTER", membrane ? "DELETE" : "DEL", "F",
                                      "Ctrl+Alt+Del", "V", "O", "C", "W" };
  for (int i = 0; i < 12; ++i) {
    int y = 30 + i * 15;
    if (i < 2) {
      triangle(20, y + 5, i == 0 ? 0 : 2, CYAN);
      triangle(32, y + 5, i == 0 ? 1 : 3, CYAN);
    } else text(16, y, KEY[i], CYAN, true);
    text(96, y, tr((Str)(S_H_EMULATOR + i)), WHITE, true);
  }
  // with a joystick: its buttons in a column on the right, under a joystick
  if (pads) {
    padMark(296, 11);
    triangle(290, 35, 0, AMBER); triangle(302, 35, 1, AMBER);  // emulator: left, right
    triangle(290, 50, 2, AMBER); triangle(302, 50, 3, AMBER);  // version: up, down
    static const struct { int row; const char * button; } BUTTONS[] = { { 4, "A" }, { 9, "START" }, { 11, "MODE" } };
    for (auto const & b : BUTTONS) text(310 - (int) strlen(b.button) * 6, 30 + b.row * 15, b.button, AMBER, true);
  }
  centered(160, 212, tr(S_H_CLOSE), GREY, true);
  version();
}



void Ui::step(Str s, std::string const & detail) {
  panel();
  barDrawn = -1;  // the panel covered it
  fitted(82, tr(s), WHITE);
  if (!detail.empty()) wrapped(98, detail, CYAN);  // two lines, so file names do not leave the panel
}

void Ui::notice(Str s) {
  panel();
  if (latin1(tr(s)).size() <= 33) fitted(118, tr(s), AMBER);
  else wrapped(114, tr(s), AMBER);
  vTaskDelay(pdMS_TO_TICKS(2500));
}

void Ui::progress(int percent) {
  bar(40, 124, 240, 18, percent, barDrawn);
  line(136, 150, 6, format("%d%%", percent), WHITE, false);  // over its own background: no flicker
}

bool Ui::yesNo() {
  centered(160, 142, tr(S_YES_NO), AMBER);
  ps2->keyboard()->emptyVirtualKeyQueue();  // only keys pressed after seeing the question
  for (;;) {
    bool down = false;
    auto k = ps2->keyboard()->getNextVirtualKey(&down, -1);
    if (!down) continue;
    bool yes = k == fabgl::VK_RETURN || k == fabgl::VK_KP_ENTER;
    if (yes || k == fabgl::VK_ESCAPE) {
      step(S_WAIT);  // answer the key press at once
      return yes;
    }
  }
}

bool Ui::confirmCopy(std::string const & fromId) {
  std::string from = fromId.substr(fromId.find('/') + 1);
  panel();
  wrapped(92, format(tr(S_COPY_Q), from.c_str()), WHITE);
  return yesNo();
}

bool Ui::confirm(Str question) {
  panel();
  if (latin1(tr(question)).size() <= 33) fitted(96, tr(question), WHITE);
  else wrapped(92, tr(question), WHITE);
  return yesNo();
}

bool Ui::confirmVideoMode() {
  panel();
  centered(160, 92, tr(S_KEEP_MODE), WHITE);
  centered(160, 118, VIDEO_INFO[mode].name, CYAN);
  centered(160, 142, tr(S_YES_NO), AMBER);
  // measured against the clock, so key releases cannot restart the count
  int64_t deadline = esp_timer_get_time() + 10 * 1000000LL;
  for (int shown = -1; ; ) {
    int left = (int)((deadline - esp_timer_get_time() + 999999) / 1000000);
    if (left <= 0) return false;
    if (left != shown) {
      shown = left;
      box(140, 162, 40, 12, BLACK, BLACK, 0);
      centered(160, 163, format("%d s", left), GREY, true);
      printf("loader: confirm video mode, %d s left\n", left);
    }
    bool down = false;
    auto k = ps2->keyboard()->getNextVirtualKey(&down, 100);
    if (k == fabgl::VK_NONE || !down) continue;
    if (k == fabgl::VK_RETURN || k == fabgl::VK_KP_ENTER) return true;
    if (k == fabgl::VK_ESCAPE) return false;
  }
}


void Ui::options(Config & c) {
  enum { LANGUAGE, VERIFY, SYNC, LOG_FILE, PRERELEASES, AUTOBOOT, SCAN, CENTER_X, CENTER_Y, ROWS };
  static const int AUTOBOOT_STEPS[] = { 0, 1, 2, 3, 5, 10, 15, 30 };
  const int STEPS = sizeof(AUTOBOOT_STEPS) / sizeof(AUTOBOOT_STEPS[0]);
  bool crt = VIDEO_SIGNAL[mode].w > 320;  // the position only moves the picture in the CRT modes
  bool * value[ROWS] = { nullptr, &c.verify, &c.videoSync, &c.log, &c.updatePrereleases };
  int sel = 0;
  // one row, over its own background: moving or changing a value only redraws the rows involved
  auto row = [&](int i) {
    int y = 34 + i * 18;
    bool usable = crt || (i != CENTER_X && i != CENTER_Y);
    if (i == sel) box(12, y - 4, 296, 17, DARK, CYAN);
    else box(12, y - 4, 296, 17, BLACK, BLACK, 0);
    if (i == LANGUAGE) {
      image(24, y - 2, flags[c.lang]);  // 14 high, inside the 15 of the row
      text(56, y + 1, tr(S_OPT_LANGUAGE), WHITE, true);
    } else if (i <= PRERELEASES) {
      checkbox(26, y, *value[i]);
      text(44, y + 1, tr(i == PRERELEASES ? S_OPT_PRERELEASES : (Str)(S_OPT_VERIFY + i - 1)), *value[i] ? WHITE : GREY, true);
      return;
    } else text(26, y + 1, tr((Str)(S_OPT_AUTOBOOT + i - AUTOBOOT)), usable ? WHITE : GREY, true);
    std::string v;
    if (i == LANGUAGE) v = LANG_NAME[c.lang];
    else if (i == AUTOBOOT) v = c.autoboot ? format("%d s", c.autoboot) : tr(S_OFF);
    else if (i == SCAN) v = format("%d s", c.scanSeconds);
    else v = format("%+d", i == CENTER_X ? c.centerX : c.centerY);
    v = "< " + v + " >";
    text(300 - (int)latin1(v).size() * 6, y + 1, v, usable ? CYAN : GREY, true);
  };
  bool full = true;
  for (;;) {
    if (full) {
      // the language (every text) or the position of the picture changed: all again
      lang = c.lang;  // the screen itself follows the language being chosen
      setOrigin(c.centerX, c.centerY);
      clear();
      centered(160, 10, tr(S_OPTIONS), AMBER);
      for (int i = 0; i < ROWS; ++i) row(i);
      centered(160, 200, tr(S_OPT_HELP), GREY, true);
      version();
      full = false;
    }
    bool down = false;
    auto k = ps2->keyboard()->getNextVirtualKey(&down, -1);
    if (!down) continue;
    bool change = k == fabgl::VK_SPACE || k == fabgl::VK_RETURN || k == fabgl::VK_KP_ENTER;
    int dir = k == fabgl::VK_LEFT ? -1 : (k == fabgl::VK_RIGHT || change) ? 1 : 0;
    int was = sel;
    if (k == fabgl::VK_UP) sel = (sel + ROWS - 1) % ROWS;
    else if (k == fabgl::VK_DOWN) sel = (sel + 1) % ROWS;
    else if (k == fabgl::VK_ESCAPE || k == fabgl::VK_o || k == fabgl::VK_O) return;
    else if (sel >= VERIFY && sel <= PRERELEASES) { if (change) *value[sel] = !*value[sel]; }
    else if (!dir) continue;
    else if (sel == LANGUAGE) { c.lang = (Lang)((c.lang + LANG_COUNT + dir) % LANG_COUNT); full = true; }
    else if (sel == AUTOBOOT) {
      // the next step up or down; a value from loader.ini between two steps goes to one of them
      int at = 0;
      while (at < STEPS - 1 && AUTOBOOT_STEPS[at] < c.autoboot) ++at;
      if (AUTOBOOT_STEPS[at] == c.autoboot) at = (at + STEPS + dir) % STEPS;
      else if (dir < 0) at = at > 0 ? at - 1 : 0;
      c.autoboot = AUTOBOOT_STEPS[at];
    } else if (sel == SCAN) c.scanSeconds = std::max(2, std::min(10, c.scanSeconds + dir));
    else if (crt && sel == CENTER_X) { c.centerX = std::max(-16, std::min(16, c.centerX + dir)); full = true; }
    else if (crt && sel == CENTER_Y) { c.centerY = std::max(-16, std::min(16, c.centerY + dir)); full = true; }
    if (full) continue;
    if (was != sel) row(was);
    row(sel);
  }
}

int Ui::chooseVideo() {
  int sel = mode;
  // a mode per line; 2+E is the same mode as 1+E: shown on that line
  auto line = [&](int i) {
    if (i == V_CRT384_2E) i = V_CRT384;
    int y = 36 + (i > V_CRT384_2E ? i - 1 : i) * 15;
    bool on = i == sel || (i == V_CRT384 && sel == V_CRT384_2E);
    bool current = i == mode || (i == V_CRT384 && mode == V_CRT384_2E);
    if (on) box(24, y - 2, 272, 14, DARK, CYAN);
    else box(24, y - 2, 272, 14, BLACK, BLACK, 0);
    text(36, y, i == V_CRT384 ? "1+E 2+E" : VIDEO_INFO[i].keys, on ? CYAN : GREY, true);
    text(96, y, VIDEO_INFO[i].name, current ? GREEN : WHITE, true);
  };
  // checkbox: write the mode into the emulator settings before booting
  auto sync = [&]() {
    box(28, 176, 264, 12, BLACK, BLACK, 0);
    checkbox(30, 178, videoSync);
    text(48, 179, tr(S_VIDEO_SYNC), videoSync ? WHITE : GREY, true);
  };
  clear();
  centered(160, 14, tr(S_VIDEO_TITLE), AMBER);
  for (int i = 0; i < VIDEO_COUNT; ++i) if (i != V_CRT384_2E) line(i);
  sync();
  centered(160, 198, tr(S_VIDEO_HELP), GREY, true);
  centered(160, 212, tr(S_VIDEO_BOOTKEYS), GREY, true);
  version();
  for (;;) {
    bool down = false;
    auto k = ps2->keyboard()->getNextVirtualKey(&down, -1);
    if (!down) continue;
    if (sel == V_CRT384_2E) sel = V_CRT384;
    int was = sel;
    if (k == fabgl::VK_UP) sel = (sel + VIDEO_COUNT - 1) % VIDEO_COUNT;
    else if (k == fabgl::VK_DOWN) sel = (sel + 1) % VIDEO_COUNT;
    if (sel == V_CRT384_2E) sel = k == fabgl::VK_UP ? V_CRT384 : V_CRT768;
    else if (k == fabgl::VK_RETURN || k == fabgl::VK_KP_ENTER) return sel;
    else if (k == fabgl::VK_ESCAPE) return -1;
    else if (k == fabgl::VK_a || k == fabgl::VK_A || k == fabgl::VK_SPACE) { videoSync = !videoSync; sync(); }
    if (was != sel) { line(was); line(sel); }
  }
}

void Ui::error(Failure const & f) {
  panel();
  if (latin1(tr(f.message)).size() <= 33) fitted(88, tr(f.message), RED);
  else wrapped(84, tr(f.message), RED);
  wrapped(110, f.detail, WHITE);  // file names over two lines
  centered(160, 150, tr(S_PRESS_KEY), GREY);
}
