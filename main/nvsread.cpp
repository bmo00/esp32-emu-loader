#include "nvsread.h"

#include <algorithm>
#include <map>
#include <stdio.h>
#include <string.h>

#include "sha256.h"

static constexpr uint32_t PAGE_SIZE = 4096;
static constexpr int ENTRY_SIZE = 32;
static constexpr int ENTRIES_PER_PAGE = 126;
static constexpr int FIRST_ENTRY = 64;  // page header (32 bytes) and the bitmap of entry states (32 bytes)
static constexpr uint32_t PAGE_UNUSED = 0xFFFFFFFF;
static constexpr int ENTRY_WRITTEN = 2;  // 2 bits per entry in the bitmap: 3 empty, 2 written, 0 erased

enum Type : uint8_t {
  U8 = 0x01,
  I8 = 0x11,
  U16 = 0x02,
  I16 = 0x12,
  U32 = 0x04,
  I32 = 0x14,
  U64 = 0x08,
  I64 = 0x18,
  STR = 0x21,
  BLOB = 0x41,
  BLOB_DATA = 0x42,
  BLOB_INDEX = 0x48,
};

static uint64_t little(const uint8_t * p, int bytes) {
  uint64_t v = 0;
  for (int i = bytes - 1; i >= 0; --i) v = v << 8 | p[i];
  return v;
}

static const char * typeName(uint8_t type) {
  switch (type) {
  case U8: return "u8";
  case I8: return "i8";
  case U16: return "u16";
  case I16: return "i16";
  case U32: return "u32";
  case I32: return "i32";
  case U64: return "u64";
  case I64: return "i64";
  case STR: return "str";
  default: return "blob";
  }
}

// The value of an integer entry as text: its size is the low nibble of the type, signed if 0x10 is set.
// Written by hand: the printf of the board (newlib-nano) has no %lld or %llu.
static std::string integer(uint8_t type, const uint8_t * data) {
  int bytes = type & 0x0F;
  uint64_t raw = little(data, bytes);
  bool negative = false;
  if (type & 0x10) {
    int shift = 64 - bytes * 8;
    int64_t value = (int64_t)(raw << shift) >> shift;
    negative = value < 0;
    raw = negative ? 0 - (uint64_t)value : (uint64_t)value;
  }
  std::string digits;
  do {
    digits.insert(digits.begin(), char('0' + raw % 10));
    raw /= 10;
  } while (raw);
  return negative ? "-" + digits : digits;
}

bool nvsSettings(NvsReader const & read, uint32_t size, std::vector<NvsSetting> & out) {
  out.clear();
  std::vector<uint8_t> page(PAGE_SIZE);
  std::map<uint8_t, std::string> spaces;              // namespace index -> name
  std::vector<std::pair<uint8_t, NvsSetting>> found;  // namespace index, setting
  // where the chunks of each blob are (offset, length), by index: read again at the end for their digest,
  // not kept (the pairings of Bluetooth and others did not fit in a board without PSRAM)
  std::map<std::pair<uint8_t, std::string>, std::map<uint8_t, std::pair<uint32_t, uint32_t>>> blobs;
  for (uint32_t start = 0; start + PAGE_SIZE <= size; start += PAGE_SIZE) {
    if (!read(start, page.data(), PAGE_SIZE)) return false;
    if (little(page.data(), 4) == PAGE_UNUSED) continue;
    const uint8_t * bitmap = page.data() + 32;
    for (int index = 0; index < ENTRIES_PER_PAGE;) {
      const uint8_t * entry = page.data() + FIRST_ENTRY + index * ENTRY_SIZE;
      int state = (bitmap[index / 4] >> ((index % 4) * 2)) & 3;
      int span = entry[2] ? entry[2] : 1;
      if (state != ENTRY_WRITTEN) {
        ++index;
        continue;
      }
      uint8_t space = entry[0], type = entry[1], chunk = entry[3];
      char keyText[17] = {};
      memcpy(keyText, entry + 8, 16);
      std::string key = keyText;
      const uint8_t * data = entry + 24;
      if (space == 0 && type == U8) {
        spaces[data[0]] = key;  // a namespace: its index is the value
      } else if (type == STR || type == BLOB_DATA) {
        uint32_t length = little(data, 2);
        uint32_t room = (ENTRIES_PER_PAGE - index - 1) * ENTRY_SIZE;
        if (type == STR) {
          std::string body((const char *)entry + ENTRY_SIZE, std::min(length, room));
          found.push_back({ space, { "", key, "str", body.substr(0, body.find('\0')) } });
        } else
          blobs[{ space, key }][chunk] = { start + FIRST_ENTRY + (index + 1) * ENTRY_SIZE, std::min(length, room) };
      } else if ((type & 0x0F) != 0 && (type & 0xE0) == 0) {
        found.push_back({ space, { "", key, typeName(type), integer(type, data) } });
      }
      index += span;
    }
  }
  for (auto const & b : blobs) {
    Sha256 sha;
    size_t length = 0;
    uint8_t piece[256];
    for (auto const & chunk : b.second)
      for (uint32_t done = 0; done < chunk.second.second;) {
        uint32_t n = std::min<uint32_t>(sizeof(piece), chunk.second.second - done);
        if (!read(chunk.second.first + done, piece, n)) return false;
        sha.update(piece, n);
        done += n;
        length += n;
      }
    uint8_t digest[32];
    sha.final(digest);
    char text[64];
    snprintf(text, sizeof(text), "%u bytes, sha256 %02x%02x%02x%02x%02x%02x", (unsigned)length, digest[0], digest[1],
             digest[2], digest[3], digest[4], digest[5]);
    found.push_back({ b.first.first, { "", b.first.second, "blob", text } });
  }
  out.reserve(found.size());
  for (auto & f : found) {
    auto name = spaces.find(f.first);
    f.second.space = name != spaces.end() ? name->second : std::to_string(f.first);
    out.push_back(std::move(f.second));
  }
  std::sort(out.begin(), out.end(), [](NvsSetting const & a, NvsSetting const & b) {
    return a.space != b.space ? a.space < b.space : a.key < b.key;
  });
  return true;
}
