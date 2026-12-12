// Joysticks (game pads) on the screens of the menu and the WiFi mode. Plain C++, tested on the PC.
// Every source reports the buttons of pad 1 or 2: today a DB9 adapter (DB9 to PS/2: ESPjoy or others) on a PS/2
// port (input.h) and Bluetooth pads (bt.h). A button becomes the key of what it does on the screen shown
// (padKey), so the screens get the keys they already know:
//                  DB9 (Mega Drive)                      Bluetooth
//   menu           A boot  B video  START options        A boot  B video  START options  SELECT WiFi
//                  MODE WiFi  Y Bluetooth  Z filter      Y Bluetooth  X filter
//   WiFi mode      A versions  B back  MODE networks     A versions  B back  SELECT networks
//   other screens  A yes  B back  START, MODE as keys    A, X yes  B, Y back  START, SELECT as keys
//   everywhere     D-pad: arrows  C: screenshot          D-pad or stick: arrows  CAPTURE: screenshot
#pragma once
#include <stdint.h>

enum PadButton {
  PAD_LEFT,
  PAD_RIGHT,
  PAD_UP,
  PAD_DOWN,
  PAD_START,
  PAD_MODE,
  PAD_A,
  PAD_B,
  PAD_C,
  PAD_X,
  PAD_Y,
  PAD_Z,
  PAD_BUTTONS
};
// What a pad is, for its mark at the foot of the screens: a joystick on a DB9 adapter (Atari type, until
// a button only a Mega Drive pad has arrives: A, START, MODE, X, Y or Z), a Mega Drive pad on it, or a
// Bluetooth pad
enum PadType { PADTYPE_NONE, PADTYPE_ATARI, PADTYPE_MEGADRIVE, PADTYPE_BLUETOOTH };
// Whether a button of a DB9 adapter tells a Mega Drive pad (the adapter reads A, START and the buttons of 6
// only from one)
inline bool megaDriveButton(PadButton b) {
  return b == PAD_A || b == PAD_START || b == PAD_MODE || b == PAD_X || b == PAD_Y || b == PAD_Z;
}

// What a button does on the screens: the key of that on the keyboard
enum PadKey {
  PADKEY_NONE,
  PADKEY_LEFT,
  PADKEY_RIGHT,
  PADKEY_UP,
  PADKEY_DOWN,
  PADKEY_ENTER,
  PADKEY_ESCAPE,
  PADKEY_OPTIONS,     // O
  PADKEY_WIFI,        // W
  PADKEY_SCREENSHOT,  // Print Screen
  PADKEY_VIDEO,       // V
  PADKEY_FILTER,      // F
  PADKEY_BLUETOOTH,   // B
  PADKEY_VERSIONS,    // U, in the WiFi mode
  PADKEY_NETWORKS     // N, in the WiFi mode
};
// Where the buttons are: the menu, the screen of the WiFi mode, or any other screen
enum PadScreen { PADSCREEN_OTHER, PADSCREEN_MENU, PADSCREEN_WIFI };
// What sent them: a pad of Mega Drive on a DB9 adapter (its buttons named as on it), a Bluetooth pad, or
// a joystick of Atari type on a DB9 adapter (two fire buttons, B and C of the adapter, named 1 and 2:
// a DB9 pad is taken for one until a button only a Mega Drive pad has arrives)
enum PadKind { PADKIND_NONE, PADKIND_DB9, PADKIND_BLUETOOTH, PADKIND_ATARI };

// In the names of buttons: arrows, drawn as such by the screens (Screen::text)
#define PAD_ARROW_UP "\x01"
#define PAD_ARROW_DOWN "\x02"
#define PAD_ARROW_LEFT "\x03"
#define PAD_ARROW_RIGHT "\x04"

PadKey padKey(PadButton b, PadKind kind, PadScreen screen);
// A joystick of Atari type has only two buttons: fire 2 held with a direction does what the others do
// (the menu: up WiFi, down video, left filter, right Bluetooth; the WiFi mode: up networks), and with fire
// 1 the screenshot (PADKEY_SCREENSHOT for PAD_B)
PadKey padAtariCombo(PadButton b, PadScreen screen);
// The button that does a key on a screen, as the pad names it ("A", "MODE", "SELECT"...), for the texts
// that say which to press; nullptr if none does
const char * padButtonFor(PadKey key, PadKind kind, PadScreen screen);
const char * padButtonName(PadButton b);  // for the log: "left", "A"...

// DB9 adapters (the codes of ESPectrum): scancodes 0xE2 0x40..0x57 (0xE2 0xF0 code when released), 12 buttons of pad 1, then 12
// of pad 2, in PadButton order. pad: 0 or 1. false if the code is not a joystick one.
bool espjoyButton(uint8_t code, int & pad, PadButton & button);

// A Bluetooth pad as Bluepad32 reports it, as a mask of PadButton bits (1 << PAD_LEFT...):
//   dpad: up 1, down 2, right 4, left 8; the left stick (axis -512..511) counts as the D-pad past
//     half its travel
//   buttons: A 1 (the lower one), B 2 (right), X 4 (left), Y 8 (upper)
//   misc: system 1, select 2 (MODE: WiFi), start 4 (START: options), capture 8 (Z: screenshot)
uint16_t btPadMask(uint8_t dpad, uint16_t buttons, uint8_t misc, int axisX, int axisY);
