#include "capture.h"

#include <atomic>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "catalog.h"
#include "logger.h"

#define SHOTS_DIR LOADER_DIR "/screenshots"

static fabgl::VGAController * screen = nullptr;
static std::function<void()> lockCard, unlockCard;
static std::atomic<bool> busy(false), ending(false);
static char requestedBy[64];  // what asked for the screenshot being taken (written before the task starts)
static void captureTask(void *);

// The task only exists while it works: its stack is memory the WiFi mode needs for HTTPS. A
// screenshot uses about 2.4 KB of it (files on the card and the log line).
static constexpr uint32_t CAPTURE_STACK = 4096;

void captureRequest(const char * from) {
  if (!screen || ending || busy.exchange(true)) return;
  strlcpy(requestedBy, from ? from : "?", sizeof(requestedBy));
  if (xTaskCreatePinnedToCore(captureTask, "capture", CAPTURE_STACK, nullptr, 2, nullptr, 0) != pdPASS) busy = false;
}

static void put16(uint8_t * p, uint16_t v) {
  p[0] = v;
  p[1] = v >> 8;
}
static void put32(uint8_t * p, uint32_t v) {
  put16(p, v);
  put16(p + 2, v >> 16);
}

// The colour index (RGB222, 0..63) of each raw byte of the frame buffer
static void rawIndex(uint8_t * index) {
  memset(index, 0, 256);
  for (int i = 0; i < 64; ++i) index[screen->createRawPixel(RGB222(i & 3, i >> 2 & 3, i >> 4 & 3))] = i;
}

static int firstColumn = 0, columns = 0;  // 0: the whole view port

void captureColumns(int first, int count) {
  firstColumn = first;
  columns = count;
}

// The area drawn (the view port): FabGL only keeps the lines of that area, smaller than the screen in
// most modes (320x240 in a 384x288 signal)
static bool save(std::string const & path, uint8_t const * index) {
  int x0 = firstColumn, w = screen->getViewPortWidth(), h = screen->getViewPortHeight();
  if (columns > 0 && x0 + columns <= w)
    w = columns;
  else
    x0 = 0;
  int stride = (w + 3) & ~3;
  uint8_t head[54 + 256] = {};  // file header, info header, 64 colours of 4 bytes
  uint32_t offset = 54 + 64 * 4;
  head[0] = 'B';
  head[1] = 'M';
  put32(head + 2, offset + stride * h);
  put32(head + 10, offset);
  put32(head + 14, 40);
  put32(head + 18, w);
  put32(head + 22, h);  // bottom-up rows
  put16(head + 26, 1);
  put16(head + 28, 8);
  put32(head + 34, stride * h);
  put32(head + 46, 64);
  for (int i = 0; i < 64; ++i) {  // B, G, R, 0
    uint8_t * c = head + 54 + i * 4;
    c[0] = (i >> 4 & 3) * 85;
    c[1] = (i >> 2 & 3) * 85;
    c[2] = (i & 3) * 85;
  }
  uint8_t * row = (uint8_t *)calloc(stride, 1);
  FILE * f = row ? fopen(path.c_str(), "wb") : nullptr;
  bool ok = f && fwrite(head, 1, offset, f) == offset;
  for (int y = h - 1; ok && y >= 0; --y) {
    const uint8_t * line = screen->getScanline(y);
    for (int x = 0; x < w; ++x) row[x] = index[line[(x0 + x) ^ 2]];  // pixels go in pairs swapped
    ok = fwrite(row, 1, stride, f) == (size_t)stride;
  }
  if (f) ok = fclose(f) == 0 && ok;
  free(row);
  if (!ok) remove(path.c_str());
  return ok;
}

// Inverts the colours of the top left corner; twice puts it back as it was
static void invertCorner(uint8_t const * index) {
  uint8_t raw[64];
  for (int i = 0; i < 64; ++i) raw[i] = screen->createRawPixel(RGB222(i & 3, i >> 2 & 3, i >> 4 & 3));
  for (int y = 0; y < 16; ++y) {
    uint8_t * line = screen->getScanline(y);
    for (int x = 0; x < 16; ++x) line[x ^ 2] = raw[63 - index[line[x ^ 2]]];
  }
}

static int next = 1;  // number of the next screenshot

static void captureTask(void *) {
  uint8_t * index = (uint8_t *)malloc(256);
  if (index) {
    rawIndex(index);
    if (lockCard) lockCard();
    mkdir(LOADER_DIR, 0777);
    mkdir(SHOTS_DIR, 0777);
    char path[64];
    struct stat st;
    // the next free number (counted from the last one, so a full folder is not read each time)
    for (; next < 10000; ++next) {
      snprintf(path, sizeof(path), SHOTS_DIR "/screen-%04d.bmp", next);
      if (stat(path, &st) != 0) break;
    }
    bool ok = next < 10000 && save(path, index);
    if (unlockCard) unlockCard();
    LOG("screenshot %s: %s, %dx%d, asked by %s, stack left %u", path + sizeof(SD_ROOT) - 1, ok ? "saved" : "FAILED",
        screen->getViewPortWidth(), screen->getViewPortHeight(), requestedBy,
        (unsigned)uxTaskGetStackHighWaterMark(nullptr));
    if (ok && !ending) {
      ++next;
      invertCorner(index);
      vTaskDelay(pdMS_TO_TICKS(250));
      invertCorner(index);
    }
    free(index);
  }
  busy = false;
  vTaskDelete(nullptr);
}

void captureLock(std::function<void()> lock, std::function<void()> unlock) {
  lockCard = lock;
  unlockCard = unlock;
}

void captureBegin(fabgl::VGAController * vga) { screen = vga; }

void captureEnd() {
  ending = true;
  // a screenshot takes well under a second (77 KB to the card); a card that stops answering is not
  // waited for longer
  for (int waited = 0; busy && waited < 3000; waited += 10) vTaskDelay(pdMS_TO_TICKS(10));
}
