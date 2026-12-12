#include "screen.h"

#include <algorithm>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <vector>

#include "driver/gpio.h"
#include "esp_ota_ops.h"

#include "capture.h"
#include "input.h"
#include "layout.h"
#include "stats.h"

// UTF-8 to Latin-1 (the fonts used are codepage 1252)
// RGB888 of the 64 colours: each part 0, 85, 170 or 255
#define C(r, g, b) RGB888(r, g, b)
const Theme THEMES[THEME_COUNT] = {
  // name, bg, text, sub, sel, selText, selLine, accent, hi, line, bar, barLine, panel, stripes
  { S_THEME_GRAFITO,
    C(0, 0, 0),
    C(255, 255, 255),
    C(170, 170, 170),
    C(0, 85, 170),
    C(255, 255, 255),
    C(0, 255, 255),
    C(0, 255, 255),
    C(255, 170, 0),
    C(85, 85, 85),
    C(0, 0, 0),
    C(85, 85, 85),
    C(0, 0, 0),
    {},
    0,
    false,
    false },
  { S_THEME_NOCHE,
    C(0, 0, 85),
    C(255, 255, 255),
    C(170, 170, 255),
    C(85, 0, 170),
    C(255, 255, 255),
    C(255, 85, 255),
    C(255, 85, 255),
    C(255, 255, 0),
    C(85, 85, 170),
    C(0, 0, 0),
    C(85, 85, 255),
    C(0, 0, 0),
    {},
    0,
    false,
    false },
  { S_THEME_GRISES,
    C(0, 0, 0),
    C(255, 255, 255),
    C(170, 170, 170),
    C(85, 85, 85),
    C(255, 255, 255),
    C(255, 255, 255),
    C(255, 255, 255),
    C(255, 255, 255),
    C(85, 85, 85),
    C(0, 0, 0),
    C(170, 170, 170),
    C(0, 0, 0),
    {},
    0,
    false,
    true },
  { S_THEME_SPECTRUM,
    C(0, 0, 0),
    C(255, 255, 255),
    C(170, 170, 170),
    C(0, 0, 170),
    C(255, 255, 255),
    C(255, 255, 255),
    C(0, 255, 255),
    C(255, 255, 0),
    C(0, 0, 255),
    C(0, 0, 0),
    C(0, 0, 170),
    C(0, 0, 0),
    { C(255, 0, 0), C(255, 255, 0), C(0, 255, 0), C(0, 255, 255) },
    4,
    true,
    false },
  { S_THEME_AMSTRAD,
    C(0, 0, 170),
    C(255, 255, 0),
    C(255, 255, 170),
    C(0, 0, 85),
    C(255, 255, 0),
    C(255, 255, 0),
    C(255, 255, 0),
    C(255, 170, 0),
    C(85, 85, 255),
    C(0, 0, 85),
    C(0, 0, 85),
    C(0, 0, 85),
    { C(255, 0, 0), C(0, 255, 0), C(0, 85, 255) },
    3,
    false,
    false },
  { S_THEME_MSX,
    C(85, 85, 255),
    C(255, 255, 255),
    C(255, 255, 255),
    C(0, 0, 170),
    C(255, 255, 255),
    C(255, 255, 255),
    C(85, 255, 255),
    C(255, 255, 85),
    C(170, 170, 255),
    C(0, 0, 170),
    C(0, 0, 170),
    C(0, 0, 170),
    {},
    0,
    false,
    false },
};
#undef C
const Theme * theme = &THEMES[THEME_GRAFITO];

void setTheme(int id) { theme = &THEMES[id >= 0 && id < THEME_COUNT ? id : THEME_GRAFITO]; }

// A colour as the theme draws it: in grey themes, its light as one of the four greys
RGB888 ink(RGB888 c) {
  if (!theme->grey) return c;
  int l = (c.R * 30 + c.G * 59 + c.B * 11) / 100;
  uint8_t v = (uint8_t)((l + 42) / 85 * 85);
  return RGB888(v, v, v);
}

std::string latin1(std::string const & s) {
  std::string out;
  for (size_t i = 0; i < s.size(); ++i) {
    uint8_t c = s[i];
    if (c < 0x80)
      out += (char)c;
    else if ((c == 0xC2 || c == 0xC3) && i + 1 < s.size())
      out += (char)(((c & 3) << 6) | (s[++i] & 0x3F));
    else {
      out += '?';
      while (i + 1 < s.size() && (s[i + 1] & 0xC0) == 0x80) ++i;
    }
  }
  return out;
}

