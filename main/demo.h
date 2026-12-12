// Thanks screen: an 8-bit style demo (plasma, 3D cube, fire, sine scroller with copper bars)
// dedicated to Eremus. Renders 160x120 chunky pixels in the 64 colours of the board (RGB222);
// the UI doubles them to 320x240 and puts the name of the loader on top. Plain C++, previewed on the PC.
#pragma once
#include <stdint.h>

#include "i18n.h"

class Demo {
public:
  static const int W = 160, H = 120;
  uint8_t px[W * H];  // colour of each pixel: r | g << 2 | b << 4, two bits each

  // font: 256 glyphs of 8x13, one byte per row (codepage 1252)
  void begin(const uint8_t * font8x13, Lang lang);
  void frame(uint32_t ms);  // draws the frame at that time

private:
  void plasma(uint32_t ms);
  void cube(uint32_t ms);
  void fire(uint32_t ms);
  void stars(uint32_t ms);
  void copper(uint32_t ms);
  void scroller(uint32_t ms);
  void bigText(const char * latin1, int y, uint32_t ms);
  void glyph(int x, int y, unsigned char c, uint8_t color, int scale);
  void triangle(float x0, float y0, float x1, float y1, float x2, float y2, uint8_t color);

  const uint8_t * font = nullptr;
  Lang lang = LANG_EN;
  char scrollText[600];
  char title[40];
  int scrollLen = 0;
  static const int FW = W / 2, FH = H / 2;  // the fire runs at half resolution
  uint8_t heat[FW * (FH + 2)];
  // in the object, not static: they only take memory while the demo runs
  uint8_t RAINBOW[64];  // 64 entry loop through the RGB222 cube, for plasma and colour cycling
  uint8_t SINE[256];    // 0..255
  void tables();
};
