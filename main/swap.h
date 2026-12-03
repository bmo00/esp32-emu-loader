// Firmware swapping: save settings, flash from SD, restore settings.
#pragma once
#include <string>
#include "catalog.h"
#include "i18n.h"

struct SwapUi {
  virtual void step(Str s) = 0;
  virtual void progress(int percent) = 0;
  // asks whether the settings of another version must be copied
  virtual bool confirmCopy(std::string const & fromId) = 0;
  virtual bool confirm(Str question) = 0;
  // shows a message for a moment
  virtual void notice(Str s) = 0;
};

struct Failure {
  Str message;
  std::string detail;  // file or error code, shown under the message
};
inline bool failed(Failure const & f) { return f.message != S_COUNT; }  // S_COUNT: no error

// Id of the firmware currently in the emulator slot, empty if none
std::string loadedId();

// Deletes the saved settings of a version (not a saved firmware).
Failure resetSettings(Version const & version);

// Boots the given firmware. Only returns on failure.
// videoMode: loader mode to set in the emulator settings, -1 to leave them alone.
Failure launch(Version const & version, SwapUi & ui, int videoMode);
