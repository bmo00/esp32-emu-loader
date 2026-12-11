// The keyboard on the screen of the WiFi mode: the name and the password of a network written with a
// joystick or pad, a character at a time. A grid of 4 rows of 10 characters in three pages (lower
// case, upper case, symbols: every printable ASCII character), and a row of keys under it. Plain C++,
// tested on the PC (tests/); the screen draws it (netui.cpp).
#pragma once
#include <stddef.h>
#include <string>

static constexpr int OSK_ROWS = 4, OSK_COLS = 10;  // the characters
static constexpr int OSK_KEY_ROW = OSK_ROWS;       // the row of keys under them
enum OskKey { OSK_SHIFT, OSK_SYMBOLS, OSK_SPACE, OSK_DELETE, OSK_SHOW, OSK_EXIT, OSK_OK, OSK_KEYS };
enum OskPage { OSK_LOWER, OSK_UPPER, OSK_SYMBOL, OSK_PAGES };

struct Osk {
  int page = OSK_LOWER;
  int row = 0, col = 0;  // col is an OskKey in the row of keys
};

// The character of a place of the grid of a page
char oskChar(int page, int row, int col);
// The cursor moved one place, round at the edges; between the characters and the keys it goes to the
// place under or over it
void oskMove(Osk & k, int dx, int dy);

// What a button did
enum OskResult { OSK_NOTHING, OSK_CHANGED, OSK_ACCEPT, OSK_CANCEL };
// The place of the cursor pressed: a character written (up to maxLength), or the key done
OskResult oskPress(Osk & k, std::string & text, size_t maxLength, bool & shown);
// Back (B): the last character deleted; with nothing written, out (the key ESC goes out at once)
OskResult oskBack(std::string & text);
