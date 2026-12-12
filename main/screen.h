// Drawing on the 320x240 layout shared by the menu and the WiFi mode.
// Both video modes show the same layout; the CRT ones centre it inside their overscan area.
#pragma once
#include <string>
#include <vector>

#include "fabgl.h"

#include "i18n.h"
#include "pad.h"
#include "themes.h"
#include "video.h"

// Artwork as built into the firmware: compressed (see screen.cpp), read from flash when drawn,
// so it takes no RAM. data is nullptr when the firmware has no such image.
struct Image {
  int w = 0, h = 0;
  const uint8_t * data = nullptr;
  unsigned size = 0;
};

// The look of the loader (theme=): the colours of each part of the screens. The names below are those
// parts: BLACK the background, WHITE the text, GREY the text of less weight, DARK what is selected,
// SELTEXT the text on it, CYAN the keys and values, AMBER headings, DIM the lines. RED, YELLOW and
// GREEN keep their colour (states, marks), and INK the real black (behind the logos, inside marks).
struct Theme {
  Str name;
  RGB888 bg, text, sub, sel, selText, selLine, accent, hi, line, bar, barLine, panel;
  RGB888 stripes[4];  // beside the title (the computer it looks like); count 0: none
  int stripeCount;
  bool diagonal;  // the stripes slanted (Sinclair) or upright (Amstrad)
  bool grey;      // every colour drawn as a grey, the artwork too
};
extern const Theme THEMES[THEME_COUNT];  // by ThemeId (themes.h)
extern const Theme * theme;              // the one in use
void setTheme(int id);
RGB888 ink(RGB888 c);  // a colour as the theme draws it (grey themes: a grey)

#define BLACK (theme->bg)
#define WHITE (theme->text)
#define GREY (theme->sub)
#define DARK (theme->sel)
#define SELTEXT (theme->selText)
#define SELLINE (theme->selLine)
#define CYAN (theme->accent)
#define AMBER (theme->hi)
#define DIM (theme->line)
#define PANEL (theme->panel)
static const RGB888 INK(0, 0, 0), RED(255, 0, 0), YELLOW(255, 255, 0), GREEN(0, 255, 0), PURE_WHITE(255, 255, 255),
    PURE_CYAN(0, 255, 255), PURE_AMBER(255, 170, 0), PURE_GREY(170, 170, 170);

std::string latin1(std::string const & utf8);  // the fonts are codepage 1252
std::string utf8(std::string const & latin1);  // back, for text cut in that codepage
std::string format(const char * fmt, const char * a);
std::string format(const char * fmt, int a);
Image loadImage(std::string const & name);  // artwork built in by tools/make_assets.js
// The pixels of an image, RGBA2222, into out (w * h bytes); false if the data is damaged
bool expandImage(Image const & img, uint8_t * out);

// Stops the picture before a restart (restart.h): black instead of noise until the next app shows its own
void videoStop();
// Composite sync in the CRT modes set from now on (csync)
void videoCompositeSync(bool on);

class Screen {
public:
  void begin(fabgl::PS2Controller * ps2, VideoMode mode, int centerX = 0, int centerY = 0);
  void setMode(VideoMode m, int centerX = 0, int centerY = 0);  // changes the video mode
  void setOrigin(int centerX, int centerY);                     // moves the layout over the CRT picture
  Lang lang = LANG_EN;
  // A ZX Spectrum membrane is the keyboard: texts name its keys (BREAK, EDIT, EXT for ESC, F1, TAB)
  bool membrane = false;
  // The last key came from a joystick (input.h): texts name its buttons (A for ENTER and SPACE, B for
  // ESC)
  bool pad = false;
  PadKind padKind = PADKIND_NONE;      // what sent the last button, when pad: its buttons are named in the texts
  PadScreen keysOn = PADSCREEN_OTHER;  // the screen the texts drawn now are on: the buttons that do their keys
  // The foot of the screens (foot())
  std::string board;      // short name of the board, empty if unknown
  int pads = 0;           // joysticks seen (input.h): a mark for each one
  int padTypes = 0;       // what they are (inputPadTypes): the mark of each
  bool ps2Mouse = false;  // a PS/2 mouse (for the emulators): its mark
  bool keyboard = false;  // PS/2 keyboard found (input.h): its mark before the joysticks
  // Bluetooth (bt.h) at the left of the version: 0 not shown, 1 on, 2 pairing; and how many of
  // its pads and keyboard are connected
  int btMark = 0, btConnected = 0;
  bool btKeyboard = false;  // a Bluetooth keyboard connected: its own mark at the foot
  // The diagnosis panel (X): four lines at the top right, over whatever is shown (stats.h)
  bool statsShown = false;
  bool statsFramed = false;  // its frame is drawn: later updates only rewrite the lines
  void statsPanel();
  void padMark(int x, int y);                    // 7x9 joystick (Atari type)
  void megaDriveMark(int x, int y);              // 10x7 Mega Drive pad
  void btPadMark(int x, int y);                  // 10x7 Bluetooth pad
  void mouseMark(int x, int y, bool bluetooth);  // 7x9 mouse: Bluetooth (blue) or PS/2 (cyan)
  // 12x7 keyboards: PS/2 (cyan), ZX Spectrum membrane (black, with the rainbow), Bluetooth (blue)
  enum KeyboardKind { KB_PS2, KB_MEMBRANE, KB_BLUETOOTH };
  void keyboardMark(int x, int y, KeyboardKind kind = KB_PS2);
  void bluetoothMark(int x, int y, RGB888 color);  // 7x9
  void batteryMark(int x, int y, int percent);     // 11x6

