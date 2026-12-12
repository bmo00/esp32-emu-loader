// The last fault of the loader, kept on the card for the web page: where it was (the addresses of
// fault.h), in which build and part, and how many there were since it was deleted. Plain C++, tested on
// the PC (tests/).
#pragma once
#include <string>

#include "catalog.h"

#define FAULT_FILE LOADER_DIR "/fault.txt"

struct FaultInfo {
  std::string version;  // of the loader that stopped
  std::string elf;      // the first 8 bytes of the SHA-256 of its ELF, in hex: which debug-<version>.zip
  std::string where;    // "menu" or "wifi"
  int reason = 0;       // reset reason (esp_system.h): 4 panic, 5-7 watchdogs
  std::string trace;    // "core 0, exception 4, at 40081c65 ..." (faultReport)
  int count = 0;        // faults since the file was deleted, this one included
};

// The text of the file, and the file read back; false if it is not one
std::string faultText(FaultInfo const & f);
bool faultParse(std::string const & text, FaultInfo & out);

// At start-up, after a fault: written to the card, counted after the one before. False if not written
bool faultSave(FaultInfo f, std::string const & path = FAULT_FILE);
// The last fault on the card; false if there is none
bool faultLoad(FaultInfo & out, std::string const & path = FAULT_FILE);
// At start-up (where: "menu" or "wifi"): the fault that restarted the loader, if any, to the log and to
// the card
void faultAtStart(const char * where);
