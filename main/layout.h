// Texts and their places on the screen that do not need the screen itself, so the PC tests can
// check that every text fits in every language and with every keyboard (tests/test.cpp).
#pragma once
#include <string>

#include "i18n.h"
#include "pad.h"

// Characters a UTF-8 text takes on the screen (one per character: the fonts are Latin-1)
int textChars(const char * utf8);
inline int textChars(std::string const & s) { return textChars(s.c_str()); }

// The text with the key names of the keyboard in use: the membrane (ESC BREAK, F1 EDIT, TAB EXT) or
// a joystick (ENTER and SPACE A, ESC B); whole words only
// The keys a text names (ENTER, ESC, U...), as the device used last names them on that screen: the
// membrane of the ZX Spectrum (BREAK, EDIT, EXT), or the buttons of a pad (pad.h)
std::string keyNames(const char * text, bool membrane, PadKind pad, PadScreen screen);

// Short name of a filter of the menu (Filter, release, RC, PR, beta, alpha)
const char * filterName(Lang lang, int filter);

// The keys grid of the menu: two rows of four cells, key then what it does, each column as wide as
// its longest key and text, the space left shared between the columns.
enum { CELL_EMULATOR, CELL_VERSION, CELL_BOOT, CELL_HELP, CELL_VIDEO, CELL_OPTIONS, CELL_WIFI, CELL_FILTER, CELLS };
struct KeysGrid {
  const char * key[CELLS];    // "" for the arrows (drawn, 14 pixels)
  const char * label[CELLS];  // "" for the filter: filterName()
  int keyX[4], labelX[4];     // per column, in pixels
  int filterChars;            // room for the longest filter name
  int width;                  // pixels the columns take, without the space between them
};
// pad: what sent the last key, a DB9 joystick or a Bluetooth pad (its buttons named), or PADKIND_NONE: a
// keyboard (the membrane of the ZX Spectrum with membrane)
KeysGrid keysGrid(Lang lang, bool membrane, PadKind pad);
