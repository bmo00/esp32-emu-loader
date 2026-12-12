// Firmware images as plain .bin files or as .bin entries of a .zip (stored or deflated).
// Reading is fastest forwards: a compressed entry is decompressed as it is read, and going back
// starts it again. Plain C++ and stdio; the inflate code is the copy of miniz in ESP-IDF.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string>
#include <vector>

struct ZipEntry {
  std::string name;  // full name inside the zip
  uint16_t method;   // 0 stored, 8 deflate
  uint16_t flags;
  uint32_t compressed, size, localHeader, crc;
};

// Entries of a zip, from its central directory. False if it is not a zip that can be read.
bool zipEntries(std::string const & path, std::vector<ZipEntry> & entries);
// Offset of the end of central directory record (searched backwards in small pieces, so it needs
// little memory), -1 if there is none. The record is copied to eocd.
long zipEnd(FILE * f, long size, uint8_t eocd[22]);
// True for the entries the loader can read: stored or deflate, not encrypted
bool zipSupported(ZipEntry const & e);

class BinFile {
public:
  BinFile() {}
  ~BinFile() { close(); }
  // Entry empty: a plain file
  bool open(std::string const & path, std::string const & entry = "");
  // After a failed open: the zip entry is in a form this loader cannot read (encrypted, other
  // compression), not a read error or a lack of memory, which may not happen again
  bool unsupported = false;
  bool noMemory = false;  // after a failed open: no memory to unzip now (it may be there later)
  void close();
  uint32_t size() const { return length; }
  bool read(uint32_t offset, void * out, uint32_t n);

private:
  BinFile(BinFile const &);
  bool restart();
  bool produce();  // decompresses the next piece into the window

  FILE * file = nullptr;
  uint32_t length = 0, start = 0;  // uncompressed size, offset of the data in the file
  bool deflated = false;
  uint32_t compressed = 0, consumed = 0;
  // Deflate state, allocated only for compressed entries
  struct Inflate;
  Inflate * z = nullptr;
  uint32_t position = 0;            // uncompressed offset of the first byte in 'ready'
  const uint8_t * ready = nullptr;  // decompressed bytes not delivered yet
  size_t readyLength = 0;
};
