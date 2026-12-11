#include "input.h"

#include <atomic>
#include <stdio.h>
#include <string.h>

#include "driver/rtc_io.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "soc/rtc_cntl_reg.h"

#include "capture.h"
#include "esp32/ulp.h"
#include "hid.h"

static fabgl::Keyboard * port0 = nullptr;  // port 0: its queue is the one the screens read
static std::atomic<int> seen(0);
static std::atomic<bool> padLast(false);
static std::atomic<bool> keyboard(false);
static std::atomic<int> padPorts(0);
static bool port1Free = false, port1Started = false;
// The screen shown, for what the buttons do (pad.h), and what sent the last button
static std::atomic<int> padScreen(PADSCREEN_OTHER), padKind(PADKIND_NONE);

void inputPadScreen(PadScreen screen) { padScreen = screen; }
PadKind inputPadKind() { return (PadKind)(int)padKind; }

static fabgl::VirtualKey keyOf(PadKey key) {
  switch (key) {
  case PADKEY_LEFT: return fabgl::VK_LEFT;
  case PADKEY_RIGHT: return fabgl::VK_RIGHT;
  case PADKEY_UP: return fabgl::VK_UP;
  case PADKEY_DOWN: return fabgl::VK_DOWN;
  case PADKEY_ENTER: return fabgl::VK_RETURN;
  case PADKEY_ESCAPE: return fabgl::VK_ESCAPE;
  case PADKEY_OPTIONS: return fabgl::VK_O;
  case PADKEY_WIFI: return fabgl::VK_W;
  case PADKEY_SCREENSHOT: return fabgl::VK_PRINTSCREEN;
  case PADKEY_VIDEO: return fabgl::VK_V;
  case PADKEY_FILTER: return fabgl::VK_F;
  case PADKEY_BLUETOOTH: return fabgl::VK_B;
  case PADKEY_VERSIONS: return fabgl::VK_U;
  case PADKEY_NETWORKS: return fabgl::VK_N;
  default: return fabgl::VK_NONE;
  }
}

// A joystick key of FabGL (patches/fabgl-keyboard-joystick.patch) as the key of the screens; other
// keys as they are. Runs in the task of a keyboard: no logging here (small stack, card access).
static fabgl::VirtualKey translateKey(fabgl::VirtualKey vk);

// Print Screen (keyboard, or Z of a joystick): a screenshot, never a key for the screens. The log says
// what asked for it: the code a DB9 adapter sent (0x40 + the button, 12 for each joystick)
static fabgl::VirtualKey translate(fabgl::VirtualKey vk, bool down) {
  fabgl::VirtualKey k = translateKey(vk);
  if (k != fabgl::VK_PRINTSCREEN) return k;
  if (down) {
    char from[48] = "PS/2 keyboard";
    if (vk >= fabgl::VK_JOY1LEFT && vk <= fabgl::VK_JOY2Z) {
      int n = vk - fabgl::VK_JOY1LEFT;
      snprintf(from, sizeof(from), "DB9 joystick %d, code 0x%02x (%s)", n / PAD_BUTTONS + 1, 0x40 + n,
               padButtonName((PadButton)(n % PAD_BUTTONS)));
    }
    captureRequest(from);
  }
  return fabgl::VK_NONE;
}

static fabgl::VirtualKey translateKey(fabgl::VirtualKey vk) {
  if (vk < fabgl::VK_JOY1LEFT || vk > fabgl::VK_JOY2Z) {
    if (vk != fabgl::VK_NONE) {
      padLast = false;
      keyboard = true;
    }
    return vk;
  }
  int n = vk - fabgl::VK_JOY1LEFT;
  seen |= 1 << (n / PAD_BUTTONS);
  padLast = true;
  padKind = PADKIND_DB9;
  return keyOf(padKey((PadButton)(n % PAD_BUTTONS), PADKIND_DB9, (PadScreen)(int)padScreen));
}

static char padFrom[2][48] = { "Bluetooth pad 1", "Bluetooth pad 2" };

void inputPadFrom(int pad, const char * from) {
  if (pad >= 0 && pad <= 1) strlcpy(padFrom[pad], from, sizeof(padFrom[pad]));
}

