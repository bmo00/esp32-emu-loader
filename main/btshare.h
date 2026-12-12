// Bluetooth pairings shared with ESPectrum 1.5, which runs the same Bluepad32 (4.2.0) and BTstack
// (1.6.2): the same records, kept by BTstack in the NVS namespace "BTstack" of each side (the loader:
// its partition ldrnvs; ESPectrum: the partition nvs). The board has one Bluetooth address, so a
// pad paired on one side works on the other with the same key. Plain C++, tested on the PC; bt.cpp
// reads and writes the NVS.
//   when ESPectrum is booted: its records become those of the loader (a pad or keyboard forgotten
//     here is forgotten there); its free slots (btGP1MAC, btGP2MAC, btKbdMAC) take the pads and
//     the keyboard that have none
//   when the loader starts after ESPectrum ran: its records become those of ESPectrum, the newest
//     ones that fit (4 devices); its keyboard is known by btKbdMAC
#pragma once
#include <stdint.h>
#include <string>
#include <vector>

enum {
  BT_LINK_KEY_SIZE = 32,  // link_key_nvm_t: seq_nr, address, key, type (classic pads)
  BT_LE_ENTRY_SIZE = 60,  // le_device_db_entry_t without signed writes (BLE pads)
  BT_SM_KEY_SIZE = 16,    // SMIR, SMER: the identity keys of the board for BLE
  BT_ROOM = 4             // pads, link keys and LE entries the loader keeps (btstack_config.h)
};

struct BtRecord {
  char kind = 0;     // 'L' link key, 'D' LE device
  uint32_t seq = 0;  // order of storing, per side: the newest is the highest
  uint8_t addr[6] = {};
  std::vector<uint8_t> data;  // as stored
};

// Key of a record in NVS: the tag in 8 hex digits ("42544C03" is 'B' 'T' 'L' 3); false for others
bool btTagKey(const char * key, char & kind, int & index);
std::string btKeyName(char kind, int index);
// A record from what NVS holds; false if it is not one of this BTstack (size)
bool btRecord(char kind, const uint8_t * data, size_t size, BtRecord & r);
// The newest records of each kind, up to room, newest first, numbered again from 1 by age
std::vector<BtRecord> btKeep(std::vector<BtRecord> records, int room);
// Without the records of an address
std::vector<BtRecord> btWithout(std::vector<BtRecord> records, const uint8_t addr[6]);

// Whether the pairings go to an emulator image, from the features found in it (catalog.h;
// -1 not read yet): none; its BTstack records; those and its joystick slots (btGP1MAC...). An image
// not read yet: ESPectrum gets both, as before the features were read, others nothing.
enum { BT_SHARE_NONE, BT_SHARE_KEYS, BT_SHARE_SLOTS };
int btShareWith(std::string const & emulator, int features);

// Addresses as ESPectrum writes them: "00:1A:2B:3C:4D:5E"
std::string btMacText(const uint8_t addr[6]);
bool btMacParse(std::string const & text, uint8_t addr[6]);
// The slots of ESPectrum 1.5 for Bluetooth devices: 0 btGP1MAC, 1 btGP2MAC, 2 btKbdMAC, 3 btMouseMAC
enum { BT_SLOTS = 4 };
// The slots of ESPectrum for the records it gets. The joystick
// slots take the pads as the loader numbers them, by pairing order (`order`, addresses as text, the
// first paired first, with or without a record (Wii pads have none); devices only in the records after
// them, newest first). The keyboard slot keeps its device
// while it is among the records, else takes a keyboard of the list `keyboards`; the mouse slot the same
// with `mice`. A keyboard or a mouse never goes into a joystick slot.
void btSlots(std::string slot[BT_SLOTS], std::vector<BtRecord> const & records,
             std::vector<std::string> const & keyboards, std::vector<std::string> const & mice,
             std::vector<std::string> const & order);
