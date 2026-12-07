// Makes a region of flash equal to a source, touching only what differs. The source is read once,
// forwards, one 4 KB sector at a time (a compressed image is decompressed as it is read).
// Sectors that already match are skipped; when the first sector of a 64 KB block needs erasing the
// whole block is erased, otherwise single sectors are. Plain C++, tested on the PC (tests/).
#pragma once
#include <functional>
#include <stdint.h>

#include "store.h"

struct FlashIo {
  uint32_t size;  // partition size, a multiple of 4 KB
  std::function<bool(uint32_t offset, void * data, uint32_t len)> read;
  std::function<bool(uint32_t offset, uint32_t len)> erase;  // 4 KB aligned
  std::function<bool(uint32_t offset, const void * data, uint32_t len)> write;
};

struct SyncStats {
  uint32_t same = 0;           // sectors left untouched
  uint32_t written = 0;        // sectors written
  uint32_t blocksErased = 0;   // 64 KB erases
  uint32_t sectorsErased = 0;  // 4 KB erases
};

enum SyncResult { SYNC_OK, SYNC_SOURCE_ERROR, SYNC_FLASH_ERROR };

// Bytes from len to the end of the last sector are left undefined.
SyncResult flashSync(FlashIo const & flash, uint32_t len, Reader const & source, Progress const & progress,
                     SyncStats & stats);
