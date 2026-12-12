#include "pad.h"

PadKey padKey(PadButton b, PadKind kind, PadScreen screen) {
  switch (b) {
  case PAD_LEFT: return PADKEY_LEFT;
  case PAD_RIGHT: return PADKEY_RIGHT;
  case PAD_UP: return PADKEY_UP;
  case PAD_DOWN: return PADKEY_DOWN;
  default: break;
  }
  if (kind == PADKIND_ATARI) {
    // fire 1 does what A does, fire 2 options in the menu and back elsewhere
    if (b == PAD_B) return screen == PADSCREEN_WIFI ? PADKEY_VERSIONS : PADKEY_ENTER;
    if (b == PAD_C) return screen == PADSCREEN_MENU ? PADKEY_OPTIONS : PADKEY_ESCAPE;
    return PADKEY_NONE;
  }
  bool db9 = kind != PADKIND_BLUETOOTH;
  // the screenshot everywhere: C of a DB9 joystick (Z filters in the menu), CAPTURE of a Bluetooth pad
  if (b == (db9 ? PAD_C : PAD_Z)) return PADKEY_SCREENSHOT;
  switch (screen) {
  case PADSCREEN_MENU:
    switch (b) {
    case PAD_A: return PADKEY_ENTER;
    case PAD_B: return PADKEY_VIDEO;
    case PAD_START: return PADKEY_OPTIONS;
    case PAD_MODE: return PADKEY_WIFI;
    case PAD_Y: return PADKEY_BLUETOOTH;
    case PAD_Z: return db9 ? PADKEY_FILTER : PADKEY_NONE;
    case PAD_X: return db9 ? PADKEY_NONE : PADKEY_FILTER;  // X sits over A on a DB9 pad of 6 buttons
    default: return PADKEY_NONE;
    }
  case PADSCREEN_WIFI:
    switch (b) {
    case PAD_A: return PADKEY_VERSIONS;
    case PAD_B: return PADKEY_ESCAPE;
    case PAD_MODE: return PADKEY_NETWORKS;
    default: return PADKEY_NONE;
    }
  default:
    switch (b) {
    case PAD_A: return PADKEY_ENTER;
    case PAD_B: return PADKEY_ESCAPE;
    case PAD_START: return PADKEY_OPTIONS;
    case PAD_MODE: return PADKEY_WIFI;
    case PAD_X: return db9 ? PADKEY_NONE : PADKEY_ENTER;
    case PAD_Y: return db9 ? PADKEY_NONE : PADKEY_ESCAPE;
    default: return PADKEY_NONE;
    }
  }
}

PadKey padAtariCombo(PadButton b, PadScreen screen) {
  if (b == PAD_B) return PADKEY_SCREENSHOT;
  if (screen == PADSCREEN_MENU) switch (b) {
    case PAD_UP: return PADKEY_WIFI;
    case PAD_DOWN: return PADKEY_VIDEO;
    case PAD_LEFT: return PADKEY_FILTER;
    case PAD_RIGHT: return PADKEY_BLUETOOTH;
    default: return PADKEY_NONE;
    }
  if (screen == PADSCREEN_WIFI && b == PAD_UP) return PADKEY_NETWORKS;
  return PADKEY_NONE;
}

const char * padButtonFor(PadKey key, PadKind kind, PadScreen screen) {
  if (kind == PADKIND_ATARI) {
    if (padKey(PAD_B, kind, screen) == key) return "1";
    if (padKey(PAD_C, kind, screen) == key) return "2";
    static const struct {
      PadButton b;
      const char * name;
    } COMBO[] = { { PAD_UP, "2+" PAD_ARROW_UP },
                  { PAD_DOWN, "2+" PAD_ARROW_DOWN },
                  { PAD_LEFT, "2+" PAD_ARROW_LEFT },
                  { PAD_RIGHT, "2+" PAD_ARROW_RIGHT },
                  { PAD_B, "2+1" } };
    for (auto const & c : COMBO)
      if (padAtariCombo(c.b, screen) == key) return c.name;
    return nullptr;
  }
  static const char * const DB9[PAD_BUTTONS] = { "", "", "", "", "START", "MODE", "A", "B", "C", "X", "Y", "Z" };
  static const char * const BT[PAD_BUTTONS] = { "", "", "", "", "START", "SELECT", "A", "B", "C", "X", "Y", "CAPTURE" };
  bool db9 = kind != PADKIND_BLUETOOTH;
  for (int b = PAD_START; b < PAD_BUTTONS; ++b)
    if (padKey((PadButton)b, kind, screen) == key && (db9 || b != PAD_C)) return db9 ? DB9[b] : BT[b];
  return nullptr;
}

const char * padButtonName(PadButton b) {
  static const char * const NAMES[PAD_BUTTONS] = { "left", "right", "up", "down", "start", "mode",
                                                   "A",    "B",     "C",  "X",    "Y",     "Z" };
  return b >= 0 && b < PAD_BUTTONS ? NAMES[b] : "?";
}

bool espjoyButton(uint8_t code, int & pad, PadButton & button) {
  if (code < 0x40 || code >= 0x40 + 2 * PAD_BUTTONS) return false;
  pad = (code - 0x40) / PAD_BUTTONS;
  button = (PadButton)((code - 0x40) % PAD_BUTTONS);
  return true;
}

uint16_t btPadMask(uint8_t dpad, uint16_t buttons, uint8_t misc, int axisX, int axisY) {
  const int HALF = 256;
  uint16_t m = 0;
  if ((dpad & 1) || axisY < -HALF) m |= 1 << PAD_UP;
  if ((dpad & 2) || axisY > HALF) m |= 1 << PAD_DOWN;
  if ((dpad & 4) || axisX > HALF) m |= 1 << PAD_RIGHT;
  if ((dpad & 8) || axisX < -HALF) m |= 1 << PAD_LEFT;
  if (buttons & 1) m |= 1 << PAD_A;
  if (buttons & 2) m |= 1 << PAD_B;
  if (buttons & 4) m |= 1 << PAD_X;
  if (buttons & 8) m |= 1 << PAD_Y;
  if (misc & 2) m |= 1 << PAD_MODE;
  if (misc & 4) m |= 1 << PAD_START;
  if (misc & 8) m |= 1 << PAD_Z;
  return m;
}
