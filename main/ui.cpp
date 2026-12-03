#include "ui.h"
#include "menu.h"
#include "demo.h"
#include <new>
#include "esp_heap_caps.h"
#include <stdio.h>
#include <string.h>
#include <algorithm>
#include "esp_ota_ops.h"
#include "esp_timer.h"

static const RGB888 BLACK(0, 0, 0), WHITE(255, 255, 255), GREY(170, 170, 170), DARK(0, 0, 85),
                    CYAN(0, 255, 255), AMBER(255, 170, 0), RED(255, 0, 0), YELLOW(255, 255, 0), GREEN(0, 255, 0);

// UTF-8 to Latin-1 (the fonts used are codepage 1252)
static std::string latin1(std::string const & s) {
  std::string out;
  for (size_t i = 0; i < s.size(); ++i) {
    uint8_t c = s[i];
    if (c < 0x80) out += (char)c;
    else if ((c == 0xC2 || c == 0xC3) && i + 1 < s.size()) out += (char)(((c & 3) << 6) | (s[++i] & 0x3F));
    else { out += '?'; while (i + 1 < s.size() && (s[i + 1] & 0xC0) == 0x80) ++i; }
  }
  return out;
}

// Signal of each mode: the timing table of CPCESP 1.0 (tools/video_modes.py), as FabGL modelines.
// Doublescanned modes count lines in pairs, so odd porches are rounded by one line. The 720 and
// 768 wide modes are drawn with half the pixels at half the clock: the monitor gets the same
// signal. The menu is drawn in a 320x240 area (352x272 in CRT, room for centering) in the middle.
struct Video { const char * modeline; int w, h; };

#define CRT_384 "\"384x288@50 15kHz\" 8 384 412 460 512 288 298 301 312 +HSync +VSync"

static const Video VIDEO[VIDEO_COUNT] = {
  { "\"384x288@60\" 17 384 400 432 480 288 290 295 300 +HSync +VSync DoubleScan",         320, 240 },
  { "\"400x300@60\" 20 400 420 484 528 300 300 302 314 +HSync +VSync DoubleScan",         320, 240 },
  { "\"720x288@60\" 16.3339 360 372 408 456 288 289 291 299 +HSync +VSync DoubleScan",    320, 240 },
  { "\"384x288@50\" 14.7736 384 416 440 472 288 290 293 312 +HSync +VSync DoubleScan",    320, 240 },
  { "\"400x300@50\" 16.5264 400 420 484 528 300 300 302 312 +HSync +VSync DoubleScan",    320, 240 },
  { "\"720x288@50\" 14.2729 360 372 408 456 288 299 301 312 +HSync +VSync DoubleScan",    320, 240 },
  { CRT_384, 352, 272 },
  { CRT_384, 352, 272 },
  { CRT_384, 352, 272 },                                                                    // 768 wide
  { "\"720x576@50\" 13.5217 360 366 398 432 288 290 293 312 -HSync -VSync DoubleScan",    320, 240 },
};

static std::string format(const char * fmt, const char * a) { char t[128]; snprintf(t, sizeof(t), fmt, a); return t; }
static std::string format(const char * fmt, int a)          { char t[128]; snprintf(t, sizeof(t), fmt, a); return t; }

// Artwork built into the firmware by tools/make_assets.js (main/generated/assets.inc).
// Format of each image: "IMG2", uint16 width, uint16 height, then (count, value) byte pairs that
// expand to width*height RGBA2222 pixels.
struct Asset { const char * name; const uint8_t * data; unsigned size; };
#if __has_include("generated/assets.inc")
#include "generated/assets.inc"
#else
static const Asset ASSETS[] = { { "", nullptr, 0 } };  // built without artwork: text only
#endif

static Image loadImage(std::string const & name) {
  Image img;
  for (auto const & a : ASSETS) {
    if (!a.data || name != a.name || a.size < 8 || memcmp(a.data, "IMG2", 4) != 0) continue;
    uint16_t dim[2];
    memcpy(dim, a.data + 4, 4);
    size_t n = dim[0] * dim[1];
    if (!n || dim[0] > 320 || dim[1] > 100) break;
    // expanded in RAM: drawing may run while the flash cache is off
    uint8_t * p = (uint8_t *) malloc(n);
    if (!p) break;
    size_t o = 0;
    for (unsigned i = 8; i + 1 < a.size && o < n; i += 2)
      for (int k = 0; k < a.data[i] && o < n; ++k) p[o++] = a.data[i + 1];
    if (o != n) { free(p); break; }
    img.w = dim[0]; img.h = dim[1]; img.data = p;
    break;
  }
  return img;
}

