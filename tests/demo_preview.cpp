// Writes frames of the thanks demo as raw RGB (160x120) for tools/demo_preview.js.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
namespace fabgl {
struct FontInfo {
  uint8_t pointSize, width, height, ascent, inleading, exleading, flags;
  uint16_t weight, charset;
  uint8_t const * data;
  uint32_t const * chptr;
  uint16_t codepage;
};
}
#define FABGL_FONT_INCLUDE_DEFINITION
#include "fonts/font_8x13.h"
#include "demo.h"

static Demo demo;

int main(int argc, char ** argv) {
  // argv: output file, language, times in ms...
  FILE * out = fopen(argv[1], "wb");
  demo.begin(fabgl::FONT_8x13_DATA, (Lang) atoi(argv[2]));
  uint32_t last = 0;
  for (int i = 3; i < argc; ++i) {
    uint32_t t = strtoul(argv[i], nullptr, 10);
    // the fire needs its history: run the frames before the wanted one
    for (uint32_t s = last; s + 40 < t; s += 40) if ((s / 10000) % 3 == 2) demo.frame(s);
    demo.frame(t);
    last = t;
    for (int p = 0; p < Demo::W * Demo::H; ++p) {
      uint8_t c = demo.px[p];
      uint8_t rgb[3] = { (uint8_t)((c & 3) * 85), (uint8_t)((c >> 2 & 3) * 85), (uint8_t)((c >> 4 & 3) * 85) };
      fwrite(rgb, 1, 3, out);
    }
  }
  fclose(out);
  return 0;
}
