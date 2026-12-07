#include "demo.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

static inline uint8_t rgb(int r, int g, int b) { return r | g << 2 | b << 4; }

// UTF-8 text to codepage 1252 (Latin-1 range is enough here)
static int toLatin1(const char * s, char * out, int max) {
  int n = 0;
  for (const unsigned char * p = (const unsigned char *)s; *p && n < max - 1; ++p) {
    if (*p < 0x80)
      out[n++] = *p;
    else if ((*p == 0xC2 || *p == 0xC3) && p[1]) {
      out[n++] = ((*p & 3) << 6) | (p[1] & 0x3F);
      ++p;
    }
  }
  out[n] = 0;
  return n;
}

static const char * const TITLE[LANG_COUNT] = {
  "THANK YOU, EREMUS!", "¡GRACIAS, EREMUS!", "OBRIGADO, EREMUS!", "GRAZIE, EREMUS!", "MERCI, EREMUS !",
};

static const char * const SCROLL[LANG_COUNT] = {
  "THANK YOU, EREMUS! ... EREMUS CREATED ESPECTRUM, CPCESP AND MSPX: THE ZX SPECTRUM, THE AMSTRAD CPC AND "
  "THE MSX BACK TO LIFE ON A TINY ESP32 ... THIS LOADER ONLY EXISTS THANKS TO HIS WORK ... THANKS ALSO TO "
  "EVERYONE WHO HAS TAKEN PART IN THEIR DEVELOPMENT, TO THE PATREONS, DONORS, BETA TESTERS AND THE WHOLE "
  "RETROESPMACHINE COMMUNITY ... WWW.RETROESPMACHINE.COM ... PRESS ANY KEY TO GO BACK ...",
  "¡GRACIAS, EREMUS! ... EREMUS HA CREADO ESPECTRUM, CPCESP Y MSPX: EL ZX SPECTRUM, EL AMSTRAD CPC Y EL MSX "
  "DE VUELTA A LA VIDA EN UN DIMINUTO ESP32 ... ESTE LOADER SOLO EXISTE GRACIAS A SU TRABAJO ... GRACIAS "
  "TAMBIÉN A TODOS LOS QUE HAN COLABORADO EN SU DESARROLLO, A LOS PATREONS, DONANTES, BETA TESTERS Y A TODA "
  "LA COMUNIDAD RETROESPMACHINE ... WWW.RETROESPMACHINE.COM ... PULSA UNA TECLA PARA VOLVER ...",
  "OBRIGADO, EREMUS! ... O EREMUS CRIOU O ESPECTRUM, O CPCESP E O MSPX: O ZX SPECTRUM, O AMSTRAD CPC E O MSX "
  "DE VOLTA À VIDA NUM PEQUENO ESP32 ... ESTE LOADER SÓ EXISTE GRAÇAS AO SEU TRABALHO ... OBRIGADO TAMBÉM A "
  "TODOS OS QUE COLABORARAM NO SEU DESENVOLVIMENTO, AOS PATREONS, DOADORES, BETA TESTERS E A TODA A "
  "COMUNIDADE RETROESPMACHINE ... WWW.RETROESPMACHINE.COM ... PRIMA UMA TECLA PARA VOLTAR ...",
  "GRAZIE, EREMUS! ... EREMUS HA CREATO ESPECTRUM, CPCESP E MSPX: LO ZX SPECTRUM, L'AMSTRAD CPC E L'MSX "
  "DI NUOVO VIVI SU UN PICCOLO ESP32 ... QUESTO LOADER ESISTE SOLO GRAZIE AL SUO LAVORO ... GRAZIE ANCHE A "
  "TUTTI QUELLI CHE HANNO COLLABORATO AL LORO SVILUPPO, AI PATREON, DONATORI, BETA TESTER E A TUTTA LA "
  "COMUNITÀ RETROESPMACHINE ... WWW.RETROESPMACHINE.COM ... PREMI UN TASTO PER TORNARE ...",
  "MERCI, EREMUS ! ... EREMUS A CRÉÉ ESPECTRUM, CPCESP ET MSPX : LE ZX SPECTRUM, L'AMSTRAD CPC ET LE MSX "
  "DE RETOUR À LA VIE SUR UN MINUSCULE ESP32 ... CE LOADER N'EXISTE QUE GRÂCE À SON TRAVAIL ... MERCI AUSSI "
  "À TOUS CEUX QUI ONT CONTRIBUÉ À LEUR DÉVELOPPEMENT, AUX PATREONS, DONATEURS, BÊTA-TESTEURS ET À TOUTE "
  "LA COMMUNAUTÉ RETROESPMACHINE ... WWW.RETROESPMACHINE.COM ... UNE TOUCHE POUR REVENIR ...",
};

