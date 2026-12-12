// Firmware swapping: save settings, flash from SD, restore settings.
#pragma once
#include <string>
#include <vector>

#include "esp_err.h"

#include "catalog.h"
#include "i18n.h"
#include "video.h"

struct SwapUi {
  // A step, with a line under it saying what it works on
  virtual void step(Str s, std::string const & detail = "") = 0;
  virtual const char * translate(Str s) = 0;  // in the language of the screen
  virtual void progress(int percent) = 0;
  // Asks whether the settings of another version must be copied
  virtual bool confirmCopy(std::string const & fromId) = 0;
  virtual bool confirm(Str question) = 0;
  // Shows a message for a moment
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

// A new version of the loader (UPDATE_BIN) cannot be written over the one running: it goes through
// the emulator slot.
//   1. the version running, from the loader partition (the WiFi mode, or the menu): saves the settings
//      of the emulator loaded, notes it down, flashes UPDATE_BIN into esp0 and starts it from there
//   2. the new version, running from esp0: copies itself to the loader partition, makes it the boot
//      partition again and restarts (to the WiFi mode if NETWORK_START is there)
//   3. at its start, the new version flashes the emulator noted down again (restoreAfterUpdate)
// A power cut during 2 leaves esp0 complete: the bootloader starts it when the loader partition
// does not hold a valid app, and 2 runs again.
// A new version that does not come to step 2 (it does not start) is given up after two tries
// (update.tries); the bootloader also goes back to the loader partition after a few failed starts.
// Call at start-up with the screen ready. Returns when there is nothing to install (no file, the
// same build, or a file that is not a loader for this partition table, which is removed) or on
// failure.
Failure updateLoader(SwapUi & ui);
// A loader update is waiting (update.bin on the card) or half done (this loader runs from esp0): the
// menu does it before reading the card
bool loaderUpdatePending();

// NVS editor of the web page (nvsedit.h). A change to the settings of the emulator loaded, written
// into the NVS partition now; the partition is copied first (nvsUndo puts that copy back).
struct NvsEdit;
esp_err_t nvsWriteEdits(std::vector<NvsEdit> const & edits);
bool nvsUndoAvailable();
bool nvsUndo();
// Where the pending changes of the copy saved for a version are kept
std::string nvsEditsPath(std::string const & id);

// What the loader writes into the settings of the emulator before booting it
struct LaunchSettings {
  int videoMode = -1;           // the mode of the menu (video_sync), -1 none
  BootKeys keys;                // held in the menu: they win over videoMode
  int compositeSync = -1;       // csync of the menu in a CRT mode (video_sync), -1 none
  bool joystick = false;        // turn on the DB9 adapter or mouse where one was found (joystick_sync)
  bool bluetooth = false;       // the pairings to ESPectrum and MSPX (bluetooth_share)
  bool resetButtonOff = false;  // its hardware reset button setting to 0 (reset_button_off)
  bool boardSync = false;       // the emulator told the board it runs on (board_sync)
  bool startMsgOff = false;     // the emulator without its start message (start_msg_off)
  bool easterEggs = false;      // its easter egg unlocked, if it keeps one (easter_eggs)
  // Called once every question is answered, before the flash and the settings are written: the menu
  // stops Bluetooth then, not before (a question could not be answered with a Bluetooth pad)
  void (*quiet)() = nullptr;
};

// Boots the given firmware. Only returns on failure. start: false flashes it (and writes its
// settings) without starting it: NO_FAILURE when done.
Failure launch(Version const & version, SwapUi & ui, LaunchSettings const & settings, bool start = true);
// True when the version is the one in the emulator slot and its file has not changed: launch() starts
// it without reading the file
bool inEmulatorSlot(Version const & version);
// After an update: flashes again the emulator that was loaded when it started, with its settings, so
// it stays loaded (the update used its place). NO_FAILURE when there was none, or it is not on the card.
Failure restoreAfterUpdate(SwapUi & ui, LaunchSettings const & settings);
bool restoreAfterUpdatePending();  // there is an emulator to put back
// Namespace of the settings of the version now in the flash (its id); null if none or not known
const char * emulatorSpace(std::string const & id);