  void clear();  // all black
protected:
  const char * tr(Str s);
  // Text with the key names of the keyboard in use (see membrane)
  std::string keys(const char * text);
  // The device of the key just pressed (a keyboard, a DB9 joystick or a Bluetooth pad) taken for the
  // key names of the texts; true if it changed, and the screen has to draw its texts again
  bool followKeys();
  const char * keyed(const char * text);  // text with the key names of the keyboard in use (see tr)
  // Centred small text over up to 'lines' lines of 'chars' characters, cut between words, folders
  // or parts of a file name; returns the lines used
  int wrapped(int y, std::string const & utf8, RGB888 color, int lines = 2, int chars = 44);
  void text(int x, int y, std::string const & utf8, RGB888 color, bool small = false);
  void arrows(int x, int y, std::string const & latin1, RGB888 color, bool small);  // see screen.cpp
  // A strip `w` pixels wide of small text repeated without end, moved `shift` pixels to the left,
  // written straight into the frame: nothing is cleared first, so a scroller does not flicker
  void strip(int x, int y, int w, std::string const & utf8, int shift, RGB888 color, RGB888 background);
  // Text on a black background, padded with spaces to 'chars' and centred in it: it replaces
  // what was there without clearing first, so nothing flickers
  void line(int x, int y, int chars, std::string const & utf8, RGB888 color, bool small);
  void centered(int cx, int y, std::string const & utf8, RGB888 color, bool small = false);
  void box(int x, int y, int w, int h, RGB888 fill, RGB888 border, int thickness = 1);
  // opaque: transparent pixels painted black (an image that moves leaves nothing behind)
  void image(int x, int y, Image const & img, bool opaque = false, int scale = 1);
  void triangle(int cx, int cy, int dir, RGB888 color);  // dir: 0 left, 1 right, 2 up, 3 down
  void panel();
  // The bar at the top of the screens: the cartridge, EMU LOADER and ESP32, the stripes of the theme,
  // and `right` at its right (the screen, a countdown)
  void header(std::string const & right = "", RGB888 color = PURE_AMBER);
  // The name of the loader, big, in the colours of the theme: the cartridge and EMU LOADER at twice
  // the size, and ESP32 (screen saver, credits). Pixels RGBA2222 as expandImage leaves them, w x h.
  std::vector<uint8_t> bigLogo(int & w, int & h);
  // w x h pixels of bigLogo/expandImage; opaque: the transparent ones painted with the background
  void pixels(int x, int y, int w, int h, const uint8_t * px, bool opaque);
  // Centred in the big font, or in the small one if it does not fit in a panel
  void fitted(int y, std::string const & utf8, RGB888 color);
  void version();
  void checkbox(int x, int y, bool on, bool usable = true);  // a greyed one cannot be changed
  // Progress bar that only paints what changed (a frame cleared at every step would flicker).
  // drawn: width painted so far, -1 when the frame is not on the screen yet
  void bar(int x, int y, int w, int h, int percent, int & drawn);
  // Below a line (y 214): marks of keyboard and joysticks, board and version; video mode
  // under the board and the site on the right. The screens keep above y 214.
  void foot();
  VideoMode mode = VIDEO_VGA;
  int ox = 0, oy = 0;  // origin of the 320x240 layout
  void place(int centerX, int centerY, int & col, int & row);
  fabgl::VGAController vga;  // 64 colours
  fabgl::PS2Controller * ps2 = nullptr;
};
