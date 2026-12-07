#include "logger.h"

#include <stdarg.h>
#include <stdio.h>
#include <sys/stat.h>

#include "esp_timer.h"

#include "catalog.h"

#define LOG_FILE SD_ROOT "/loader.log"
#define OLD_FILE SD_ROOT "/loader.old.log"
static constexpr long LOG_LIMIT = 64 * 1024;

static bool toCard = false;
static void (*lockCard)() = nullptr;
static void (*unlockCard)() = nullptr;

void logToCard(bool enabled) { toCard = enabled; }
void logCardLock(void (*lock)(), void (*unlock)()) {
  lockCard = lock;
  unlockCard = unlock;
}

void logf_(const char * format, ...) {
  char line[200];
  va_list args;
  va_start(args, format);
  vsnprintf(line, sizeof(line), format, args);
  va_end(args);
  printf("loader: %s\n", line);
  if (!toCard) return;
  if (lockCard) lockCard();
  struct stat st;
  if (stat(LOG_FILE, &st) == 0 && st.st_size > LOG_LIMIT) {
    remove(OLD_FILE);
    rename(LOG_FILE, OLD_FILE);
  }
  // opened and closed every time: the board can be reset at any moment
  FILE * f = fopen(LOG_FILE, "ab");
  if (f) {
    fprintf(f, "%8d ms  %s\r\n", (int)(esp_timer_get_time() / 1000), line);
    fclose(f);
  }
  if (unlockCard) unlockCard();
}
