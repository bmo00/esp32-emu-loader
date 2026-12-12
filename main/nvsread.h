// Reads the settings in an NVS partition of ESP-IDF, from the partition in the flash or from a copy:
// the nvs.bin the loader saves for each version (store.h). For the web page, which shows them and
// compares two of them. Only reads: the values of blobs are not given (the Bluetooth pairings of
// the emulators are among them, with secret keys), only their size and the start of their SHA-256.
// Plain C++, tested on the PC (tests/).
#pragma once
#include <functional>
#include <stdint.h>
#include <string>
#include <vector>

struct NvsSetting {
  std::string space;  // namespace
  std::string key;
  std::string type;   // u8, i8, u16, i16, u32, i32, u64, i64, str or blob
  std::string value;  // as text; for a blob: "<size> bytes, sha256 <12 hex digits>"
};

// Reads `length` bytes at `offset` of the partition; false on error.
typedef std::function<bool(uint32_t offset, uint8_t * data, uint32_t length)> NvsReader;

// The settings written in a partition of `size` bytes, sorted by namespace and key; false if a page
// could not be read. Pages that are not NVS pages give nothing.
bool nvsSettings(NvsReader const & read, uint32_t size, std::vector<NvsSetting> & out);
