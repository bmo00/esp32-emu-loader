// The themes of the screens (theme= in loader.ini), without their colours (screen.h): the names the
// settings use, also in the tests.
#pragma once
#include <string>

enum ThemeId { THEME_GRAFITO, THEME_NOCHE, THEME_GRISES, THEME_SPECTRUM, THEME_AMSTRAD, THEME_MSX, THEME_COUNT };
extern const char * const THEME_KEYS[THEME_COUNT];
int themeIndex(std::string const & key);  // -1 if not a theme

// How the menu shows the emulators (menu= in loader.ini): a column and a table of versions, one big
// card at a time, or three cards side by side with the version under them
enum MenuLayout { MENU_LIST, MENU_CAROUSEL, MENU_CARDS, MENU_LAYOUT_COUNT };
extern const char * const MENU_KEYS[MENU_LAYOUT_COUNT];
int menuIndex(std::string const & key);  // -1 if not a layout