std::string utf8(std::string const & s) {
  std::string out;
  for (unsigned char c : s) {
    if (c < 0x80)
      out += (char)c;
    else {
      out += (char)(0xC0 | c >> 6);
      out += (char)(0x80 | (c & 0x3F));
    }
  }
  return out;
}

std::string format(const char * fmt, const char * a) {
  char t[128];
  snprintf(t, sizeof(t), fmt, a);
  return t;
}
std::string format(const char * fmt, int a) {
  char t[128];
  snprintf(t, sizeof(t), fmt, a);
  return t;
}

// Artwork built into the firmware by tools/make_assets.js (main/generated/assets.inc).
// Format of each image: "IMG2", uint16 width, uint16 height, then (count, value) byte pairs that
// expand to width*height RGBA2222 pixels.
struct Asset {
  const char * name;
  const uint8_t * data;
  unsigned size;
};
#if __has_include("generated/assets.inc")
#include "generated/assets.inc"
#else
static const Asset ASSETS[] = { { "", nullptr, 0 } };  // built without artwork: text only
#endif

Image loadImage(std::string const & name) {
  Image img;
  for (auto const & a : ASSETS) {
    if (!a.data || name != a.name || a.size < 8 || memcmp(a.data, "IMG2", 4) != 0) continue;
    uint16_t dim[2];
    memcpy(dim, a.data + 4, 4);
    if (!dim[0] || !dim[1] || dim[0] > 320 || dim[1] > 100) break;
    img.w = dim[0];
    img.h = dim[1];
    img.data = a.data;
    img.size = a.size;
    break;
  }
  return img;
}

// Reads the (count, value) pairs of an image one pixel at a time
struct Pixels {
  Image const & img;
  unsigned at = 8;
  int left = 0;
  uint8_t value = 0;
  explicit Pixels(Image const & i) : img(i) {}
  bool next(uint8_t & v) {
    while (!left) {
      if (at + 1 >= img.size) return false;
      left = img.data[at];
      value = img.data[at + 1];
      at += 2;
    }
    --left;
    v = value;
    return true;
  }
};

bool expandImage(Image const & img, uint8_t * out) {
  Pixels p(img);
  for (int i = 0; i < img.w * img.h; ++i)
    if (!p.next(out[i])) return false;
  return true;
}

static fabgl::VGAController * running = nullptr;
static bool compositeSync = false;

void videoCompositeSync(bool on) { compositeSync = on; }  // the picture on the VGA port, for videoStop()

// The DMA of the picture keeps reading its buffers until the chip is reset: across a restart they
// are memory the next app reuses, shown as noise. Stopped first, and the colour and sync pins
// (those of vga.begin()) driven low: a black screen until the next app starts its picture.
void videoStop() {
  if (!running) return;
  captureEnd();  // it draws on the picture: a restart in the middle of a screenshot stopped the loader
  running->end();
  running = nullptr;
  for (gpio_num_t pin :
       { GPIO_NUM_22, GPIO_NUM_21, GPIO_NUM_19, GPIO_NUM_18, GPIO_NUM_5, GPIO_NUM_4, GPIO_NUM_23, GPIO_NUM_15 }) {
    gpio_reset_pin(pin);
    gpio_set_direction(pin, GPIO_MODE_OUTPUT);
    gpio_set_level(pin, 0);
  }
}

void Screen::begin(fabgl::PS2Controller * p, VideoMode m, int centerX, int centerY) {
  ps2 = p;
  // the screens wait for each drawing to finish, so a few queued primitives are enough (FabGL
  // reserves 1024 by default, some KB of RAM)
  fabgl::BitmappedDisplayController::queueSize = 64;
  vga.begin();
  running = &vga;
  captureBegin(&vga);  // Print Screen saves the picture (capture.h)
  setMode(m, centerX, centerY);
}

void Screen::setMode(VideoMode m, int centerX, int centerY) {
  mode = m;
  fabgl::VGABaseController::compositeSync = compositeSync && isCrtMode(m);  // patches/fabgl-composite-sync.patch
  int col, row;
  place(centerX, centerY, col, row);
  fabgl::VGABaseController::viewPortCol = col;  // patches/fabgl-viewport-position.patch
  fabgl::VGABaseController::viewPortRow = row;
  vga.setResolution(VIDEO_SIGNAL[m].modeline, VIDEO_SIGNAL[m].w, VIDEO_SIGNAL[m].h);
  clear();
}