void inputPadButton(int pad, PadButton b, bool down) {
  if (pad < 0 || pad > 1 || !port0) return;
  seen |= 1 << pad;
  padLast = true;
  padKind = PADKIND_BLUETOOTH;
  fabgl::VirtualKey vk = keyOf(padKey(b, PADKIND_BLUETOOTH, (PadScreen)(int)padScreen));
  if (vk == fabgl::VK_PRINTSCREEN) {
    if (down) captureRequest(padFrom[pad]);
  } else if (vk != fabgl::VK_NONE)
    port0->injectVirtualKey(vk, down);
}

// --- Bluetooth keyboard (bt.cpp): HID usage codes to the keys of FabGL

static fabgl::VirtualKey hidKey(uint8_t u, bool shift) {
  using namespace fabgl;
  if (u >= 0x04 && u <= 0x1D) return (VirtualKey)((shift ? VK_A : VK_a) + (u - 0x04));
  if (u >= 0x1E && u <= 0x26) return (VirtualKey)(VK_1 + (u - 0x1E));
  if (u >= 0x3A && u <= 0x45) return (VirtualKey)(VK_F1 + (u - 0x3A));
  if (u >= 0x59 && u <= 0x61) return (VirtualKey)(VK_KP_1 + (u - 0x59));
  switch (u) {
  case 0x27: return VK_0;
  case 0x28: return VK_RETURN;
  case 0x29: return VK_ESCAPE;
  case 0x2A: return VK_BACKSPACE;
  case 0x2B: return VK_TAB;
  case 0x2C: return VK_SPACE;
  case 0x2D: return VK_MINUS;
  case 0x2E: return VK_EQUALS;
  case 0x2F: return VK_LEFTBRACKET;
  case 0x30: return VK_RIGHTBRACKET;
  case 0x31: return VK_BACKSLASH;
  case 0x33: return VK_SEMICOLON;
  case 0x34: return VK_QUOTE;
  case 0x35: return VK_GRAVEACCENT;
  case 0x36: return VK_COMMA;
  case 0x37: return VK_PERIOD;
  case 0x38: return VK_SLASH;
  case 0x39: return VK_CAPSLOCK;
  case 0x46: return VK_PRINTSCREEN;
  case 0x47: return VK_SCROLLLOCK;
  case 0x48: return VK_PAUSE;
  case 0x49: return VK_INSERT;
  case 0x4A: return VK_HOME;
  case 0x4B: return VK_PAGEUP;
  case 0x4C: return VK_DELETE;
  case 0x4D: return VK_END;
  case 0x4E: return VK_PAGEDOWN;
  case 0x4F: return VK_RIGHT;
  case 0x50: return VK_LEFT;
  case 0x51: return VK_DOWN;
  case 0x52: return VK_UP;
  case 0x53: return VK_NUMLOCK;
  case 0x54: return VK_KP_DIVIDE;
  case 0x55: return VK_KP_MULTIPLY;
  case 0x56: return VK_KP_MINUS;
  case 0x57: return VK_KP_PLUS;
  case 0x58: return VK_KP_ENTER;
  case 0x62: return VK_KP_0;
  case 0x63: return VK_KP_PERIOD;
  case 0x65: return VK_APPLICATION;
  case 0xE0: return VK_LCTRL;
  case 0xE1: return VK_LSHIFT;
  case 0xE2: return VK_LALT;
  case 0xE3: return VK_LGUI;
  case 0xE4: return VK_RCTRL;
  case 0xE5: return VK_RSHIFT;
  case 0xE6: return VK_RALT;
  case 0xE7: return VK_RGUI;
  default: return VK_NONE;
  }
}

static HidReport hidLast;
// The key each usage down went down as, to let the same one go up (shift may have changed since)
static struct {
  uint8_t usage;
  uint16_t vk;
} hidDown[HID_MAX_KEYS + 8];
static_assert(fabgl::VK_LAST < 65536, "keys in 16 bits");

