// Bluetooth pads in the menu: the controller of ESP-IDF with BTstack and Bluepad32 as the host
// (components/btstack and components/bluepad32, tools/get_components.sh).
// Pads (two) and a keyboard, whose keys go to the menu as those of a PS/2 one.
// Only on boards with PSRAM and only in the menu: everywhere else it is never started and its
// memory goes back to the heap. A pad is accepted while pairing (the Bluetooth screen) or when it
// was paired before; its buttons arrive as those of pad 1 or 2 (pad.h, inputPadButton).
// The pairings live in the NVS partition of the loader (ldrnvs), not in the settings of the
// emulator loaded.
#pragma once
#include <stdint.h>
#include <string>

enum BtStatus {
  BT_OFF,     // turned off (bluetooth=off in loader.ini), or stopped to flash an emulator
  BT_FAILED,  // the last start with Bluetooth ended in a crash: left off for this one
  BT_STARTING,
  BT_ON
};

enum { BT_PADS_MAX = 4, BT_NAME_CHARS = 24 };
enum { BT_SEAT_KEYBOARD = 2 };
// What a device of the list is. A mouse is only for the emulators (ESPectrum 1.5): paired here, it is
// let go at once and never takes a place of the menu
enum { BT_KIND_PAD, BT_KIND_KEYBOARD, BT_KIND_MOUSE };
struct BtPad {
  uint8_t addr[6];
  char name[BT_NAME_CHARS + 1];
  int seat;       // connected: pad 0 or 1, or BT_SEAT_KEYBOARD; -1 when it is not
  bool keyboard;  // a keyboard (known once it connected here, or from ESPectrum)
  bool mouse;     // a mouse, for the emulators
  int battery;    // percent in steps of 10 while connected, -1 when not known
};

// Once, at start-up. wanted: bluetooth=on and this is the menu. Without PSRAM, or when not wanted,
// the memory kept for Bluetooth is given back for good (until the next restart). emulator: the
// namespace of the emulator in the flash when the pairings are shared (btshare.h), or null: if it
// got them at its last boot (loaded: the id of the version in the flash), the pairings it has now
// become those of the loader.
void bluetoothBegin(bool wanted, const char * emulator, std::string const & loaded);
// Before booting an emulator with Bluetooth (Bluetooth stopped): it gets the pairings of the
// loader; slots: its free joystick and keyboard slots take those devices too (ESPectrum 1.5)
// (space: its namespace in the partition nvs)
void bluetoothShareToEmulator(const char * space, bool slots, bool scanOnBoot, std::string const & id);
// On a board without PSRAM: nothing is shared, and the Bluetooth of the emulator (BTMode, and its scan
// on boot) is turned off where the loader turned it on. Every image with Bluetooth needs PSRAM
// (tools/firmware.db): there it would not start anyway
void bluetoothOffInEmulator(const char * space);
// An emulator without them is booted: nothing to take back from it
void bluetoothShareCleared();
BtStatus bluetoothStatus();
// The pads paired, connected or not; returns how many
int bluetoothPads(BtPad out[BT_PADS_MAX]);
// Changes when a pad connects, leaves, is paired or forgotten, or the status changes
int bluetoothRevision();
// pairing: for some seconds any pad that is found is accepted and remembered; it ends by itself
// when one is, or with bluetoothPair(false)
void bluetoothPair(bool on);
int bluetoothPairingLeft();  // seconds left of the pairing, 0 when not pairing
// Disconnects the pad and deletes its keys
void bluetoothForget(const uint8_t addr[6]);
// Disconnects the pads and turns the radio off, before flashing or restarting; Bluetooth stays off
// until the next start. Returns whether it was running.
bool bluetoothStop();