// In the CRT modes center_x / center_y move the 320x240 layout over the 384x288 points of the signal.
// The frame buffer is not bigger for that (it was 352x272, 18 KB more): it is the view port of FabGL
// that moves, to any row and in steps of 4 columns, and the layout the 0 to 3 columns left inside it.
void Screen::place(int centerX, int centerY, int & col, int & row) {
  ox = oy = 0;
  col = row = -1;  // the other modes: in the middle
  captureColumns(0, 0);
  if (!isCrtMode(mode)) return;
  int left = (CRT_WIDTH - 320) / 2 + centerX, top = (CRT_HEIGHT - 240) / 2 + centerY;
  col = left & ~3;
  ox = left - col;
  row = top;
  captureColumns(ox, 320);  // a screenshot is the layout, without those columns
}

void Screen::setOrigin(int centerX, int centerY) {
  int col, row;
  place(centerX, centerY, col, row);
  if (col >= 0) vga.moveViewPort(col, row);
}

void Screen::clear() {
  statsFramed = false;
  fabgl::Canvas cv(&vga);
  cv.setBrushColor(ink(BLACK));
  cv.fillRectangle(0, 0, cv.getWidth() - 1, cv.getHeight() - 1);
  cv.waitCompletion(false);
}

// The arrows in the names of buttons (PAD_ARROW_*, bytes 1 to 4): the fonts have none, a small
// triangle in their cell. t: in the codepage of the fonts
void Screen::arrows(int x, int y, std::string const & t, RGB888 color, bool small) {
  int w = small ? 6 : 8, h = small ? 10 : 13;
  for (size_t i = 0; i < t.size(); ++i) {
    int dir = (unsigned char)t[i];
    if (dir < 1 || dir > 4) continue;
    int cx = x + (int)i * w + w / 2 - 1, cy = y + h / 2 - 1;
    for (int k = 0; k < 3; ++k) {
      if (dir == 1) box(cx - k, cy - 1 + k, 2 * k + 1, 1, color, color, 0);  // up
      if (dir == 2) box(cx - k, cy + 1 - k, 2 * k + 1, 1, color, color, 0);  // down
      if (dir == 3) box(cx - 1 + k, cy - k, 1, 2 * k + 1, color, color, 0);  // left
      if (dir == 4) box(cx + 1 - k, cy - k, 1, 2 * k + 1, color, color, 0);  // right
    }
  }
}

void Screen::text(int x, int y, std::string const & s, RGB888 color, bool small) {
  std::string t = latin1(s);
  bool marks = false;
  for (char & c : t)
    if (c >= 1 && c <= 4) marks = true;
  std::string shown = t;
  if (marks)
    for (char & c : shown)
      if (c >= 1 && c <= 4) c = ' ';
  fabgl::Canvas cv(&vga);
  cv.selectFont(small ? &fabgl::FONT_6x10 : &fabgl::FONT_8x13);
  cv.setGlyphOptions(GlyphOptions().FillBackground(false));
  cv.setPenColor(ink(color));
  cv.drawText(ox + x, oy + y, shown.c_str());
  cv.waitCompletion(false);
  if (marks) arrows(x, y, t, color, small);
}

static uint8_t rawPixel(fabgl::VGAController & vga, RGB888 c) {
  c = ink(c);
  return vga.createRawPixel(RGB222(c.R >> 6, c.G >> 6, c.B >> 6));
}

void Screen::strip(int x, int y, int w, std::string const & utf8, int shift, RGB888 color, RGB888 background) {
  fabgl::FontInfo const & font = fabgl::FONT_6x10;  // one byte a row, glyphs in character order
  std::string s = latin1(utf8);
  int period = s.size() * font.width;
  if (!period) return;
  uint8_t fg = rawPixel(vga, color), bg = rawPixel(vga, background);
  for (int row = 0; row < font.height; ++row) {
    uint8_t * line = vga.getScanline(oy + y + row);
    for (int i = 0; i < w; ++i) {
      int p = ((shift + i) % period + period) % period;
      uint8_t bits = font.data[(uint8_t)s[p / font.width] * font.height + row];
      line[(ox + x + i) ^ 2] = bits & (0x80 >> (p % font.width)) ? fg : bg;  // pixels go in pairs swapped
    }
  }
}