void inputHidKeys(uint8_t modifiers, const uint8_t * keys, int count) {
  HidReport now;
  if (!port0 || !hidReport(modifiers, keys, count, now)) return;
  bool shift = now.modifiers & (1 << (HID_LEFT_SHIFT - 0xE0) | 1 << (HID_RIGHT_SHIFT - 0xE0));
  hidChanges(hidLast, now, [&](uint8_t usage, bool down) {
    fabgl::VirtualKey vk = fabgl::VK_NONE;
    if (down) {
      vk = hidKey(usage, shift);
      for (auto & d : hidDown)
        if (!d.usage) {
          d.usage = usage;
          d.vk = vk;
          break;
        }
    } else
      for (auto & d : hidDown)
        if (d.usage == usage) {
          vk = (fabgl::VirtualKey)d.vk;
          d.usage = 0;
          break;
        }
    if (vk == fabgl::VK_NONE) return;
    padLast = false;
    keyboard = true;
    if (vk == fabgl::VK_PRINTSCREEN) {
      if (down) captureRequest("Bluetooth keyboard");
    } else
      port0->injectVirtualKey(vk, down);
  });
  hidLast = now;
}

int inputPads() { return seen; }
bool inputKeyboard() { return keyboard; }
bool inputPadLast() { return padLast; }
void inputKeyboardUsed() { padLast = false; }

// The keyboard of port 1 answers its reset slowly or never (a DB9 adapter does not): started apart, so
// the screens do not wait for it
static void port1Task(void * p) {
  fabgl::Keyboard * second = (fabgl::Keyboard *)p;
  // its keys go to the queue of port 0; nothing is kept in its own
  second->onVirtualKey = [](fabgl::VirtualKey * vk, bool down) {
    if (*vk >= fabgl::VK_JOY1LEFT && *vk <= fabgl::VK_JOY2Z) padPorts |= 2;
    fabgl::VirtualKey k = translate(*vk, down);
    if (k != fabgl::VK_NONE && port0) port0->injectVirtualKey(k, down);
    *vk = fabgl::VK_NONE;
  };
  second->begin(true, false, 1);
  if (second->isKeyboardAvailable()) keyboard = true;  // a keyboard, not a DB9 adapter: it answered
  vTaskDelete(nullptr);
}

void inputBegin(fabgl::PS2Controller & ps2, BoardInfo const & board) {
  // GPIO 26/27 hold the membrane on ESPectrum boards and the MCP23017 (27) on ESPectrum+
  bool port1 = port1Free = !board.zxKeyboard && !board.mcpKeyboard;
  if (port1)
    ps2.begin(GPIO_NUM_33, GPIO_NUM_32, GPIO_NUM_26, GPIO_NUM_27);
  else
    ps2.begin(GPIO_NUM_33, GPIO_NUM_32);
  port0 = new fabgl::Keyboard;
  ps2.setKeyboard(port0);
  port0->onVirtualKey = [](fabgl::VirtualKey * vk, bool down) {
    if (*vk >= fabgl::VK_JOY1LEFT && *vk <= fabgl::VK_JOY2Z) padPorts |= 1;
    *vk = translate(*vk, down);
  };
  port0->begin(true, true, 0);
  if (port0->isKeyboardAvailable()) keyboard = true;
}

void inputStartPort1() {
  if (!port1Free || port1Started) return;
  port1Started = true;
  xTaskCreate(port1Task, "port1", 3072, new fabgl::Keyboard, 5, nullptr);
}

void inputStop() {
  // the coprocessor fetches its instructions from RTC slow memory: with a HALT in every word of its
  // reserved part (program and data), the program running stops at its next step
  static constexpr uint32_t ULP_HALT = 0xB0000000;  // the word of I_HALT()
  CLEAR_PERI_REG_MASK(RTC_CNTL_STATE0_REG, RTC_CNTL_ULP_CP_SLP_TIMER_EN);
  for (int i = 0; i < CONFIG_ESP32_ULP_COPROC_RESERVE_MEM / 4; ++i) RTC_SLOW_MEM[i] = ULP_HALT;
  for (gpio_num_t pin : { GPIO_NUM_33, GPIO_NUM_32, GPIO_NUM_26, GPIO_NUM_27 })
    if (rtc_gpio_is_valid_gpio(pin)) rtc_gpio_deinit(pin);
}

int inputPadPorts() { return padPorts; }