// 64 entry loop through the RGB222 cube, for plasma and colour cycling
static uint8_t RAINBOW[64];
static uint8_t SINE[256];  // 0..255

static void tables() {
  static bool done = false;
  if (done) return;
  done = true;
  for (int i = 0; i < 256; ++i) SINE[i] = (uint8_t)(127.5f + 127.5f * sinf(i * 6.2831853f / 256));
  // hue wheel: six ramps of the two dominant channels, plus a dark dip for depth
  static const uint8_t KEYS[][3] = { { 3, 0, 0 }, { 3, 2, 0 }, { 3, 3, 0 }, { 1, 3, 0 }, { 0, 3, 1 },
                                     { 0, 3, 3 }, { 0, 1, 3 }, { 1, 0, 3 }, { 3, 0, 3 }, { 3, 0, 1 } };
  const int n = sizeof(KEYS) / sizeof(KEYS[0]);
  for (int i = 0; i < 64; ++i) {
    float p = i * n / 64.0f;
    int a = (int)p, b = (a + 1) % n;
    float f = p - a;
    int c[3];
    for (int k = 0; k < 3; ++k) c[k] = (int)lroundf(KEYS[a][k] + (KEYS[b][k] - KEYS[a][k]) * f);
    RAINBOW[i] = rgb(c[0], c[1], c[2]);
  }
}

void Demo::begin(const uint8_t * f, Lang l) {
  tables();
  font = f;
  lang = l;
  scrollLen = toLatin1(SCROLL[l], scrollText, sizeof(scrollText));
  toLatin1(TITLE[l], title, sizeof(title));
  memset(heat, 0, sizeof(heat));
}

void Demo::glyph(int x, int y, unsigned char c, uint8_t color, int scale) {
  const uint8_t * g = font + c * 13;
  for (int r = 0; r < 13; ++r)
    for (int b = 0; b < 8; ++b)
      if (g[r] & (0x80 >> b))
        for (int sy = 0; sy < scale; ++sy)
          for (int sx = 0; sx < scale; ++sx) {
            int px_ = x + b * scale + sx, py = y + r * scale + sy;
            if (px_ >= 0 && px_ < W && py >= 0 && py < H) px[py * W + px_] = color;
          }
}

// ---- effects
void Demo::plasma(uint32_t ms) {
  uint32_t t = ms / 16;
  for (int y = 0; y < H; ++y)
    for (int x = 0; x < W; ++x) {
      int v = SINE[(x * 3 + t) & 255] + SINE[(y * 4 - t * 2) & 255] + SINE[((x + y) * 2 + t) & 255] +
              SINE[(SINE[(x + t) & 255] / 2 + y * 2) & 255];
      px[y * W + x] = RAINBOW[((v >> 4) + t / 2) & 63];
    }
}

void Demo::stars(uint32_t ms) {
  memset(px, 0, sizeof(px));
  static const int N = 90;
  for (int i = 0; i < N; ++i) {
    // fixed pseudo random positions, moving towards the viewer
    uint32_t h = i * 2654435761u;
    float sx = (int)(h & 255) - 128.0f, sy = (int)((h >> 8) & 255) - 128.0f;
    float z = fmodf((h >> 16) % 1000 - ms * 0.4f, 1000.0f);
    if (z < 0) z += 1000.0f;
    z += 1;
    int x = W / 2 + (int)(sx * 60 / z), y = H / 2 + (int)(sy * 60 / z);
    if (x < 0 || x >= W || y < 0 || y >= H) continue;
    int b = z < 250 ? 3 : z < 550 ? 2 : 1;
    px[y * W + x] = rgb(b, b, b);
  }
}