void Screen::line(int x, int y, int chars, std::string const & s, RGB888 color, bool small) {
  std::string t = latin1(s);
  if ((int)t.size() > chars) t.resize(chars);
  int left = (chars - (int)t.size()) / 2;
  t = std::string(left, ' ') + t + std::string(chars - left - t.size(), ' ');
  std::string marked = t;
  for (char & c : t)
    if (c >= 1 && c <= 4) c = ' ';
  fabgl::Canvas cv(&vga);
  cv.selectFont(small ? &fabgl::FONT_6x10 : &fabgl::FONT_8x13);
  cv.setGlyphOptions(GlyphOptions().FillBackground(true));
  cv.setBrushColor(ink(BLACK));
  cv.setPenColor(ink(color));
  cv.drawText(ox + x, oy + y, t.c_str());
  cv.waitCompletion(false);
  if (marked != t) arrows(x, y, marked, color, small);
}

void Screen::centered(int cx, int y, std::string const & s, RGB888 color, bool small) {
  text(cx - (int)latin1(s).size() * (small ? 6 : 8) / 2, y, s, color, small);
}

void Screen::box(int x, int y, int w, int h, RGB888 fill, RGB888 border, int thickness) {
  x += ox;
  y += oy;
  fabgl::Canvas cv(&vga);
  cv.setBrushColor(ink(border));
  cv.fillRectangle(x, y, x + w - 1, y + h - 1);
  cv.setBrushColor(ink(fill));
  cv.fillRectangle(x + thickness, y + thickness, x + w - 1 - thickness, y + h - 1 - thickness);
  cv.waitCompletion(false);
}

void Screen::image(int x, int y, Image const & img, bool opaque, int scale) {
  if (!img.data) return;
  fabgl::Canvas cv(&vga);
  cv.waitCompletion(false);  // nothing queued: the pixels go straight into the frame buffer
  uint8_t raw[64];           // RGB222 -> signal byte
  for (int i = 0; i < 64; ++i) raw[i] = rawPixel(vga, RGB888((i & 3) * 85, (i >> 2 & 3) * 85, (i >> 4 & 3) * 85));
  Pixels p(img);
  for (int row = 0; row < img.h; ++row) {
    for (int col = 0; col < img.w; ++col) {
      uint8_t v;
      if (!p.next(v)) return;
      if (!(v >> 6) && !opaque) continue;  // alpha 0: transparent
      uint8_t px = v >> 6 ? raw[v & 63] : raw[0];
      for (int dy = 0; dy < scale; ++dy) {
        uint8_t * line = (uint8_t *)vga.getScanline(oy + y + row * scale + dy);
        for (int dx = 0; dx < scale; ++dx) line[(ox + x + col * scale + dx) ^ 2] = px;
      }
    }
  }
}

// dir: 0 left, 1 right, 2 up, 3 down
void Screen::triangle(int cx, int cy, int dir, RGB888 color) {
  for (int i = 0; i < 5; ++i) {
    int o = (dir == 0 || dir == 2) ? i - 2 : 2 - i;
    if (dir < 2)
      box(cx + o, cy - i, 1, 2 * i + 1, color, color, 0);
    else
      box(cx - i, cy + o, 2 * i + 1, 1, color, color, 0);
  }
}

// loader version (version.txt), in the bottom right corner
void Screen::version() {
  std::string v = std::string("v") + esp_ota_get_app_description()->version;
  text(318 - v.size() * 6, 229, v, GREY, true);
}

void Screen::header(std::string const & right, RGB888 color) {
  box(0, 0, 320, 22, theme->bar, theme->bar, 0);
  box(0, 22, 320, 1, theme->barLine, theme->barLine, 0);
  // a cartridge: the label in the colour of the bar, the pins below
  RGB888 c = theme->accent;
  box(6, 4, 14, 11, c, c, 0);
  box(8, 6, 10, 5, theme->bar, theme->bar, 0);
  box(9, 15, 8, 3, c, c, 0);
  for (int i = 0; i < 4; ++i) box(10 + i * 2, 16, 1, 2, theme->bar, theme->bar, 0);
  text(26, 5, "EMU", c);
  text(54, 5, "LOADER", theme->text);
  text(106, 7, "ESP32", theme->sub, true);
  // at the right, up to 29 small characters; the stripes of the theme where they leave room
  std::string r = latin1(right);
  if (r.size() > 29) r = r.substr(0, 28) + "~";
  int rx = 314 - (int)r.size() * 6;
  if (rx >= 190)
    for (int i = 0; i < theme->stripeCount; ++i)
      for (int j = 0; j < 16; ++j)
        box(142 + i * 7 + (theme->diagonal ? 15 - j : 0), 3 + j, 5, 1, theme->stripes[i], theme->stripes[i], 0);
  if (!r.empty()) {
    fabgl::Canvas cv(&vga);
    cv.selectFont(&fabgl::FONT_6x10);
    cv.setGlyphOptions(GlyphOptions().FillBackground(false));
    cv.setPenColor(ink(color));
    cv.drawText(ox + rx, oy + 7, r.c_str());  // already in the codepage of the fonts
    cv.waitCompletion(false);
  }
}

