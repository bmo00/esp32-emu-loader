#include "layout.h"

#include <algorithm>
#include <ctype.h>
#include <string.h>

#include "config.h"

int textChars(const char * s) {
  int n = 0;
  for (; *s; ++s) n += ((unsigned char)*s & 0xC0) != 0x80;
  return n;
}

std::string keyNames(const char * text, bool membrane, PadKind pad, PadScreen screen) {
  std::string s = text;
  if (!membrane && !pad) return s;
  static const char * const MEMBRANE[][2] = {
    { "ESC", "BREAK" }, { "F1", "EDIT" }, { "TAB", "EXT" }, { nullptr, nullptr }
  };
  // with a joystick the membrane still names F1 and TAB
  static const char * const PAD_MEMBRANE[][2] = { { "F1", "EDIT" }, { "TAB", "EXT" }, { nullptr, nullptr } };
  auto replace = [&](const char * from, const char * to) {
    for (size_t at = 0; (at = s.find(from, at)) != std::string::npos;) {
      size_t end = at + strlen(from);
      bool word =
          (at == 0 || !isalnum((unsigned char)s[at - 1])) && (end >= s.size() || !isalnum((unsigned char)s[end]));
      if (word) {
        s.replace(at, strlen(from), to);
        at += strlen(to);
      } else
        at = end;
    }
  };
  auto table = [&](const char * const(*names)[2]) {
    for (; names[0][0]; ++names) replace(names[0][0], names[0][1]);
  };
  if (!pad) {
    table(MEMBRANE);
    return s;
  }
  // the key each text names, as the button that does it on this screen (pad.h): ENTER is A everywhere,
  // U is A on the screen of the WiFi mode, R (search again in a list) is START. Single letters are only
  // key names in the texts (O is not: it is a word in Portuguese)
  static const struct {
    const char * key;
    PadKey does;
  } KEYS[] = { { "ENTER", PADKEY_ENTER },  { "ENTRÉE", PADKEY_ENTER },  { "INVIO", PADKEY_ENTER },
               { "SPACE", PADKEY_ENTER },  { "ESPACIO", PADKEY_ENTER }, { "ESPAÇO", PADKEY_ENTER },
               { "SPAZIO", PADKEY_ENTER }, { "ESPACE", PADKEY_ENTER },  { "ESC", PADKEY_ESCAPE },
               { "U", PADKEY_VERSIONS },   { "N", PADKEY_NETWORKS },    { "W", PADKEY_WIFI },
               { "V", PADKEY_VIDEO },      { "F", PADKEY_FILTER },      { "R", PADKEY_OPTIONS } };
  for (auto const & k : KEYS) {
    const char * button = padButtonFor(k.does, pad, screen);
    if (button) replace(k.key, button);
  }
  if (membrane) table(PAD_MEMBRANE);
  return s;
}

const char * filterName(Lang lang, int f) {
  switch (f) {
  case FILTER_ALL: return STRINGS[S_F_FILTER][lang];
  case FILTER_RELEASE: return STRINGS[S_STAGE_RELEASE][lang];
  case FILTER_RC: return "RC";
  case FILTER_PRERELEASE: return "PR";
  case FILTER_BETA: return STRINGS[S_STAGE_BETA][lang];
  default: return STRINGS[S_STAGE_ALPHA][lang];
  }
}

KeysGrid keysGrid(Lang lang, bool membrane, PadKind pad) {
  KeysGrid g;
  // with a pad, the button that does each in the menu (pad.h); the help has none, Bluetooth goes there
  auto button = [&](PadKey k, const char * key) {
    const char * b = pad ? padButtonFor(k, pad, PADSCREEN_MENU) : nullptr;
    return b ? b : key;
  };
  const char * key[CELLS] = { "",
                              "",
                              button(PADKEY_ENTER, lang == LANG_FR ? "ENTRÉE" : "ENTER"),
                              pad        ? button(PADKEY_BLUETOOTH, "B")
                              : membrane ? "EDIT"
                                         : "F1",
                              button(PADKEY_VIDEO, "V"),
                              button(PADKEY_OPTIONS, "O"),
                              button(PADKEY_WIFI, "W"),
                              button(PADKEY_FILTER, "F") };
  const char * label[CELLS] = { STRINGS[S_H_EMULATOR][lang],
                                STRINGS[S_H_VERSION][lang],
                                STRINGS[S_H_BOOT][lang],
                                pad ? "Bluetooth" : STRINGS[S_F_HELP][lang],
                                STRINGS[S_F_VIDEO][lang],
                                STRINGS[S_H_OPTIONS][lang],
                                "WiFi",
                                "" };
  std::copy(key, key + CELLS, g.key);
  std::copy(label, label + CELLS, g.label);
  auto keyWidth = [&](int c) { return c == CELL_EMULATOR || c == CELL_VERSION ? 14 : textChars(key[c]) * 6; };
  g.filterChars = 0;  // the grid does not move when the filter changes
  for (int f = 0; f < FILTER_COUNT; ++f) g.filterChars = std::max(g.filterChars, textChars(filterName(lang, f)));
  int keyW[4], cellW[4];
  g.width = 0;
  for (int c = 0; c < 4; ++c) {
    int top = c, bottom = c + 4;
    keyW[c] = std::max(keyWidth(top), keyWidth(bottom));
    int labels = std::max(textChars(label[top]), bottom == CELL_FILTER ? g.filterChars : textChars(label[bottom]));
    cellW[c] = keyW[c] + 4 + labels * 6;
    g.width += cellW[c];
  }
  int gap = std::max(4, (316 - g.width) / 3), x = 2 + std::max(0, (316 - g.width - 3 * gap) / 2);
  for (int c = 0; c < 4; ++c) {
    g.keyX[c] = x;
    g.labelX[c] = x + keyW[c] + 4;
    x += cellW[c] + gap;
  }
  return g;
}