void Demo::triangle(float x0, float y0, float x1, float y1, float x2, float y2, uint8_t color) {
  // sort by y, then fill scanlines between the edges
  if (y1 < y0) {
    float t = x0;
    x0 = x1;
    x1 = t;
    t = y0;
    y0 = y1;
    y1 = t;
  }
  if (y2 < y0) {
    float t = x0;
    x0 = x2;
    x2 = t;
    t = y0;
    y0 = y2;
    y2 = t;
  }
  if (y2 < y1) {
    float t = x1;
    x1 = x2;
    x2 = t;
    t = y1;
    y1 = y2;
    y2 = t;
  }
  int ya = (int)ceilf(y0), yb = (int)ceilf(y2);
  for (int y = ya < 0 ? 0 : ya; y < yb && y < H; ++y) {
    float xa = x0 + (x2 - x0) * (y - y0) / (y2 - y0 + 1e-6f);
    float xb = y < y1 ? x0 + (x1 - x0) * (y - y0) / (y1 - y0 + 1e-6f) : x1 + (x2 - x1) * (y - y1) / (y2 - y1 + 1e-6f);
    if (xa > xb) {
      float t = xa;
      xa = xb;
      xb = t;
    }
    int l = (int)ceilf(xa), r = (int)ceilf(xb);
    if (l < 0) l = 0;
    if (r > W) r = W;
    for (int x = l; x < r; ++x) px[y * W + x] = color;
  }
}

void Demo::cube(uint32_t ms) {
  stars(ms);
  static const float V[8][3] = { { -1, -1, -1 }, { 1, -1, -1 }, { 1, 1, -1 }, { -1, 1, -1 },
                                 { -1, -1, 1 },  { 1, -1, 1 },  { 1, 1, 1 },  { -1, 1, 1 } };
  static const int F[6][4] = { { 0, 1, 2, 3 }, { 5, 4, 7, 6 }, { 4, 0, 3, 7 },
                               { 1, 5, 6, 2 }, { 4, 5, 1, 0 }, { 3, 2, 6, 7 } };
  // one colour family per face, four brightness levels
  static const uint8_t SHADE[6][4] = {
    { rgb(1, 0, 0), rgb(2, 0, 0), rgb(3, 1, 0), rgb(3, 2, 1) },
    { rgb(0, 1, 0), rgb(0, 2, 0), rgb(1, 3, 0), rgb(2, 3, 1) },
    { rgb(0, 0, 1), rgb(0, 0, 2), rgb(0, 1, 3), rgb(1, 2, 3) },
    { rgb(1, 1, 0), rgb(2, 2, 0), rgb(3, 3, 0), rgb(3, 3, 2) },
    { rgb(0, 1, 1), rgb(0, 2, 2), rgb(0, 3, 3), rgb(2, 3, 3) },
    { rgb(1, 0, 1), rgb(2, 0, 2), rgb(3, 0, 3), rgb(3, 2, 3) },
  };
  float a = ms * 0.0011f, b = ms * 0.0007f, c = ms * 0.0005f;
  float bob = sinf(ms * 0.002f) * 6;
  float P[8][3], S[8][2];
  for (int i = 0; i < 8; ++i) {
    float x = V[i][0], y = V[i][1], z = V[i][2], t;
    t = x * cosf(a) - z * sinf(a);
    z = x * sinf(a) + z * cosf(a);
    x = t;
    t = y * cosf(b) - z * sinf(b);
    z = y * sinf(b) + z * cosf(b);
    y = t;
    t = x * cosf(c) - y * sinf(c);
    y = x * sinf(c) + y * cosf(c);
    x = t;
    P[i][0] = x;
    P[i][1] = y;
    P[i][2] = z + 4.2f;
    S[i][0] = W / 2 + x * 120 / P[i][2];
    S[i][1] = H / 2 - 8 + bob + y * 120 / P[i][2];
  }
  for (int f = 0; f < 6; ++f) {
    const int * q = F[f];
    // back faces are skipped: the cross product of two edges in screen space
    float ex = S[q[1]][0] - S[q[0]][0], ey = S[q[1]][1] - S[q[0]][1];
    float fx = S[q[2]][0] - S[q[0]][0], fy = S[q[2]][1] - S[q[0]][1];
    float area = ex * fy - ey * fx;
    if (area >= 0) continue;
    // brightness from how much the face looks at the viewer
    float light = -area / 3500.0f;
    int level = light > 0.75f ? 3 : light > 0.45f ? 2 : light > 0.2f ? 1 : 0;
    uint8_t col = SHADE[f][level];
    triangle(S[q[0]][0], S[q[0]][1], S[q[1]][0], S[q[1]][1], S[q[2]][0], S[q[2]][1], col);
    triangle(S[q[0]][0], S[q[0]][1], S[q[2]][0], S[q[2]][1], S[q[3]][0], S[q[3]][1], col);
  }
}

