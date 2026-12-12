// The modules of a QR code as main/net/netui.cpp makes them, for tools/preview.js: one line a row,
// '#' dark and '.' light. Built with main/net/qrcodegen.c.
#include <stdio.h>

#include "qrcodegen.h"

int main(int argc, char ** argv) {
  if (argc < 2) return 1;
  uint8_t code[qrcodegen_BUFFER_LEN_FOR_VERSION(6)], tmp[qrcodegen_BUFFER_LEN_FOR_VERSION(6)];
  if (!qrcodegen_encodeText(argv[1], tmp, code, qrcodegen_Ecc_LOW, 1, 6, qrcodegen_Mask_AUTO, true)) return 1;
  int n = qrcodegen_getSize(code);
  for (int y = 0; y < n; ++y) {
    for (int x = 0; x < n; ++x) putchar(qrcodegen_getModule(code, x, y) ? '#' : '.');
    putchar('\n');
  }
  return 0;
}