std::vector<uint8_t> Screen::bigLogo(int & w, int & h) {
  w = 222;
  h = 28;
  std::vector<uint8_t> px(w * h, 0);
  auto code = [](RGB888 c) {
    c = ink(c);
    return (uint8_t)(0xC0 | c.R >> 6 | (c.G >> 6) << 2 | (c.B >> 6) << 4);
  };
  auto fill = [&](int x, int y, int fw, int fh, uint8_t v) {
    for (int j = y; j < y + fh && j < h; ++j)
      for (int i = x; i < x + fw && i < w; ++i) px[j * w + i] = v;
  };
  // text of a font, `scale` pixels a dot
  auto write = [&](int x, int y, const char * s, fabgl::FontInfo const & f, int scale, uint8_t v) {
    for (int n = 0; s[n]; ++n)
      for (int r = 0; r < f.height; ++r) {
        uint8_t bits = f.data[(uint8_t)s[n] * f.height + r];
        for (int c = 0; c < f.width; ++c)
          if (bits & (0x80 >> c)) fill(x + (n * f.width + c) * scale, y + r * scale, scale, scale, v);
      }
  };
  uint8_t accent = code(theme->accent);
  // the cartridge: body with its label cut out, and the pins under it
  fill(0, 0, 26, 20, accent);
  fill(4, 4, 18, 9, 0);
  fill(4, 20, 18, 7, accent);
  for (int i = 0; i < 4; ++i) fill(6 + i * 4, 23, 2, 4, 0);
  write(32, 1, "EMU", fabgl::FONT_8x13, 2, accent);
  write(90, 1, "LOADER", fabgl::FONT_8x13, 2, code(theme->text));
  write(192, 15, "ESP32", fabgl::FONT_6x10, 1, code(theme->sub));
  return px;
}

void Screen::pixels(int x, int y, int w, int h, const uint8_t * px, bool opaque) {
  fabgl::Canvas cv(&vga);
  cv.waitCompletion(false);  // nothing queued: the pixels go straight into the frame buffer
  uint8_t raw[64];
  for (int i = 0; i < 64; ++i) raw[i] = vga.createRawPixel(RGB222(i & 3, i >> 2 & 3, i >> 4 & 3));
  RGB888 b = ink(BLACK);
  uint8_t back = vga.createRawPixel(RGB222(b.R >> 6, b.G >> 6, b.B >> 6));
  for (int row = 0; row < h; ++row) {
    uint8_t * line = (uint8_t *)vga.getScanline(oy + y + row);
    for (int col = 0; col < w; ++col) {
      uint8_t v = px[row * w + col];
      if (v >> 6)
        line[(ox + x + col) ^ 2] = raw[v & 63];
      else if (opaque)
        line[(ox + x + col) ^ 2] = back;
    }
  }
}

void Screen::panel() { box(20, 70, 280, 110, PANEL, SELLINE, 2); }

void Screen::fitted(int y, std::string const & s, RGB888 color) { centered(160, y, s, color, latin1(s).size() > 33); }

void Screen::checkbox(int x, int y, bool on, bool usable) {
  box(x, y, 10, 10, BLACK, usable ? WHITE : GREY);
  if (on) box(x + 2, y + 2, 6, 6, GREEN, GREEN, 0);
}

bool Screen::followKeys() {
  if (inputPadLast() == pad && (!pad || inputPadKind() == padKind)) return false;
  pad = inputPadLast();
  padKind = inputPadKind();
  return true;
}

std::string Screen::keys(const char * text) {
  return keyNames(text, membrane, pad ? (padKind ? padKind : PADKIND_DB9) : PADKIND_NONE, keysOn);
}

