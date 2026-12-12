#include "flashsync.h"

#include <stdlib.h>
#include <string.h>

static constexpr uint32_t SECTOR = 4096;
static constexpr uint32_t BLOCK = 16 * SECTOR;
static constexpr uint32_t BLOCK_ERASE_FROM =
    4;  // sectors of the image left after a block start to erase the whole block

static bool allErased(const uint8_t * d, uint32_t n) {
  for (uint32_t i = 0; i < n; ++i)
    if (d[i] != 0xFF) return false;
  return true;
}

// NOR flash writes can only clear bits
static bool writable(const uint8_t * flash, const uint8_t * data, uint32_t n) {
  for (uint32_t i = 0; i < n; ++i)
    if ((flash[i] & data[i]) != data[i]) return false;
  return true;
}

static SyncResult run(FlashIo const & flash, uint32_t len, Reader const & source, Progress const & progress,
                      SyncStats & stats, uint8_t * src, uint8_t * cur);

SyncResult flashSync(FlashIo const & flash, uint32_t len, Reader const & source, Progress const & progress,
                     SyncStats & stats) {
  if (len > flash.size) return SYNC_FLASH_ERROR;
  // two sectors, only while it runs
  uint8_t *src = (uint8_t *)malloc(2 * SECTOR), *cur = src + SECTOR;
  if (!src) return SYNC_SOURCE_ERROR;
  SyncResult r = run(flash, len, source, progress, stats, src, cur);
  free(src);
  return r;
}

static SyncResult run(FlashIo const & flash, uint32_t len, Reader const & source, Progress const & progress,
                      SyncStats & stats, uint8_t * src, uint8_t * cur) {
  int shown = -1;
  uint32_t erasedUntil = 0;  // end of the last block erased whole: its sectors hold 0xFF
  for (uint32_t o = 0; o < len; o += SECTOR) {
    uint32_t n = len - o < SECTOR ? len - o : SECTOR;
    if (!source(o, src, n)) return SYNC_SOURCE_ERROR;
    bool erased = o < erasedUntil;
    if (!erased) {
      if (!flash.read(o, cur, n)) return SYNC_FLASH_ERROR;
      if (memcmp(src, cur, n) == 0) {
        ++stats.same;
        goto next;
      }
      if (!writable(cur, src, n)) {
        bool blockStart = o % BLOCK == 0 && o + BLOCK <= flash.size && len - o > BLOCK_ERASE_FROM * SECTOR;
        if (blockStart) {
          if (!flash.erase(o, BLOCK)) return SYNC_FLASH_ERROR;
          ++stats.blocksErased;
          erasedUntil = o + BLOCK;
        } else {
          if (!flash.erase(o, SECTOR)) return SYNC_FLASH_ERROR;
          ++stats.sectorsErased;
        }
        erased = true;
      }
    }
    // after an erase the flash holds 0xFF: nothing to write for erased data
    if (!(erased && allErased(src, n))) {
      if (!flash.write(o, src, n)) return SYNC_FLASH_ERROR;
    }
    ++stats.written;
  next:
    int pc = (int)((uint64_t)(o + n) * 100 / len);
    if (pc != shown) progress(shown = pc);
  }
  if (len == 0) progress(100);
  return SYNC_OK;
}
