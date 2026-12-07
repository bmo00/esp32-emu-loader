// Logos of the emulators on the card: /.loader/logos/<folder>.img, in the format of the logos built
// in ("IMG2", width and height as 16 bit numbers, then (count, value) pairs; each value one pixel,
// 2 bits of red, green, blue and alpha). One found there is used instead of the logo built in, so
// it gives a logo to an extra emulator or another one to a built-in one. Made by the web page of
// the WiFi mode or by tools/make_logo.py. Plain C++, tested on the PC (tests/).
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string>

#define LOGOS_DIR LOADER_DIR "/logos"
static const int LOGO_MAX_W = 96, LOGO_MAX_H = 32;  // the space on a card of the menu
static const size_t LOGO_MAX_SIZE = 2 * LOGO_MAX_W * LOGO_MAX_H + 8;

// True if the data is a whole logo that fits on a card; w, h: its size
bool checkLogo(const uint8_t * data, size_t size, int & w, int & h);
// /.loader/logos/<key>.img, or empty for a key that is not a folder name
std::string logoPath(std::string const & key);
// The file of a logo, read and checked; empty if there is none or it is not valid
std::string readLogo(std::string const & key);