const char * Screen::tr(Str s) { return keyed(STRINGS[s][lang]); }

// A text with the key names of the membrane or of a joystick. Most have none and are returned as
// they are; the others are made when asked for and kept in a few slots, the oldest one reused: enough
// for the texts a screen puts together at a time, without a table of every string (some KB with the
// membrane, where the WiFi mode needs them for HTTPS).
const char * Screen::keyed(const char * text) {
  if (!membrane && !pad) return text;
  std::string named = keys(text);
  if (named == text) return text;
  static const int SLOTS = 16;
  static std::string * slot = new std::string[SLOTS];
  static int next = 0;
  std::string & s = slot[next];
  next = (next + 1) % SLOTS;
  s.swap(named);
  return s.c_str();
}

int Screen::wrapped(int y, std::string const & s, RGB888 color, int lines, int chars) {
  // pieces end after a space, '/', '.', '_' or '-'; a line takes whole pieces while they fit
  std::string rest = s;
  int used = 0;
  while (!rest.empty() && used < lines) {
    std::string l = latin1(rest);
    size_t take = l.size();
    if (take > (size_t)chars) {
      take = 0;
      for (size_t i = 0; i < (size_t)chars; ++i)
        if (strchr(" /._-", l[i])) take = i + 1;
      if (!take) take = chars;
      if (used == lines - 1) take = chars;  // the last line: as much as fits
    }
    // back from Latin-1 positions to UTF-8 ones
    size_t at = 0;
    for (size_t k = 0; k < take && at < rest.size(); ++k) do
        ++at;
      while (at < rest.size() && (rest[at] & 0xC0) == 0x80);
    std::string piece = rest.substr(0, at);
    rest = rest.substr(at);
    if (used == lines - 1 && !rest.empty())  // does not fit: the end is cut
      piece = piece.substr(0, piece.size() - std::min<size_t>(piece.size(), 3)) + "...";
    while (!piece.empty() && piece.back() == ' ') piece.pop_back();
    centered(160, y + used * 10, piece, color, true);
    ++used;
  }
  return used;
}

void Screen::bar(int x, int y, int w, int h, int percent, int & drawn) {
  if (percent < 0) percent = 0;
  if (percent > 100) percent = 100;
  if (drawn < 0) {
    box(x, y, w, h, PANEL, DIM);
    drawn = 0;
  }
  // in the colours of the theme: its keys over its panels
  int inner = w - 4, fill = inner * percent / 100;
  if (fill > drawn)
    box(x + 2 + drawn, y + 2, fill - drawn, h - 4, CYAN, CYAN, 0);
  else if (fill < drawn)
    box(x + 2 + fill, y + 2, drawn - fill, h - 4, PANEL, PANEL, 0);
  drawn = fill;
}

// 7x9 joystick: knob, stick and base
void Screen::padMark(int x, int y) {
  box(x + 2, y, 3, 2, CYAN, CYAN, 0);
  box(x + 3, y + 2, 1, 4, GREY, GREY, 0);
  box(x, y + 6, 7, 3, CYAN, CYAN, 0);
  box(x + 5, y + 5, 1, 1, RED, RED, 0);  // fire button
}

// 7x9 mouse: its body, the line between the buttons and the wheel; blue as a Bluetooth keyboard, cyan
// as a PS/2 one
void Screen::mouseMark(int x, int y, bool bluetooth) {
  const RGB888 BLUE_MARK(85, 170, 255);
  RGB888 frame = bluetooth ? BLUE_MARK : CYAN;
  box(x, y, 7, 9, BLACK, frame);
  for (int c : { 0, 6 })
    for (int r : { 0, 8 }) box(x + c, y + r, 1, 1, BLACK, BLACK, 0);  // round corners
  box(x + 3, y + 1, 1, 3, frame, frame, 0);                           // between the buttons
  box(x + 1, y + 4, 5, 1, frame, frame, 0);
  box(x + 3, y + 2, 1, 1, WHITE, WHITE, 0);  // the wheel
}

// 10x7 Mega Drive pad: its rounded body, the D-pad at the left and three buttons at the right
void Screen::megaDriveMark(int x, int y) {
  box(x, y, 10, 7, BLACK, CYAN);
  for (int c : { 0, 9 })
    for (int r : { 0, 6 }) box(x + c, y + r, 1, 1, BLACK, BLACK, 0);
  box(x + 2, y + 3, 3, 1, WHITE, WHITE, 0);
  box(x + 3, y + 2, 1, 3, WHITE, WHITE, 0);
  for (int b = 0; b < 3; ++b) box(x + 5 + b, y + 4 - (b == 1), 1, 1, RED, RED, 0);
}