void Demo::fire(uint32_t ms) {
  static const uint8_t PAL[] = { rgb(0, 0, 0), rgb(1, 0, 0), rgb(2, 0, 0), rgb(3, 0, 0), rgb(3, 1, 0),
                                 rgb(3, 2, 0), rgb(3, 3, 0), rgb(3, 3, 1), rgb(3, 3, 2), rgb(3, 3, 3) };
  const int levels = sizeof(PAL);
  // new heat on the two hidden bottom rows, then each cell cools while rising
  uint32_t seed = ms * 1103515245u + 12345u;
  for (int x = 0; x < FW; ++x) {
    seed = seed * 1103515245u + 12345u;
    uint8_t v = (seed >> 16) % 100 < 60 ? 255 : 90;
    heat[FH * FW + x] = heat[(FH + 1) * FW + x] = v;
  }
  for (int y = 0; y < FH + 1; ++y)
    for (int x = 0; x < FW; ++x) {
      int below = (y + 1) * FW;
      int s = heat[below + x] + heat[below + (x + FW - 1) % FW] + heat[below + (x + 1) % FW] +
              heat[(y + 2 < FH + 2 ? y + 2 : FH + 1) * FW + x];
      seed = seed * 1103515245u + 12345u;
      int v = s / 4 - ((seed >> 16) & 3) - 2;
      heat[y * FW + x] = v < 0 ? 0 : v;
    }
  for (int y = 0; y < H; ++y)
    for (int x = 0; x < W; ++x) px[y * W + x] = PAL[heat[(y / 2) * FW + x / 2] * levels / 256];
}

void Demo::copper(uint32_t ms) {
  // three raster bars bouncing behind the scroller
  static const uint8_t BAR[] = { rgb(1, 0, 1), rgb(2, 0, 2), rgb(3, 1, 3), rgb(3, 3, 3),
                                 rgb(3, 1, 3), rgb(2, 0, 2), rgb(1, 0, 1) };
  for (int b = 0; b < 3; ++b) {
    int y0 = 92 + (int)(sinf(ms * 0.003f + b * 2.1f) * 7);
    for (int i = 0; i < 7; ++i) {
      int y = y0 + i;
      if (y < 0 || y >= H) continue;
      uint8_t c = BAR[i];
      if (b == 1) c = (c & 0x0C) | ((c & 0x03) << 4) | ((c & 0x30) >> 4);  // other hue: swap red and blue
      if (b == 2) c = (c & 0x03) | ((c & 0x30) >> 2) | ((c & 0x0C) << 2);  // swap green and blue
      memset(px + y * W, c, W);
    }
  }
}

void Demo::scroller(uint32_t ms) {
  // 8x13 font, each column on a sine wave, colours cycling along the text
  int offset = ms / 22;  // pixels scrolled
  int first = offset / 8;
  for (int col = -1; col <= W / 8 + 1; ++col) {
    int ch = first + col;
    unsigned char c = scrollText[((ch % scrollLen) + scrollLen) % scrollLen];
    int x = col * 8 - offset % 8;
    int y = 94 + (int)(sinf((x + ms * 0.15f) * 0.05f) * 6);
    uint8_t color = RAINBOW[(ch * 4 + ms / 40) & 63];
    // black outline, so the letters stand out over the bars
    for (int d = 0; d < 4; ++d) glyph(x + (d == 0) - (d == 1), y + (d == 2) - (d == 3), c, rgb(0, 0, 0), 1);
    glyph(x, y, c, color, 1);
  }
}

void Demo::bigText(const char * s, int y, uint32_t ms) {
  int n = strlen(s);
  int x = (W - n * 8) / 2;
  for (int i = 0; i < n; ++i) {
    int dy = (int)(sinf(ms * 0.004f + i * 0.5f) * 3);
    glyph(x + i * 8 + 1, y + dy + 1, (unsigned char)s[i], rgb(0, 0, 0), 1);
    glyph(x + i * 8, y + dy, (unsigned char)s[i], rgb(3, 3, 3), 1);
  }
}

// ---- timeline: plasma, cube, fire, 10 s each, with the scroller over all of them
void Demo::frame(uint32_t ms) {
  int scene = (ms / 10000) % 3;
  if (scene == 0)
    plasma(ms);
  else if (scene == 1)
    cube(ms);
  else {
    fire(ms);
    bigText(title, 46, ms);
  }
  // darker band behind the logo, which the UI draws over rows 6-33 of the 320x240 screen
  for (int i = 2 * W; i < 18 * W; ++i) {
    uint8_t c = px[i];
    px[i] = (c & 3) >> 1 | ((c >> 2 & 3) >> 1) << 2 | ((c >> 4 & 3) >> 1) << 4;
  }
  copper(ms);
  scroller(ms);
}
