#include "osk.h"

// Three pages of 4 x 10: digits and letters in the place of a keyboard, then the symbols. Every printable
// character but the space (a key of its own) is on one page at least.
static const char * const PAGES[OSK_PAGES][OSK_ROWS] = {
  { "1234567890", "qwertyuiop", "asdfghjkl-", "zxcvbnm._@" },
  { "1234567890", "QWERTYUIOP", "ASDFGHJKL-", "ZXCVBNM._@" },
  { "!\"#$%&'()*", "+,/:;<=>?[", "\\]^`{|}~-_", "1234567890" },
};

char oskChar(int page, int row, int col) {
  if (page < 0 || page >= OSK_PAGES || row < 0 || row >= OSK_ROWS || col < 0 || col >= OSK_COLS) return 0;
  return PAGES[page][row][col];
}

// The keys under the characters, by where they start in the grid: shift, symbols and the space take
// two places each, delete, show, ESC and OK one each
static const int KEY_FIRST[OSK_KEYS] = { 0, 2, 4, 6, 7, 8, 9 };

static int keyAt(int col) {
  int key = 0;
  for (int k = 0; k < OSK_KEYS; ++k)
    if (col >= KEY_FIRST[k]) key = k;
  return key;
}

void oskMove(Osk & k, int dx, int dy) {
  if (dy) {
    int was = k.row;
    k.row = (k.row + dy + OSK_ROWS + 1) % (OSK_ROWS + 1);
    if (was == OSK_KEY_ROW) k.col = KEY_FIRST[k.col];  // a character over the key
    if (k.row == OSK_KEY_ROW) k.col = keyAt(k.col);    // the key under the character
  }
  if (dx) {
    int n = k.row == OSK_KEY_ROW ? OSK_KEYS : OSK_COLS;
    k.col = (k.col + dx + n) % n;
  }
}

OskResult oskPress(Osk & k, std::string & text, size_t maxLength, bool & shown) {
  if (k.row < OSK_KEY_ROW) {
    char c = oskChar(k.page, k.row, k.col);
    if (!c || text.size() >= maxLength) return OSK_NOTHING;
    text += c;
    return OSK_CHANGED;
  }
  switch (k.col) {
  case OSK_SHIFT: k.page = k.page == OSK_LOWER ? OSK_UPPER : OSK_LOWER; return OSK_CHANGED;
  case OSK_SYMBOLS: k.page = k.page == OSK_SYMBOL ? OSK_LOWER : OSK_SYMBOL; return OSK_CHANGED;
  case OSK_SPACE:
    if (text.size() >= maxLength) return OSK_NOTHING;
    text += ' ';
    return OSK_CHANGED;
  case OSK_DELETE:
    if (text.empty()) return OSK_NOTHING;
    text.pop_back();
    return OSK_CHANGED;
  case OSK_SHOW: shown = !shown; return OSK_CHANGED;
  case OSK_EXIT: return OSK_CANCEL;
  case OSK_OK: return OSK_ACCEPT;
  default: return OSK_NOTHING;
  }
}

OskResult oskBack(std::string & text) {
  if (text.empty()) return OSK_CANCEL;
  text.pop_back();
  return OSK_CHANGED;
}