void Ui::begin(fabgl::PS2Controller * p, VideoMode m, int centerX, int centerY) {
  ps2 = p;
  vga.begin();
  setMode(m, centerX, centerY);
}

void Ui::setMode(VideoMode m, int centerX, int centerY) {
  mode = m;
  // in the CRT modes the 320x240 layout moves inside a bigger area with center_x / center_y
  ox = (VIDEO[m].w - 320) / 2 + centerX * (VIDEO[m].w > 320);
  oy = (VIDEO[m].h - 240) / 2 + centerY * (VIDEO[m].h > 240);
  vga.setResolution(VIDEO[m].modeline, VIDEO[m].w, VIDEO[m].h);
  clear();
}

void Ui::clear() {
  fabgl::Canvas cv(&vga);
  cv.setBrushColor(BLACK);
  cv.fillRectangle(0, 0, cv.getWidth() - 1, cv.getHeight() - 1);
  cv.waitCompletion(false);
}

void Ui::loadImages(std::vector<Emulator> const & list) {
  if (!logo.data) {  // may be called first without emulators (video mode search)
    logo = loadImage("logo");
    for (int i = 0; i < LANG_COUNT; ++i) flags[i] = loadImage(std::string("flag_") + LANG_CODE[i]);
  }
  for (auto const & e : list) art.push_back(loadImage(e.key));
}

void Ui::text(int x, int y, std::string const & s, RGB888 color, bool small) {
  fabgl::Canvas cv(&vga);
  cv.selectFont(small ? &fabgl::FONT_6x10 : &fabgl::FONT_8x13);
  cv.setGlyphOptions(GlyphOptions().FillBackground(false));
  cv.setPenColor(color);
  cv.drawText(ox + x, oy + y, latin1(s).c_str());
  cv.waitCompletion(false);
}

void Ui::line(int x, int y, int chars, std::string const & s, RGB888 color, bool small) {
  std::string t = latin1(s);
  if ((int) t.size() > chars) t.resize(chars);
  int left = (chars - (int) t.size()) / 2;
  t = std::string(left, ' ') + t + std::string(chars - left - t.size(), ' ');
  fabgl::Canvas cv(&vga);
  cv.selectFont(small ? &fabgl::FONT_6x10 : &fabgl::FONT_8x13);
  cv.setGlyphOptions(GlyphOptions().FillBackground(true));
  cv.setBrushColor(BLACK);
  cv.setPenColor(color);
  cv.drawText(ox + x, oy + y, t.c_str());
  cv.waitCompletion(false);
}

void Ui::centered(int cx, int y, std::string const & s, RGB888 color, bool small) {
  text(cx - (int)latin1(s).size() * (small ? 6 : 8) / 2, y, s, color, small);
}

void Ui::box(int x, int y, int w, int h, RGB888 fill, RGB888 border, int thickness) {
  x += ox; y += oy;
  fabgl::Canvas cv(&vga);
  cv.setBrushColor(border);
  cv.fillRectangle(x, y, x + w - 1, y + h - 1);
  cv.setBrushColor(fill);
  cv.fillRectangle(x + thickness, y + thickness, x + w - 1 - thickness, y + h - 1 - thickness);
  cv.waitCompletion(false);
}

void Ui::image(int x, int y, Image const & img) {
  if (!img.data) return;
  fabgl::Canvas cv(&vga);
  fabgl::Bitmap bmp(img.w, img.h, img.data, fabgl::PixelFormat::RGBA2222);
  cv.drawBitmap(ox + x, oy + y, &bmp);
  cv.waitCompletion(false);
}

// dir: 0 left, 1 right, 2 up, 3 down
void Ui::triangle(int cx, int cy, int dir, RGB888 color) {
  for (int i = 0; i < 5; ++i) {
    int o = (dir == 0 || dir == 2) ? i - 2 : 2 - i;
    if (dir < 2) box(cx + o, cy - i, 1, 2 * i + 1, color, color, 0);
    else         box(cx - i, cy + o, 2 * i + 1, 1, color, color, 0);
  }
}

