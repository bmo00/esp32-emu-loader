// Changes to the settings of the emulators made from the web page (NVS editor).
// A change to the emulator loaded goes to the NVS partition at once (swap.h). A change to the copy
// saved for another version is kept as pending in a text file next to that copy, and written into
// the partition the next time that version is loaded, after its settings are restored.
// Plain C++, tested on the PC (tests/): the parts that write the partition are in swap.cpp.
#pragma once
#include <string>
#include <vector>

#include "nvsread.h"

struct NvsEdit {
  bool erase;         // remove the key; otherwise set it
  std::string space;  // namespace
  std::string key;
  std::string type;   // u8, i8, u16, i16, u32, i32 or str (sets only)
  std::string value;  // as text
};

// Checks a change: names of 1 to 15 characters, a known type, a number in the range of its type, a
// text without tabs or line ends (up to 255 bytes). Normalises numbers ("007" -> "7").
// Empty if it is right, else what is wrong: "space", "key", "type" or "value".
std::string nvsEditCheck(NvsEdit & e);

// Changes as text, one per line: "set" or "erase", namespace, key, type, value, separated by tabs
// (the pending file, and the body of a save from the web page). False at the first line that is
// wrong, with what is wrong in `bad` (as nvsEditCheck, or "line").
bool nvsEditsParse(std::string const & text, std::vector<NvsEdit> & out, std::string & bad);

// The pending changes of a saved copy (one per key, in the order made); empty if there are none.
std::vector<NvsEdit> nvsEditsRead(std::string const & path);
// Adds changes, replacing earlier ones of the same keys; false if the file cannot be written.
bool nvsEditsAdd(std::string const & path, std::vector<NvsEdit> const & add);
// Removes the pending change of a key, or all of them when key is empty (the file goes away).
bool nvsEditsForget(std::string const & path, std::string const & space, std::string const & key);

// The settings as they will be once the changes are written; pending[i] tells which ones changed.
void nvsEditsOverlay(std::vector<NvsSetting> & settings, std::vector<NvsEdit> const & edits,
                     std::vector<bool> & pending);
