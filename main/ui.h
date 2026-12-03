// 320x240, 64 colour user interface. tools/preview.js mirrors this layout.
// Both video modes show the same layout; the CRT one centres it inside its overscan area.
#pragma once
#include <string>
#include <vector>
#include "fabgl.h"
#include "catalog.h"
#include "config.h"
#include "swap.h"

struct Image { int w = 0, h = 0; uint8_t * data = nullptr; };  // RGBA2222

class Ui : public SwapUi {
public:
  void begin(fabgl::PS2Controller * ps2, VideoMode mode, int centerX = 0, int centerY = 0);
  void help();
  void credits();  // thanks demo, until a key is pressed
  void countdown(int seconds);  // updates only the auto boot line
  void setMode(VideoMode m, int centerX = 0, int centerY = 0);  // changes the video mode
  void scanScreen(int seconds);  // "can you see this?" screen of the mode search
  // asks to keep the current video mode; false on ESC or after a timeout
  bool confirmVideoMode();
  int chooseVideo();  // list of video modes; -1 if cancelled
  // language and checkboxes; changes them in place
  void options(Lang & language, bool & verify, bool & videoSync, bool & log);
  void loadImages(std::vector<Emulator> const & list);
  void message(Str s);
  // full: whole screen; otherwise only what changed (cards, version box), without clearing
  void menu(std::vector<Emulator> const & list, std::vector<int> const & ver, int sel,
            std::string const & loaded, int countdown, bool full = true);
  void error(Failure const & f);

  void step(Str s) override;
  void progress(int percent) override;
  bool confirmCopy(std::string const & fromId) override;
  bool confirm(Str question) override;
  void notice(Str s) override;

  Lang lang = LANG_EN;
  Filter filter = FILTER_ALL;
  bool videoSync = true;  // checkbox of the video screen
  bool verify = true;     // show fingerprint checks
  std::string pinned;  // version shown whatever the filter says (default= in loader.ini)

private:
  const char * tr(Str s) { return STRINGS[s][lang]; }
  void text(int x, int y, std::string const & utf8, RGB888 color, bool small = false);
  // text on a black background, padded with spaces to 'chars' and centred in it: it replaces
  // what was there without clearing first, so nothing flickers
  void line(int x, int y, int chars, std::string const & utf8, RGB888 color, bool small);
  void centered(int cx, int y, std::string const & utf8, RGB888 color, bool small = false);
  void box(int x, int y, int w, int h, RGB888 fill, RGB888 border, int thickness = 1);
  void image(int x, int y, Image const & img);
  void triangle(int cx, int cy, int dir, RGB888 color);
  void panel();
  bool yesNo();
  // centred in the big font, or in the small one if it does not fit in a panel
  void fitted(int y, std::string const & utf8, RGB888 color);
  void version();
  void checkbox(int x, int y, bool on);
  void clear();
  VideoMode mode = VIDEO_VGA;
  int ox = 0, oy = 0;  // origin of the 320x240 layout
  int cardKey[3] = { -1, -1, -1 };  // what each card slot shows, to redraw only changes

  fabgl::VGAController vga;
  fabgl::PS2Controller * ps2 = nullptr;
  Image logo, flags[LANG_COUNT];
  std::vector<Image> art;  // one per emulator
};
