#include "ui.h"

#include <algorithm>
#include <new>
#include <stdio.h>
#include <string.h>

#include "esp_heap_caps.h"
#include "esp_ota_ops.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "bt.h"
#include "demo.h"
#include "fingerprint.h"
#include "input.h"
#include "layout.h"
#include "logos.h"
#include "menu.h"
#include "restart.h"

void Ui::loadImages(std::vector<Emulator> const & list) {
  if (!logo.data) {  // may be called first without emulators (video mode search)
    logo = loadImage("logo");
    for (int i = 0; i < LANG_COUNT; ++i) flags[i] = loadImage(std::string("flag_") + LANG_CODE[i]);
  }
  // a logo on the card goes before the one built in
  art.clear();
  cardLogos.clear();
  cardLogos.reserve(list.size());  // art points into these strings
  for (auto const & e : list) {
    cardLogos.push_back(readLogo(e.key));
    std::string const & d = cardLogos.back();
    Image img;
    if (!d.empty()) {
      img.data = (const uint8_t *)d.data();
      img.size = d.size();
      img.w = img.data[4] | img.data[5] << 8;
      img.h = img.data[6] | img.data[7] << 8;
    } else
      img = loadImage(e.key);
    art.push_back(img);
  }
}

void Ui::message(Str s) {
  clear();
  image((320 - logo.w) / 2, 14, logo);
  centered(160, 110, tr(s), WHITE, true);
  version();
}

// Keys and what they do, two rows of four columns above the stripe (layout.h): keys in cyan, then
// the function. The filter is shown in its cell, amber when on.
void Ui::keysGrid() {
  KeysGrid g = ::keysGrid(lang, membrane, pad ? padKind : PADKIND_NONE);
  box(0, 186, 320, 27, BLACK, BLACK, 0);
  for (int cell = 0; cell < CELLS; ++cell) {
    int c = cell % 4, y = cell >= 4 ? 202 : 190, x = g.keyX[c];
    if (cell == CELL_EMULATOR) {
      triangle(x + 3, y + 4, 0, CYAN);
      triangle(x + 11, y + 4, 1, CYAN);
    } else if (cell == CELL_VERSION) {
      triangle(x + 3, y + 4, 2, CYAN);
      triangle(x + 11, y + 4, 3, CYAN);
    } else
      text(x, y, g.key[cell], CYAN, true);
    if (cell != CELL_FILTER) text(g.labelX[c], y, g.label[cell], GREY, true);
  }
  filterX = g.labelX[3];
  filterChars_ = g.filterChars;
  filterShown = -1;
}

// The filter cell, when the filter changes
void Ui::filterCell() {
  if (filterShown == filter || filterX < 0) return;
  filterShown = filter;
  line(filterX, 202, filterChars_, "", GREY, true);
  text(filterX, 202, filterName(lang, filter), filter == FILTER_ALL ? GREY : AMBER, true);
}

// "Select an emulator", or the auto boot countdown in its place
// The computers of the selected card, from right to left: where they are comes from the clock, so a
// late call (the card read meanwhile) jumps ahead instead of slowing down
void Ui::scrollModels() {
  if (modelsX < 0 || models.empty()) return;
  static constexpr int PIXELS_PER_SECOND = 40, WIDTH = 92;
  int shift = (int)((esp_timer_get_time() / 1000 - modelsStart) * PIXELS_PER_SECOND / 1000) - WIDTH;
  strip(modelsX + 4, 120, WIDTH, models + " · ", shift, CYAN, DARK);
}

void Ui::countdown(int seconds) {
  if (subtitle == seconds) return;
  subtitle = seconds;
  line(0, 48, 40, seconds > 0 ? format(tr(S_AUTOBOOT), seconds) : std::string(tr(S_SELECT)),
       seconds > 0 ? YELLOW : GREY, false);
}

// Where the version shown is among them: a thin bar on the right of the version box, the part lit
// in amber; nothing with one version or none
void Ui::positionBar(int at, int count) {
  const int X = 307, Y = 155, H = 27;
  if (count < 2) {
    box(X, Y, 3, H, BLACK, BLACK, 0);
    return;
  }
  int thumb = std::max(3, H / count);
  int top = Y + (H - thumb) * at / (count - 1);
  box(X, Y, 3, H, RGB888(85, 85, 85), RGB888(85, 85, 85), 0);
  box(X, top, 3, thumb, AMBER, AMBER, 0);
}

// The arrows of the version box: lit (white) for a moment when the version changes
void Ui::versionArrows(int lit) {
  RGB888 base = arrowsShown ? AMBER : BLACK;
  triangle(14, 162, 2, lit == 2 ? WHITE : base);
  triangle(14, 174, 3, lit == 3 ? WHITE : base);
}