// 10x7 Bluetooth pad: a body with two grips, the D-pad and the buttons, blue as the other Bluetooth marks
void Screen::btPadMark(int x, int y) {
  const RGB888 BLUE_MARK(85, 170, 255);
  box(x, y, 10, 5, BLACK, BLUE_MARK);
  box(x, y + 5, 3, 2, BLUE_MARK, BLUE_MARK, 0);
  box(x + 7, y + 5, 3, 2, BLUE_MARK, BLUE_MARK, 0);
  box(x + 2, y + 2, 2, 1, WHITE, WHITE, 0);
  box(x + 6, y + 1, 1, 1, WHITE, WHITE, 0);
  box(x + 7, y + 2, 1, 1, WHITE, WHITE, 0);
}

// 12x7 keyboard: frame, two rows of keys and the space bar. The membrane of the ZX Spectrum: grey
// frame, white keys and the rainbow at the corner; a Bluetooth one: blue frame, white keys
void Screen::keyboardMark(int x, int y, KeyboardKind kind) {
  const RGB888 BLUE_MARK(85, 170, 255);
  RGB888 frame = kind == KB_MEMBRANE ? GREY : kind == KB_BLUETOOTH ? BLUE_MARK : CYAN;
  RGB888 keys = kind == KB_PS2 ? GREY : WHITE;
  box(x, y, 12, 7, BLACK, frame);
  for (int r = 0; r < 2; ++r)
    for (int k = 0; k < 4; ++k) box(x + 2 + k * 2 + r, y + 2 + r * 2, 1, 1, keys, keys, 0);
  if (kind == KB_MEMBRANE) {
    const RGB888 rainbow[4] = { RED, YELLOW, GREEN, PURE_CYAN };
    for (int i = 0; i < 4; ++i) box(x + 7 + i, y + 5 - (i >= 2), 1, 1, rainbow[i], rainbow[i], 0);
    box(x + 2, y + 5, 4, 1, keys, keys, 0);  // a short space bar: the stripes take the rest
  } else
    box(x + 3, y + 5, 6, 1, keys, keys, 0);  // space bar
}

// The Bluetooth rune, 7x9
void Screen::bluetoothMark(int x, int y, RGB888 color) {
  static const uint8_t ROWS[9] = { 0x08, 0x0C, 0x2A, 0x1C, 0x08, 0x1C, 0x2A, 0x0C, 0x08 };  // bit 6 is x
  for (int r = 0; r < 9; ++r)
    for (int c = 0; c < 7; ++c)
      if (ROWS[r] >> (6 - c) & 1) box(x + c, y + r, 1, 1, color, color, 0);
}

// 11x6 battery: frame, tip, fill in steps of 10 %
void Screen::batteryMark(int x, int y, int percent) {
  RGB888 c = percent <= 20 ? RED : percent <= 40 ? AMBER : GREEN;
  box(x, y, 10, 6, BLACK, GREY);
  box(x + 10, y + 2, 1, 2, GREY, GREY, 0);
  int w = (percent * 8 + 50) / 100;
  if (w > 0) box(x + 1, y + 1, w, 4, c, c, 0);
}