// loader version (version.txt), in the bottom right corner
void Ui::version() {
  std::string v = std::string("v") + esp_ota_get_app_description()->version;
  text(318 - v.size() * 6, 229, v, GREY, true);
}

void Ui::message(Str s) {
  clear();
  image((320 - logo.w) / 2, 14, logo);
  centered(160, 110, tr(s), WHITE, true);
  version();
}

void Ui::menu(std::vector<Emulator> const & list, std::vector<int> const & ver, int sel,
              std::string const & loaded, int seconds, bool full) {
  if (full) {
    clear();
    const RGB888 stripes[4] = { RED, YELLOW, GREEN, CYAN };
    for (int i = 0; i < 4; ++i) box(0, i * 2, 320, 2, stripes[i], stripes[i], 0);
    image((320 - logo.w) / 2, 14, logo);
    centered(160, 48, tr(S_SELECT), GREY);
    box(4, 151, 312, 34, BLACK, AMBER);
    std::string help = tr(S_HELP);
    int hx = 160 - ((int)latin1(help).size() * 6 + 28) / 2 + 28;
    triangle(hx - 22, 203, 0, WHITE); triangle(hx - 12, 203, 1, WHITE);
    // the two arrows of "version" go in the gap after the first word
    size_t gap = latin1(help).find("     ");
    text(hx, 198, help, GREY, true);
    triangle(hx + (gap + 1) * 6 + 2, 203, 2, WHITE); triangle(hx + (gap + 3) * 6 + 2, 203, 3, WHITE);
    centered(160, 209, format(tr(S_HELP2), VIDEO_INFO[mode].name), GREY, true);
    centered(160, 226, "www.retroespmachine.com", CYAN, true);
    version();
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
    if (cardKey[i] == n * 2 + on) continue;
    cardKey[i] = n * 2 + on;
    Emulator const & e = list[n];
    box(x, 66, 100, 80, on ? DARK : BLACK, on ? CYAN : RGB888(85, 85, 85), on ? 3 : 1);
    if (art[n].data) image(x + (100 - art[n].w) / 2, 72 + (32 - art[n].h) / 2, art[n]);
    else centered(x + 50, 82, e.title.substr(0, 11), WHITE);
    centered(x + 50, 112, e.system, on ? WHITE : GREY, true);
    int nv = e.versions.size();
    centered(x + 50, 128, format(tr(nv == 1 ? S_VERSIONS_ONE : S_VERSIONS_MANY), nv), on ? CYAN : GREY, true);
  }
  triangle(1, 106, 0, first > 0 ? WHITE : BLACK);
  triangle(318, 106, 1, first + shown < count ? WHITE : BLACK);

  // version box: its lines are written over the old ones
  Emulator const & e = list[sel];
  Version const & v = e.versions[ver[sel]];
  std::vector<int> visible = visibleVersions(e, filter, loaded, pinned);
  RGB888 arrows = visible.size() > 1 ? AMBER : BLACK;
  triangle(14, 162, 2, arrows); triangle(14, 174, 3, arrows);
  line(24, 155, 34, std::string(tr(S_VERSION)) + ": " + v.shown().substr(0, 24), WHITE, false);
  char pos[40];
  int at = std::find(visible.begin(), visible.end(), ver[sel]) - visible.begin();
  if (visible.size() < e.versions.size())
    snprintf(pos, sizeof(pos), "%d/%d (%d)", at + 1, (int)visible.size(), (int)e.versions.size());
  else
    snprintf(pos, sizeof(pos), "%d/%d", at + 1, (int)visible.size());
  // second line in pieces of different colours: position, kind, loaded, fingerprint
  struct Piece { std::string text; RGB888 color; };
  std::vector<Piece> pieces;
  pieces.push_back({ pos, GREY });
  bool ok = isCompatible(v);
  pieces.push_back({ tr(!ok ? S_INCOMPATIBLE : (Str)(S_STAGE_ALPHA + v.stage)), ok ? GREY : RED });
  if (v.id == loaded) pieces.push_back({ tr(S_LOADED), GREEN });
  if (verify) {
    static const RGB888 CHECK_COLOR[] = { AMBER, GREY, WHITE, CYAN, RED };
    pieces.push_back({ tr((Str)(S_FP_PENDING + v.check)), CHECK_COLOR[(int)v.check] });
  }
  const int CHARS = 48;  // small font, inside the box
  int length = 0;
  for (size_t i = 0; i < pieces.size(); ++i) length += latin1(pieces[i].text).size() + (i ? 5 : 0);
  if (length > CHARS) length = CHARS;
  int x = 16, left = (CHARS - length) / 2;
  line(x, 171, left, "", GREY, true);
  x += left * 6;
  for (size_t i = 0; i < pieces.size(); ++i) {
    if (i) {
      if (x + 30 > 16 + CHARS * 6) break;
      line(x, 171, 5, "-", GREY, true);
      x += 30;
    }
    int n = std::min<int>(latin1(pieces[i].text).size(), (16 + CHARS * 6 - x) / 6);
    if (n <= 0) break;
    line(x, 171, n, pieces[i].text, pieces[i].color, true);
    x += n * 6;
  }
  if (x < 16 + CHARS * 6) line(x, 171, (16 + CHARS * 6 - x) / 6, "", GREY, true);

  if (seconds > 0) this->countdown(seconds);
  else line(0, 188, 53, filter == FILTER_ALL ? std::string() :
                       format(tr(S_FILTER_ON), tr((Str)(S_STAGE_ALPHA + STAGE_STABLE + FILTER_STABLE - filter))), AMBER, true);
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

void Ui::countdown(int seconds) {
  line(0, 188, 53, format(tr(S_AUTOBOOT), seconds), YELLOW, true);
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
  int64_t start = esp_timer_get_time();
  for (;;) {
    demo->frame((esp_timer_get_time() - start) / 1000);
    // straight into the frame buffer: chunky pixels doubled, logo on top at full resolution
    for (int y = 0; y < 240; ++y) {
      uint8_t * row = vga.getScanline(oy + y);
      const uint8_t * src = demo->px + (y >> 1) * Demo::W;
      for (int x = 0; x < 320; ++x) row[(ox + x) ^ 2] = lut[src[x >> 1]];
      if (logo.data && y >= 6 && y < 6 + logo.h) {
        const uint8_t * l = logo.data + (y - 6) * logo.w;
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
  clear();
}

void Ui::help() {
  clear();
  centered(160, 10, tr(S_KEYS), AMBER);
  static const char * const KEY[] = { "", "", "PgUp PgDn", "Home End", "ENTER", "DEL", "F", "Ctrl+Alt+Del", "V", "O", "C" };
  for (int i = 0; i < 11; ++i) {
    int y = 30 + i * 16;
    if (i < 2) {
      triangle(20, y + 5, i == 0 ? 0 : 2, CYAN);
      triangle(32, y + 5, i == 0 ? 1 : 3, CYAN);
    } else text(16, y, KEY[i], CYAN, true);
    text(96, y, tr((Str)(S_H_EMULATOR + i)), WHITE, true);
  }
  centered(160, 210, tr(S_H_CLOSE), GREY, true);
  version();
}

void Ui::panel() {
  box(20, 70, 280, 110, BLACK, CYAN, 2);
}

void Ui::fitted(int y, std::string const & s, RGB888 color) {
  centered(160, y, s, color, latin1(s).size() > 33);
}

void Ui::step(Str s) {
  panel();
  fitted(92, tr(s), WHITE);
}

void Ui::notice(Str s) {
  panel();
  fitted(118, tr(s), AMBER);
  vTaskDelay(pdMS_TO_TICKS(2500));
}

void Ui::progress(int percent) {
  box(40, 122, 240, 18, BLACK, WHITE);
  if (percent > 0) box(42, 124, 236 * percent / 100, 14, GREEN, GREEN, 0);
  box(120, 148, 80, 14, BLACK, BLACK, 0);
  centered(160, 148, format("%d%%", percent), WHITE);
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
  centered(160, 96, format(tr(S_COPY_Q), from.substr(0, 18).c_str()), WHITE, true);
  return yesNo();
}

bool Ui::confirm(Str question) {
  panel();
  fitted(96, tr(question), WHITE);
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

void Ui::checkbox(int x, int y, bool on) {
  box(x, y, 10, 10, BLACK, WHITE);
  if (on) box(x + 2, y + 2, 6, 6, GREEN, GREEN, 0);
}

void Ui::options(Lang & language, bool & verifyOn, bool & syncOn, bool & logOn) {
  int sel = 0;
  const int ROWS = 4;
  for (;;) {
    lang = language;  // the screen itself follows the language being chosen
    clear();
    centered(160, 14, tr(S_OPTIONS), AMBER);
    bool * value[ROWS] = { nullptr, &verifyOn, &syncOn, &logOn };
    for (int i = 0; i < ROWS; ++i) {
      int y = 52 + i * 26;
      if (i == sel) box(12, y - 6, 296, 22, DARK, CYAN);
      if (i == 0) {
        image(24, y - 3, flags[language]);
        text(56, y + 1, tr(S_OPT_LANGUAGE), WHITE, true);
        std::string name = std::string("< ") + LANG_NAME[language] + " >";
        text(300 - (int)latin1(name).size() * 6, y + 1, name, CYAN, true);
      } else {
        checkbox(26, y, *value[i]);
        text(44, y + 1, tr((Str)(S_OPT_VERIFY + i - 1)), *value[i] ? WHITE : GREY, true);
      }
    }
    centered(160, 200, tr(S_OPT_HELP), GREY, true);
    version();
    bool down = false;
    auto k = ps2->keyboard()->getNextVirtualKey(&down, -1);
    if (!down) continue;
    bool change = k == fabgl::VK_SPACE || k == fabgl::VK_RETURN || k == fabgl::VK_KP_ENTER;
    if (k == fabgl::VK_UP) sel = (sel + ROWS - 1) % ROWS;
    else if (k == fabgl::VK_DOWN) sel = (sel + 1) % ROWS;
    else if (sel == 0 && (change || k == fabgl::VK_RIGHT)) language = (Lang)((language + 1) % LANG_COUNT);
    else if (sel == 0 && k == fabgl::VK_LEFT) language = (Lang)((language + LANG_COUNT - 1) % LANG_COUNT);
    else if (sel > 0 && change) *value[sel] = !*value[sel];
    else if (k == fabgl::VK_ESCAPE || k == fabgl::VK_o || k == fabgl::VK_O) return;
  }
}

int Ui::chooseVideo() {
  int sel = mode;
  for (;;) {
    clear();
    centered(160, 14, tr(S_VIDEO_TITLE), AMBER);
    // 2+E is the same mode as 1+E: shown on that line
    for (int i = 0, row = 0; i < VIDEO_COUNT; ++i) {
      if (i == V_CRT384_2E) continue;
      int y = 36 + row++ * 15;
      bool on = i == sel || (i == V_CRT384 && sel == V_CRT384_2E);
      bool current = i == mode || (i == V_CRT384 && mode == V_CRT384_2E);
      if (on) box(24, y - 2, 272, 14, DARK, CYAN);
      text(36, y, i == V_CRT384 ? "1+E 2+E" : VIDEO_INFO[i].keys, on ? CYAN : GREY, true);
      text(96, y, VIDEO_INFO[i].name, current ? GREEN : WHITE, true);
    }
    // checkbox: write the mode into the emulator settings before booting
    checkbox(30, 178, videoSync);
    text(48, 179, tr(S_VIDEO_SYNC), videoSync ? WHITE : GREY, true);
    centered(160, 198, tr(S_VIDEO_HELP), GREY, true);
    centered(160, 212, tr(S_VIDEO_BOOTKEYS), GREY, true);
    version();
    bool down = false;
    auto k = ps2->keyboard()->getNextVirtualKey(&down, -1);
    if (!down) continue;
    if (sel == V_CRT384_2E) sel = V_CRT384;
    if (k == fabgl::VK_UP) sel = (sel + VIDEO_COUNT - 1) % VIDEO_COUNT;
    else if (k == fabgl::VK_DOWN) sel = (sel + 1) % VIDEO_COUNT;
    if (sel == V_CRT384_2E) sel = k == fabgl::VK_UP ? V_CRT384 : V_CRT768;
    else if (k == fabgl::VK_RETURN || k == fabgl::VK_KP_ENTER) return sel;
    else if (k == fabgl::VK_ESCAPE) return -1;
    else if (k == fabgl::VK_a || k == fabgl::VK_A || k == fabgl::VK_SPACE) videoSync = !videoSync;
  }
}

void Ui::error(Failure const & f) {
  panel();
  fitted(92, tr(f.message), RED);
  // the end of long paths is the useful part
  std::string d = f.detail.size() > 44 ? "..." + f.detail.substr(f.detail.size() - 41) : f.detail;
  centered(160, 118, d, WHITE, true);
  centered(160, 150, tr(S_PRESS_KEY), GREY);
}