void Ui::screensaver() {
  if (!logo.data) return;
  fabgl::Canvas cv(&vga);
  int w = cv.getWidth(), h = cv.getHeight();
  cv.setBrushColor(BLACK);
  cv.clear();
  cv.waitCompletion(false);
  // whole screen coordinates (image() adds the origin of the layout)
  int x = (w - logo.w) / 2, y = (h - logo.h) / 2, dx = 1, dy = 1;
  ps2->keyboard()->emptyVirtualKeyQueue();
  for (;;) {
    image(x - ox, y - oy, logo, true);
    bool down = false;
    auto k = ps2->keyboard()->getNextVirtualKey(&down, 40);
    if (k != fabgl::VK_NONE && down) break;
    // one pixel a step; the opaque image covers its old place but for the line it leaves
    if (x + dx < 0 || x + dx + logo.w > w) dx = -dx;
    if (y + dy < 0 || y + dy + logo.h > h) dy = -dy;
    cv.fillRectangle(dx > 0 ? x : x + logo.w - 1, y, dx > 0 ? x : x + logo.w - 1, y + logo.h - 1);
    cv.fillRectangle(x, dy > 0 ? y : y + logo.h - 1, x + logo.w - 1, dy > 0 ? y : y + logo.h - 1);
    cv.waitCompletion(false);
    x += dx;
    y += dy;
  }
  ps2->keyboard()->emptyVirtualKeyQueue();  // the key up, and anything else pressed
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

void Ui::splashStep(Str what) {
  line(34, 186, 42, tr(what), GREY, true);  // centred over its own background, inside the panel
}

void Ui::splashRow(int row, Str label, std::string const & value, RGB888 color) {
  // "label ........ value": the value at the right, dots between them
  const int X0 = 40, X1 = 280, y = 82 + row * 22;
  std::string name = latin1(tr(label)), shown = latin1(value.empty() ? "..." : value);
  int dx = X0 + (int)name.size() * 8 + 8;
  size_t room = (X1 - 8 - dx) / 8;  // what fits after the label and a dot: "ESPectrum (No PSRAM)" whole
  if (shown.size() > room) shown.resize(room);
  int vx = X1 - (int)shown.size() * 8;
  box(X0, y, X1 - X0, 13, BLACK, BLACK, 0);
  text(X0, y, tr(label), WHITE);
  if (vx - 8 > dx) text(dx, y, std::string((vx - 8 - dx) / 8, '.'), RGB888(85, 85, 85));
  text(vx, y, shown, value.empty() ? AMBER : color);
}

void Ui::menu(std::vector<Emulator> const & list, std::vector<int> const & ver, int sel, std::string const & loaded,
              int seconds, bool full) {
  if (full) {
    clear();
    const RGB888 stripes[4] = { RED, YELLOW, GREEN, CYAN };
    for (int i = 0; i < 4; ++i) box(0, i * 2, 320, 2, stripes[i], stripes[i], 0);
    image((320 - logo.w) / 2, 14, logo);
    subtitle = -1;  // drawn below, with the countdown if there is one
    if (!list.empty()) box(4, 151, 312, 34, BLACK, AMBER);
    keysGrid();
    foot();
    for (auto & k : cardKey) k = -1;
  }
  if (list.empty()) {
    // no images on the card: what to do, where the cards go, and no version box
    models.clear();
    modelsX = -1;
    if (full) {
      centered(160, 92, tr(S_NO_BIN), AMBER);
      keysOn = PADSCREEN_MENU;  // "W for WiFi": the button of the menu (MODE, SELECT)
      centered(160, 112, tr(S_NO_BIN_HINT), GREY, true);
      keysOn = PADSCREEN_OTHER;
    }
    return;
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
    if (art[n].data)
      image(x + (100 - art[n].w) / 2, 72 + (32 - art[n].h) / 2, art[n]);
    else
      centered(x + 50, 82, e.title.substr(0, 11), WHITE);
    centered(x + 50, 110, e.system, on ? WHITE : GREY, true);
    centered(x + 50, 132, format(tr(nv == 1 ? S_VERSIONS_ONE : S_VERSIONS_MANY), nv), on ? CYAN : GREY, true);
    if (on) {
      models = e.models;
      modelsX = x;
      modelsStart = esp_timer_get_time() / 1000;
      scrollModels();
    }
  }
  triangle(1, 106, 0, first > 0 ? WHITE : BLACK);
  triangle(318, 106, 1, first + shown < count ? WHITE : BLACK);

  // version box: its lines are written over the old ones
  Emulator const & e = list[sel];
  Version const & v = e.versions[ver[sel]];
  std::vector<int> visible = visibleVersions(e, filter, loaded, pinned);
  arrowsShown = visible.size() > 1;
  versionArrows(-1);
  const char * kindName = tr((Str)(S_STAGE_ALPHA + STAGE_RELEASE + FILTER_RELEASE - filter));
  if (visible.empty()) {  // nothing of this kind for this emulator
    // two centred lines: what there is not, and the key of the filter, "(F: filter)"
    std::string s = format(tr(S_NO_VERSIONS), kindName);
    size_t cut = s.rfind(" (");
    std::string what = s.substr(0, cut), how = cut == std::string::npos ? "" : s.substr(cut + 1);
    bool fits = (int)latin1(what).size() <= 34;
    line(fits ? 24 : 22, 155, fits ? 34 : 47, what, AMBER, !fits);
    line(22, 171, 47, how, GREY, true);
    positionBar(0, 0);
    countdown(seconds);
    filterCell();
    return;
  }
  // first line, centred: where the image is published (fingerprint database), then the version and
  // when it was published, "1.4.15 (01-03-2026)"
  // second line: the position on the left, always in the same place; centred on the same axis as the
  // first line, its kind ("Release"), a problem or (upg), loaded, and the fingerprint mark
  const int CX = 160;  // the axis of both lines
  std::string title = v.shown();
  if (v.date) {
    char date[16];
    snprintf(date, sizeof(date), " (%02u-%02u-%04u)", (unsigned)(v.date % 100), (unsigned)(v.date / 100 % 100),
             (unsigned)(v.date / 10000));
    title += date;
  }
  bool origin = v.origin > ORIGIN_NONE && v.origin < ORIGIN_COUNT;
  {
    // big font (8 px), x 24-296: the icon takes two cells (8 px and a gap)
    const int L0 = 24, CELLS = 34;
    int room = CELLS - (origin ? 2 : 0);
    std::string shown = latin1(title).size() > (size_t)room ? title.substr(0, room) : title;
    int cells = latin1(shown).size() + (origin ? 2 : 0);
    int x = std::max(L0, CX - cells * 4);
    int lead = (x - L0) / 8;
    x = L0 + lead * 8;
    line(L0, 155, lead, "", WHITE, false);
    if (origin) {
      line(x, 155, 2, "", WHITE, false);
      icon(x, 158, 10 + v.origin, WHITE);
      x += 16;
    }
    int n = latin1(shown).size();
    line(x, 155, n, shown, WHITE, false);
    x += n * 8;
    if (x < L0 + CELLS * 8) line(x, 155, (L0 + CELLS * 8 - x) / 8, "", WHITE, false);
  }
  char pos[40];
  int at = std::find(visible.begin(), visible.end(), ver[sel]) - visible.begin();
  positionBar(at, visible.size());
  if (visible.size() < e.versions.size())
    snprintf(pos, sizeof(pos), "%d/%d (%d)", at + 1, (int)visible.size(), (int)e.versions.size());
  else
    snprintf(pos, sizeof(pos), "%d/%d", at + 1, (int)visible.size());
  // icon: 0 none, 1 tick, 2 cross, 3 dots (fingerprint: verified, known, unknown or wrong, pending)
  struct Piece {
    std::string text;
    RGB888 color;
    int icon;
  };
  std::vector<Piece> pieces;
  std::string kind = tr((Str)(S_STAGE_ALPHA + v.stage));
  if (!kind.empty() && kind[0] >= 'a' && kind[0] <= 'z') kind[0] -= 'a' - 'A';
  pieces.push_back({ kind, WHITE, 0 });
  Problem p = problem(v);
  static const Str PROBLEM_TEXT[] = { S_COUNT, S_OLD_LAYOUT, S_NEEDS_PSRAM, S_NO_ZX_KEYBOARD };
  if (p != PROBLEM_NONE) pieces.push_back({ tr(PROBLEM_TEXT[p]), p == PROBLEM_KEYBOARD ? AMBER : RED, 0 });
  // an update file (.upg): its version is the one of its fingerprint
  else if (v.app())
    pieces.push_back({ "(upg)", CYAN, 0 });
  if (v.id == loaded) pieces.push_back({ tr(S_LOADED), GREEN, 0 });
  if (verify) {
    static const int ICON[] = { 3, 2, 1, 1, 2 };  // by Check
    static const RGB888 ICON_COLOR[] = { GREY, RED, AMBER, GREEN, RED };
    pieces.push_back({ "  ", ICON_COLOR[(int)v.check], ICON[(int)v.check] });
  }
  // small font (6 px), inside the box and right of the arrows (x 10-18), which it would cover
  const int X0 = 22, CHARS = 47, END = X0 + CHARS * 6;
  int posChars = latin1(pos).size();
  line(X0, 171, posChars, pos, GREY, true);
  int x = X0 + posChars * 6;
  // the centred part: " - " between texts (18 px), one space before the mark
  auto gap = [&](size_t i) { return i == 0 ? 0 : pieces[i].icon ? 6 : 18; };
  int width = 0;
  for (size_t i = 0; i < pieces.size(); ++i) width += latin1(pieces[i].text).size() * 6 + gap(i);
  int start = std::max(x + 12, CX - width / 2);
  start = X0 + (start - X0 + 5) / 6 * 6;  // on the grid of the cells
  line(x, 171, (start - x) / 6, "", GREY, true);
  x = start;
  // the mark goes last and always whole: a line too long loses text, not the mark
  int markWidth = 0;
  for (auto const & piece : pieces)
    if (piece.icon) markWidth += (2 + 3) * 6;
  for (size_t i = 0; i < pieces.size(); ++i) {
    bool mark = pieces[i].icon != 0;
    int end = mark ? END : END - markWidth;
    if (i) {
      if (x + gap(i) > end) continue;
      line(x, 171, gap(i) / 6, mark ? " " : " - ", GREY, true);
      x += gap(i);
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
  if (kind > 10) {
    // origin, 8x8: GitHub (a git branch), Patreon (its P), the web (a globe), private (an envelope)
    static const uint8_t ART[4][8] = {
      { 0xC3, 0xC3, 0x42, 0x44, 0x48, 0x70, 0xC0, 0xC0 },
      { 0x9C, 0xBE, 0xBE, 0xBE, 0x9C, 0x80, 0x80, 0x80 },
      { 0x3C, 0x5A, 0x99, 0xFF, 0x99, 0x5A, 0x3C, 0x00 },
      { 0x00, 0xFF, 0xC3, 0xA5, 0x99, 0x81, 0xFF, 0x00 },
    };
    static const RGB888 COLOR[4] = { WHITE, RGB888(255, 85, 85), AMBER, RGB888(170, 255, 85) };
    int k = kind - 11;
    for (int r = 0; r < 8; ++r)
      for (int c = 0; c < 8; ++c)
        if (ART[k][r] >> (7 - c) & 1) box(x + c, y + r, 1, 1, COLOR[k], COLOR[k], 0);
    return;
  }
  if (kind == 1) {
    static const int TICK[][2] = { { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 5 }, { 4, 4 }, { 5, 3 }, { 6, 2 }, { 7, 1 } };
    for (auto const & p : TICK) box(x + p[0], y + p[1], 1, 2, color, color, 0);
  } else if (kind == 2) {
    for (int i = 0; i < 7; ++i) {
      box(x + i, y + i, 2, 1, color, color, 0);
      box(x + 6 - i, y + i, 2, 1, color, color, 0);
    }
  } else
    for (int i = 0; i < 3; ++i) box(x + i * 3, y + 6, 1, 1, color, color, 0);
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
  printf("loader: demo needs %u bytes, %s (largest free block %u)\n", (unsigned)sizeof(Demo),
         demo ? "ok" : "not enough memory", (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
  if (!demo) return;
  demo->begin(fabgl::FONT_8x13.data, lang);
  uint8_t lut[64];
  for (int i = 0; i < 64; ++i) lut[i] = vga.createRawPixel(RGB222(i & 3, i >> 2 & 3, i >> 4 & 3));
  clear();
  ps2->keyboard()->emptyVirtualKeyQueue();
  int lx = ox + (320 - logo.w) / 2;
  uint8_t * logoPixels = logo.data ? (uint8_t *)malloc(logo.w * logo.h) : nullptr;
  if (logoPixels && !expandImage(logo, logoPixels)) {
    free(logoPixels);
    logoPixels = nullptr;
  }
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
  static const char * const KEY[] = { "",  "",  "PgUp PgDn", "Home End", "ENTER", "DEL",       "F", "Ctrl+Alt+Del",
                                      "V", "O", "C",         "W",        "B",     "1-4+Q/W/E", "X", "PrtScr" };
  // the membrane of the ZX Spectrum (zxkeyboard.cpp): the arrows and DELETE with CAPS SHIFT (CS); the keys
  // it does not have, a dash
  static const char * const ZX[] = { "CS+5 CS+8", "CS+6 CS+7", "-", "-", "ENTER", "CS+0",      "F", "-",
                                     "V",         "O",         "C", "W", "B",     "1-4+Q/W/E", "X", "-" };
  const int ROWS = 16, STEP = 11;  // close together: the screenshot is one more
  for (int i = 0; i < ROWS; ++i) {
    int y = 26 + i * STEP;
    if (membrane)
      text(16, y, ZX[i], ZX[i][0] == '-' ? GREY : CYAN, true);
    else if (i < 2) {
      triangle(20, y + 5, i == 0 ? 0 : 2, CYAN);
      triangle(32, y + 5, i == 0 ? 1 : 3, CYAN);
    } else
      text(16, y, KEY[i], CYAN, true);
    text(96, y, tr((Str)(S_H_EMULATOR + i)), WHITE, true);
  }
  // with a joystick: its buttons in a column on the right, under a joystick
  if (pads) {
    padMark(296, 11);
    triangle(290, 31, 0, AMBER);
    triangle(302, 31, 1, AMBER);  // emulator: left, right
    triangle(290, 31 + STEP, 2, AMBER);
    triangle(302, 31 + STEP, 3, AMBER);  // version: up, down
    // the buttons of the menu (pad.h), named as the pad used last names them (a DB9 joystick if none yet)
    static const struct {
      int row;
      PadKey key;
    } BUTTONS[] = { { 4, PADKEY_ENTER }, { 6, PADKEY_FILTER },     { 8, PADKEY_VIDEO },      { 9, PADKEY_OPTIONS },
                    { 11, PADKEY_WIFI }, { 12, PADKEY_BLUETOOTH }, { 15, PADKEY_SCREENSHOT } };
    PadKind kind = padKind != PADKIND_NONE ? padKind : PADKIND_DB9;
    for (auto const & b : BUTTONS) {
      const char * name = padButtonFor(b.key, kind, PADSCREEN_MENU);
      if (name) text(310 - (int)strlen(name) * 6, 26 + b.row * STEP, name, AMBER, true);
    }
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
  if (latin1(tr(s)).size() <= 33)
    fitted(118, tr(s), AMBER);
  else
    wrapped(114, tr(s), AMBER);
  vTaskDelay(pdMS_TO_TICKS(latin1(tr(s)).size() <= 33 ? 2500 : 4000));  // two lines take longer to read
}

void Ui::progress(int percent) {
  bar(40, 124, 240, 18, percent, barDrawn);
  line(136, 150, 6, format("%d%%", percent), WHITE, false);  // over its own background: no flicker
}

// The answers of a question in the panel, named as the device used last names them
void Ui::yesNoLine() {
  box(24, 138, 272, 14, BLACK, BLACK, 0);
  centered(160, 142, tr(S_YES_NO), AMBER);
}

bool Ui::yesNo() {
  yesNoLine();
  ps2->keyboard()->emptyVirtualKeyQueue();  // only keys pressed after seeing the question
  for (;;) {
    bool down = false;
    auto k = ps2->keyboard()->getNextVirtualKey(&down, -1);
    if (!down) continue;
    if (followKeys()) yesNoLine();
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
  if (latin1(tr(question)).size() <= 33)
    fitted(96, tr(question), WHITE);
  else
    wrapped(92, tr(question), WHITE);
  return yesNo();
}

bool Ui::confirmVideoMode() {
  panel();
  centered(160, 92, tr(S_KEEP_MODE), WHITE);
  centered(160, 118, VIDEO_INFO[mode].name, CYAN);
  yesNoLine();
  // measured against the clock, so key releases cannot restart the count
  int64_t deadline = esp_timer_get_time() + 10 * 1000000LL;
  for (int shown = -1;;) {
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
    if (followKeys()) yesNoLine();
    if (k == fabgl::VK_RETURN || k == fabgl::VK_KP_ENTER) return true;
    if (k == fabgl::VK_ESCAPE) return false;
  }
}

void Ui::options(Config & c) {
  // the lines of the list: section headings, and options of four kinds
  enum Kind { HEAD, CHECK, VALUE, LINK };
  enum Id { NONE, LANGUAGE, AUTOBOOT, SAVER, SCAN, CSYNC, CENTER_X, CENTER_Y, BLUETOOTH };
  struct Line {
    Kind kind;
    Str label;
    Id id;
    bool * flag;  // CHECK: the setting it turns on and off
  };
  const Line LINES[] = {
    { HEAD, S_SEC_GENERAL, NONE, nullptr },
    { VALUE, S_OPT_LANGUAGE, LANGUAGE, nullptr },
    { VALUE, S_OPT_AUTOBOOT, AUTOBOOT, nullptr },
    { VALUE, S_OPT_SAVER, SAVER, nullptr },
    { CHECK, S_OPT_LOG, NONE, &c.log },
    { HEAD, S_SEC_VIDEO, NONE, nullptr },
    { VALUE, S_OPT_SCAN, SCAN, nullptr },
    { CHECK, S_OPT_SYNC, NONE, &c.videoSync },
    { CHECK, S_OPT_CSYNC, CSYNC, &c.compositeSync },
    { VALUE, S_OPT_CENTER_X, CENTER_X, nullptr },
    { VALUE, S_OPT_CENTER_Y, CENTER_Y, nullptr },
    { HEAD, S_SEC_EMULATORS, NONE, nullptr },
    { CHECK, S_OPT_VERIFY, NONE, &c.verify },
    { CHECK, S_OPT_JOYSYNC, NONE, &c.joystickSync },
    { CHECK, S_OPT_RSTOFF, NONE, &c.resetButtonOff },
    { CHECK, S_OPT_STARTMSG, NONE, &c.startMsgOff },
    { HEAD, S_SEC_BLUETOOTH, NONE, nullptr },
    { LINK, S_H_BLUETOOTH, BLUETOOTH, nullptr },
    { HEAD, S_SEC_UPDATES, NONE, nullptr },
    { CHECK, S_OPT_LOADER_OFFER, NONE, &c.loaderOffer },
    { CHECK, S_OPT_UPDATE_CHECK, NONE, &c.updateCheck },
    { CHECK, S_OPT_DB_UPDATE, NONE, &c.dbUpdate },
    { CHECK, S_OPT_PRERELEASES, NONE, &c.updatePrereleases },
  };
  const int COUNT = sizeof(LINES) / sizeof(LINES[0]), VISIBLE = 13, TOP = 28, STEP = 14;
  static const int AUTOBOOT_STEPS[] = { 0, 1, 2, 3, 5, 10, 15, 30 };
  static const int SAVER_STEPS[] = { 0, 1, 2, 5, 10, 15, 30, 60 };
  bool crt = VIDEO_SIGNAL[mode].w > 320;  // the position only moves the picture in the CRT modes
  int sel = 1, first = 0;
  // the next step up or down; a value from loader.ini between two steps goes to one of them
  auto step = [](int now, const int * steps, int count, int dir) {
    int at = 0;
    while (at < count - 1 && steps[at] < now) ++at;
    if (steps[at] == now)
      at = (at + count + dir) % count;
    else if (dir < 0)
      at = at > 0 ? at - 1 : 0;
    return steps[at];
  };
  // one line, over its own background: moving or changing a value only redraws the lines involved
  auto row = [&](int i) {
    if (i < first || i >= first + VISIBLE) return;
    int y = TOP + (i - first) * STEP;
    Line const & l = LINES[i];
    box(12, y - 3, 296, 15, i == sel ? DARK : BLACK, i == sel ? CYAN : BLACK, i == sel ? 1 : 0);
    if (l.kind == HEAD) {
      std::string name = tr(l.label);
      text(16, y + 1, name, AMBER, true);
      int x = 16 + (int)latin1(name).size() * 6 + 6;
      box(x, y + 6, 296 - x, 1, GREY, GREY, 0);
      return;
    }
    bool usable = crt || (l.id != CENTER_X && l.id != CENTER_Y);
    if (l.kind == CHECK) {
      checkbox(26, y, *l.flag);
      text(44, y + 1, tr(l.label), *l.flag ? WHITE : GREY, true);
      return;
    }
    if (l.id == LANGUAGE) {
      image(24, y - 2, flags[c.lang]);  // 14 high, inside the 14 of the line
      text(56, y + 1, tr(l.label), WHITE, true);
    } else
      text(26, y + 1, tr(l.label), usable ? WHITE : GREY, true);
    if (l.kind == LINK) {
      triangle(294, y + 5, 1, CYAN);  // its own screen
      return;
    }
    std::string v;
    if (l.id == LANGUAGE)
      v = LANG_NAME[c.lang];
    else if (l.id == AUTOBOOT)
      v = c.autoboot ? format("%d s", c.autoboot) : tr(S_OFF);
    else if (l.id == SAVER)
      v = c.screensaver ? format(tr(S_MINUTES), c.screensaver) : tr(S_OFF);
    else if (l.id == SCAN)
      v = format("%d s", c.scanSeconds);
    else
      v = format("%+d", l.id == CENTER_X ? c.centerX : c.centerY);
    v = "< " + v + " >";
    text(300 - (int)latin1(v).size() * 6, y + 1, v, usable ? CYAN : GREY, true);
  };
  // the part of the list shown, on the bar at the right
  auto bar = [&]() {
    const int h = VISIBLE * STEP;
    int thumb = std::max(8, h * VISIBLE / COUNT);
    box(312, TOP - 4, 3, h, GREY, GREY, 0);
    box(312, TOP - 4 + (h - thumb) * first / (COUNT - VISIBLE), 3, thumb, AMBER, AMBER, 0);
  };
  auto list = [&]() {
    for (int i = first; i < first + VISIBLE && i < COUNT; ++i) row(i);
    bar();
  };
  bool full = true;
  for (;;) {
    if (full) {
      // the language (every text) or the position of the picture changed: all again
      lang = c.lang;  // the screen itself follows the language being chosen
      setOrigin(c.centerX, c.centerY);
      clear();
      centered(160, 10, tr(S_OPTIONS), AMBER);
      list();
      // on the line of the version: the lines take the screen down to it
      text(2, 229, tr(S_OPT_HELP), GREY, true);
      version();
      full = false;
    }
    bool down = false;
    auto k = ps2->keyboard()->getNextVirtualKey(&down, -1);
    if (!down) continue;
    if (followKeys()) full = true;  // the help names the keys of what was used
    bool change = k == fabgl::VK_SPACE || k == fabgl::VK_RETURN || k == fabgl::VK_KP_ENTER;
    int dir = k == fabgl::VK_LEFT ? -1 : (k == fabgl::VK_RIGHT || change) ? 1 : 0;
    int was = sel, wasFirst = first;
    if (k == fabgl::VK_UP || k == fabgl::VK_DOWN) {
      // the next option, past the headings, round at the ends
      int d = k == fabgl::VK_UP ? -1 : 1;
      do sel = (sel + COUNT + d) % COUNT;
      while (LINES[sel].kind == HEAD);
      // in view, with its heading when it is the first of its section
      int top = LINES[sel - 1].kind == HEAD ? sel - 1 : sel;
      if (top < first) first = top;
      if (sel >= first + VISIBLE) first = sel - VISIBLE + 1;
    } else if (k == fabgl::VK_ESCAPE || k == fabgl::VK_o || k == fabgl::VK_O)
      return;
    else {
      Line const & l = LINES[sel];
      if (l.kind == CHECK) {
        if (!change) continue;
        *l.flag = !*l.flag;
        if (l.id == CSYNC) {
          // the picture of the menu with it at once (only the CRT modes use it)
          videoCompositeSync(c.compositeSync);
          setMode(mode, c.centerX, c.centerY);
          full = true;
        }
      } else if (l.id == BLUETOOTH) {
        if (!change && k != fabgl::VK_RIGHT) continue;
        bluetooth(c);
        full = true;
      } else if (!dir)
        continue;
      else if (l.id == LANGUAGE) {
        c.lang = (Lang)((c.lang + LANG_COUNT + dir) % LANG_COUNT);
        full = true;
      } else if (l.id == AUTOBOOT)
        c.autoboot = step(c.autoboot, AUTOBOOT_STEPS, 8, dir);
      else if (l.id == SAVER)
        c.screensaver = step(c.screensaver, SAVER_STEPS, 8, dir);
      else if (l.id == SCAN)
        c.scanSeconds = std::max(2, std::min(10, c.scanSeconds + dir));
      else if (crt && l.id == CENTER_X) {
        c.centerX = std::max(-16, std::min(16, c.centerX + dir));
        full = true;
      } else if (crt && l.id == CENTER_Y) {
        c.centerY = std::max(-16, std::min(16, c.centerY + dir));
        full = true;
      }
    }
    if (full) continue;
    if (first != wasFirst) {
      box(12, TOP - 4, 296, VISIBLE * STEP, BLACK, BLACK, 0);
      list();
      continue;
    }
    if (was != sel) row(was);
    row(sel);
  }
}

void Ui::firstLanguage(Config & c) {
  const int SECONDS = 10;
  int sel = LANG_ES;  // a choice is made anyway after the seconds: Spanish unless another one is chosen
  int64_t end = 0;
  int shown = -1;
  bool full = true;
  ps2->keyboard()->emptyVirtualKeyQueue();
  for (;;) {
    if (full) {
      // the texts follow the flag chosen
      lang = (Lang)sel;
      clear();
      centered(160, 12, tr(S_FIRST_LANG_TITLE), AMBER);
      image(160 - flags[sel].w * 2, 34, flags[sel], true, 4);  // big, its pixels as an 8-bit game draws them
      centered(160, 98, LANG_NAME[sel], WHITE);
      for (int i = 0; i < LANG_COUNT; ++i) {
        int x = 22 + i * 58;
        if (i == sel) box(x - 4, 124, 50, 36, DARK, CYAN, 2);
        image(x, 128, flags[i], false, 2);
      }
      centered(160, 176, tr(S_FIRST_LANG_HELP), GREY, true);
      version();
      end = esp_timer_get_time() / 1000 + SECONDS * 1000;  // each change gives the whole time again
      shown = -1;
      full = false;
    }
    int left = (int)((end - esp_timer_get_time() / 1000 + 999) / 1000);
    if (left <= 0) break;
    if (left != shown) {
      // the time left, as a bar that empties
      shown = left;
      box(60, 196, 200, 6, BLACK, GREY, 1);
      box(60, 196, 200 * left / SECONDS, 6, AMBER, AMBER, 0);
      box(20, 206, 280, 12, BLACK, BLACK, 0);
      centered(160, 208, format(tr(S_FIRST_LANG_LEFT), left), AMBER, true);
    }
    bool down = false;
    auto k = ps2->keyboard()->getNextVirtualKey(&down, 100);
    if (!down) continue;
    if (followKeys()) {  // its help, as the device used names the keys
      box(0, 172, 320, 14, BLACK, BLACK, 0);
      centered(160, 176, tr(S_FIRST_LANG_HELP), GREY, true);
    }
    if (k == fabgl::VK_RETURN || k == fabgl::VK_KP_ENTER || k == fabgl::VK_SPACE || k == fabgl::VK_ESCAPE) break;
    if (k == fabgl::VK_LEFT || k == fabgl::VK_UP) {
      sel = (sel + LANG_COUNT - 1) % LANG_COUNT;
      full = true;
    } else if (k == fabgl::VK_RIGHT || k == fabgl::VK_DOWN) {
      sel = (sel + 1) % LANG_COUNT;
      full = true;
    }
  }
  c.lang = lang = (Lang)sel;
}

void Ui::bluetooth(Config & c) {
  enum { ENABLE, SHARE, PAIR, FIRST_PAD };
  BtPad list[BT_PADS_MAX];
  int count = 0, sel = 0, revision = -1, left = -1;
  BtStatus status = bluetoothStatus();
  auto rowY = [](int i) { return i < FIRST_PAD ? 34 + i * 16 : 112 + (i - FIRST_PAD) * 16; };
  auto row = [&](int i) {
    int y = rowY(i);
    if (i == sel)
      box(12, y - 4, 296, 16, DARK, CYAN);
    else
      box(12, y - 4, 296, 16, BLACK, BLACK, 0);
    if (i == ENABLE) {
      checkbox(26, y, c.bluetooth);
      text(44, y + 1, "Bluetooth", c.bluetooth ? WHITE : GREY, true);
      if (status == BT_STARTING) text(300 - textChars(tr(S_BT_STARTING)) * 6, y + 1, tr(S_BT_STARTING), AMBER, true);
    } else if (i == SHARE) {
      // not without PSRAM: every emulator with Bluetooth needs it (swap.cpp)
      bool psram = hostBoard.psramKB != 0, usable = c.bluetooth && psram;
      checkbox(26, y, usable && c.bluetoothShare);
      text(44, y + 1, tr(S_BT_SHARE), usable && c.bluetoothShare ? WHITE : GREY, true);
    } else if (i == PAIR) {
      text(44, y + 1, tr(S_BT_PAIR), status == BT_ON ? WHITE : GREY, true);
      if (left > 0) {
        std::string t = format("%d s", left);
        text(300 - (int)t.size() * 6, y + 1, t, AMBER, true);
      }
    } else {
      BtPad const & p = list[i - FIRST_PAD];
      bool on = p.seat >= 0;
      if (p.keyboard)
        keyboardMark(26, y + 1, KB_BLUETOOTH);
      else
        padMark(28, y);
      text(44, y + 1, p.name, on ? WHITE : GREY, true);
      // state at the right: connected (with the pad number), its battery when known
      std::string t = !on ? std::string(tr(S_BT_NOT_CONNECTED))
                      : p.seat == BT_SEAT_KEYBOARD
                          ? std::string(tr(S_BT_CONNECTED))
                          : std::string(tr(S_BT_CONNECTED)) + " (" + std::to_string(p.seat + 1) + ")";
      int tx = 300 - textChars(t) * 6;
      if (on && p.battery >= 0) {
        tx -= 16;
        batteryMark(289, y + 1, p.battery);
      }
      text(tx, y + 1, t, on ? GREEN : GREY, true);
    }
  };
  // what is going on, and the keys of the row
  auto foot = [&]() {
    box(0, 188, 320, 14, BLACK, BLACK, 0);
    if (status == BT_FAILED)
      centered(160, 190, tr(S_BT_FAILED), RED, true);
    else if (sel == SHARE && hostBoard.psramKB == 0)
      centered(160, 190, tr(S_NEEDS_PSRAM), AMBER, true);
    else if (left > 0)
      centered(160, 190, tr(S_BT_PAIR_HINT), AMBER, true);
    box(0, 210, 320, 12, BLACK, BLACK, 0);
    centered(160, 212, tr(sel >= FIRST_PAD ? S_BT_HELP_FORGET : S_BT_HELP), GREY, true);
  };
  auto draw = [&]() {
    clear();
    centered(160, 10, tr(S_H_BLUETOOTH), AMBER);
    text(26, 92, tr(S_BT_PAIRED), CYAN, true);
    if (!count) text(44, rowY(FIRST_PAD) + 1, tr(S_BT_NONE), GREY, true);
    for (int i = 0; i < FIRST_PAD + count; ++i) row(i);
    foot();
    version();
  };
  for (;;) {
    // pads come and go, and the pairing counts down, while the screen waits for a key
    int now = bluetoothRevision(), seconds = bluetoothPairingLeft();
    if (now != revision) {
      revision = now;
      left = seconds;
      status = bluetoothStatus();
      count = bluetoothPads(list);
      if (sel >= FIRST_PAD + count) sel = FIRST_PAD + count - 1;
      draw();
    } else if (seconds != left) {
      bool hint = (seconds > 0) != (left > 0);
      left = seconds;
      row(PAIR);
      if (hint) foot();
    }
    bool down = false;
    auto k = ps2->keyboard()->getNextVirtualKey(&down, 250);
    if (k == fabgl::VK_NONE || !down) continue;
    if (followKeys()) draw();  // the help names the keys of what was used
    int was = sel, rows = FIRST_PAD + count;
    if (k == fabgl::VK_UP)
      sel = (sel + rows - 1) % rows;
    else if (k == fabgl::VK_DOWN)
      sel = (sel + 1) % rows;
    // a pairing goes on in the menu until it ends (the mark at the foot says so)
    else if (k == fabgl::VK_ESCAPE || k == fabgl::VK_b || k == fabgl::VK_B)
      return;
    else if (k == fabgl::VK_RETURN || k == fabgl::VK_KP_ENTER || k == fabgl::VK_SPACE) {
      if (sel == ENABLE) {
        // on or off for good needs its memory back, or kept: saved, and the menu starts again
        c.bluetooth = !c.bluetooth;
        c.save();
        step(S_WAIT);
        restartToMenu();
      } else if (sel == SHARE && c.bluetooth && hostBoard.psramKB != 0) {
        c.bluetoothShare = !c.bluetoothShare;
        c.save();
        row(SHARE);
      } else if (sel == PAIR && status == BT_ON)
        bluetoothPair(left <= 0);
      else if (sel >= FIRST_PAD) {
        bool yes = confirm(S_BT_Q_FORGET);
        if (yes) {
          bluetoothForget(list[sel - FIRST_PAD].addr);
          for (int i = 0; i < 20 && bluetoothRevision() == revision; ++i) vTaskDelay(pdMS_TO_TICKS(50));
        }
        revision = -1;  // everything again, over the question
      }
      continue;
    }
    if (was != sel) {
      row(was);
      row(sel);
      foot();
    }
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
    if (on)
      box(24, y - 2, 272, 14, DARK, CYAN);
    else
      box(24, y - 2, 272, 14, BLACK, BLACK, 0);
    text(36, y, i == V_CRT384 ? "1+E 2+E" : VIDEO_INFO[i].keys, on ? CYAN : GREY, true);
    text(96, y, VIDEO_INFO[i].name, current ? GREEN : WHITE, true);
  };
  // checkbox: write the mode into the emulator settings before booting
  auto sync = [&]() {
    box(28, 176, 264, 12, BLACK, BLACK, 0);
    checkbox(30, 178, videoSync);
    // with a pad, START does it (its A chooses the mode)
    std::string label = tr(S_VIDEO_SYNC);
    if (pad && label.compare(0, 1, "A") == 0) label = "START" + label.substr(1);
    text(48, 179, label, videoSync ? WHITE : GREY, true);
  };
  auto draw = [&]() {
    clear();
    centered(160, 14, tr(S_VIDEO_TITLE), AMBER);
    for (int i = 0; i < VIDEO_COUNT; ++i)
      if (i != V_CRT384_2E) line(i);
    sync();
    centered(160, 198, tr(S_VIDEO_HELP), GREY, true);
    centered(160, 212, tr(S_VIDEO_BOOTKEYS), GREY, true);
    version();
  };
  draw();
  for (;;) {
    bool down = false;
    auto k = ps2->keyboard()->getNextVirtualKey(&down, -1);
    if (!down) continue;
    if (followKeys()) draw();  // the help names the keys of what was used
    if (sel == V_CRT384_2E) sel = V_CRT384;
    int was = sel;
    if (k == fabgl::VK_UP)
      sel = (sel + VIDEO_COUNT - 1) % VIDEO_COUNT;
    else if (k == fabgl::VK_DOWN)
      sel = (sel + 1) % VIDEO_COUNT;
    if (sel == V_CRT384_2E)
      sel = k == fabgl::VK_UP ? V_CRT384 : V_CRT768;
    else if (k == fabgl::VK_RETURN || k == fabgl::VK_KP_ENTER)
      return sel;
    else if (k == fabgl::VK_ESCAPE)
      return -1;
    else if (k == fabgl::VK_a || k == fabgl::VK_A || k == fabgl::VK_SPACE || k == fabgl::VK_O) {  // O: START
      videoSync = !videoSync;
      sync();
    }
    if (was != sel) {
      line(was);
      line(sel);
    }
  }
}

void Ui::error(Failure const & f) {
  panel();
  if (latin1(tr(f.message)).size() <= 33)
    fitted(88, tr(f.message), RED);
  else
    wrapped(84, tr(f.message), RED);
  wrapped(110, f.detail, WHITE);  // file names over two lines
  centered(160, 150, tr(S_PRESS_KEY), GREY);
}