void Screen::foot() {
  box(0, 214, 320, 26, theme->bar, theme->bar, 0);
  box(0, 214, 320, 1, theme->barLine, theme->barLine, 0);
  // left: the board and the video mode
  text(2, 220, board.empty() ? tr(S_BOARD_SHORT_UNKNOWN) : board, WHITE, true);
  text(2, 230, VIDEO_INFO[mode].name, GREY, true);
  // right, against the edge: the marks of what is connected (keyboards: membrane, PS/2, Bluetooth;
  // joysticks; the Bluetooth mark, with how many are connected), and the version under them
  bool kb[3] = { keyboard, membrane, btKeyboard };  // by KeyboardKind
  static const KeyboardKind ORDER[3] = { KB_MEMBRANE, KB_PS2, KB_BLUETOOTH };
  std::string count = btConnected ? std::to_string(btConnected) : "";
  int width = 0;
  for (KeyboardKind k : ORDER) width += kb[k] ? 14 : 0;
  if (ps2Mouse) width += 10;
  // each pad by what it is: a joystick (Atari type) is narrower than a pad
  auto typeOf = [&](int p) { return padTypes >> (4 * p) & 15; };
  for (int p = 0; p < 2; ++p)
    if (pads >> p & 1) width += typeOf(p) == PADTYPE_MEGADRIVE || typeOf(p) == PADTYPE_BLUETOOTH ? 13 : 10;
  if (btMark) width += 7 + (count.empty() ? 0 : 2 + (int)count.size() * 6);
  int x = 318 - width + (btMark ? 0 : 2);  // the last mark ends at the edge, without its gap
  for (KeyboardKind k : ORDER)
    if (kb[k]) {
      keyboardMark(x, 221, k);
      x += 14;
    }
  if (ps2Mouse) {
    mouseMark(x, 220, false);
    x += 10;
  }
  for (int p = 0; p < 2; ++p)
    if (pads >> p & 1) {
      if (typeOf(p) == PADTYPE_MEGADRIVE) {
        megaDriveMark(x, 221);
        x += 13;
      } else if (typeOf(p) == PADTYPE_BLUETOOTH) {
        btPadMark(x, 221);
        x += 13;
      } else {
        padMark(x, 220);
        x += 10;
      }
    }
  if (btMark) {
    // grey: on, nothing connected; cyan with the count: connected; amber: pairing
    RGB888 c = btMark == 2 ? AMBER : btConnected ? CYAN : GREY;
    bluetoothMark(x, 219, c);
    if (!count.empty()) text(x + 9, 220, count, c, true);
  }
  std::string v = std::string("v") + esp_ota_get_app_description()->version;
  text(318 - (int)v.size() * 6, 230, v, GREY, true);
}

// Stack left in four characters at most: "0.4K", "12K"
static std::string stackSize(uint32_t bytes) {
  char t[12];
  if (bytes < 1024)
    snprintf(t, sizeof(t), "0.%uK", (unsigned)(bytes * 10 / 1024));
  else
    snprintf(t, sizeof(t), "%uK", (unsigned)(bytes / 1024));
  return t;
}

// The diagnosis panel: internal memory (free/largest block, lowest), PSRAM, load of each core and the
// two tasks closest to the end of their stack, in amber or red when they run short
void Screen::statsPanel() {
  SysStats s = sysStats();
  const RGB888 LEVEL[3] = { WHITE, AMBER, RED };
  const int W = 158, X = 320 - W - 2, Y = 12;
  if (!statsFramed) box(X, Y, W, 4 * 10 + 5, BLACK, AMBER);
  statsFramed = true;
  // the label of the stacks in the language of the menu (en, es, pt, it, fr)
  static const char * const STACK[] = { "Stk", "Pil", "Pil", "Stk", "Pil" };
  std::string cpu = s.cpu[0] < 0 ? std::string("--") : std::to_string(s.cpu[0]) + "%/" + std::to_string(s.cpu[1]) + "%";
  std::string stacks;
  for (int k = 0; k < 2; ++k)
    if (!s.stackName[k].empty())
      stacks += (k ? " " : "") + s.stackName[k].substr(0, 6) + " " + stackSize(s.stackFree[k]);
  struct Row {
    const char * label;
    std::string value;
    RGB888 color;
  } rows[4] = {
    { "RAM", shortSize(s.ramFree) + "/" + shortSize(s.ramLargest) + " min " + shortSize(s.ramMin), LEVEL[ramLevel(s)] },
    { "PS", s.psram ? shortSize(s.psFree) + "/" + shortSize(s.psLargest) : std::string("-"), s.psram ? WHITE : GREY },
    { "CPU", cpu + "  " + std::to_string(s.mhz) + " MHz", LEVEL[cpuLevel(s)] },
    { STACK[lang < 5 ? lang : 0], stacks, LEVEL[stackLevel(s)] },
  };
  // whole lines with their background, so an update does not flicker
  for (int i = 0; i < 4; ++i) {
    std::string value = latin1(rows[i].value);
    value.resize(21, ' ');
    line(X + 4, Y + 3 + i * 10, 4, std::string(rows[i].label) + std::string(4 - strlen(rows[i].label), ' '), GREY,
         true);
    line(X + 4 + 4 * 6, Y + 3 + i * 10, 21, value, rows[i].color, true);
  }
}
