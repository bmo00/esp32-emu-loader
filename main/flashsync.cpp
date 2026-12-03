#include "flashsync.h"
#include <stdlib.h>
#include <string.h>

#define SECTOR 4096u
#define BLOCK (16u * SECTOR)
#define BLOCK_ERASE_FROM 4  // sectors needing erase in a block before erasing the whole block

static uint8_t src[SECTOR], cur[SECTOR];

enum State { SAME, WRITE, ERASE };

static bool allErased(const uint8_t * d, uint32_t n) {
  for (uint32_t i = 0; i < n; ++i) if (d[i] != 0xFF) return false;
  return true;
}

// NOR flash writes can only clear bits
static bool writable(const uint8_t * flash, const uint8_t * data, uint32_t n) {
  for (uint32_t i = 0; i < n; ++i) if ((flash[i] & data[i]) != data[i]) return false;
  return true;
}

SyncResult flashSync(FlashIo const & flash, uint32_t len, Reader const & source,
                     Progress const & progress, SyncStats & stats) {
  if (len > flash.size) return SYNC_FLASH_ERROR;
  // the whole block of the source in memory: read once, in order (seeking back on a FAT file is
  // slow). Without memory, each sector is read again when it is written.
  uint8_t * whole = (uint8_t *) malloc(BLOCK);
  auto sourceAt = [&](uint32_t block, uint32_t o, uint8_t * out, uint32_t n) -> bool {
    if (!whole) return source(o, out, n);
    memcpy(out, whole + (o - block), n);
    return true;
  };
  SyncResult result = SYNC_OK;
  int shown = -1;
  for (uint32_t block = 0; block < len && result == SYNC_OK; block += BLOCK) {
    if (whole && !source(block, whole, block + BLOCK < len ? BLOCK : len - block)) { result = SYNC_SOURCE_ERROR; break; }
    State state[16];
    int toErase = 0;
    uint32_t end = block + BLOCK < len ? block + BLOCK : len;
    for (uint32_t o = block; o < end; o += SECTOR) {
      uint32_t n = end - o < SECTOR ? end - o : SECTOR;
      if (!sourceAt(block, o, src, n)) { result = SYNC_SOURCE_ERROR; break; }
      if (!flash.read(o, cur, n)) { result = SYNC_FLASH_ERROR; break; }
      State & s = state[(o - block) / SECTOR];
      s = memcmp(src, cur, n) == 0 ? SAME : writable(cur, src, n) ? WRITE : ERASE;
      toErase += s == ERASE;
    }
    if (result != SYNC_OK) break;
    bool wholeBlock = toErase >= BLOCK_ERASE_FROM && block + BLOCK <= flash.size;
    if (wholeBlock) {
      if (!flash.erase(block, BLOCK)) { result = SYNC_FLASH_ERROR; break; }
      ++stats.blocksErased;
    }
    for (uint32_t o = block; o < end; o += SECTOR) {
      uint32_t n = end - o < SECTOR ? end - o : SECTOR;
      State s = state[(o - block) / SECTOR];
      if (s == SAME && !wholeBlock) { ++stats.same; continue; }
      if (s == ERASE && !wholeBlock) {
        if (!flash.erase(o, SECTOR)) { result = SYNC_FLASH_ERROR; break; }
        ++stats.sectorsErased;
      }
      if (!sourceAt(block, o, src, n)) { result = SYNC_SOURCE_ERROR; break; }
      // after an erase the flash holds 0xFF: nothing to write for erased data
      bool erased = wholeBlock || s == ERASE;
      if (!(erased && allErased(src, n))) {
        if (!flash.write(o, src, n)) { result = SYNC_FLASH_ERROR; break; }
      }
      ++stats.written;
    }
    int pc = (int)((uint64_t)end * 100 / len);
    if (pc != shown) progress(shown = pc);
  }
  free(whole);
  if (len == 0) progress(100);
  return result;
}
