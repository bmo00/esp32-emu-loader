#include "input.h"

#include <atomic>
#include <stdio.h>
#include <string.h>

#include "driver/rtc_io.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "soc/rtc_cntl_reg.h"

#include "capture.h"
#include "esp32/ulp.h"
#include "hid.h"
#include "logger.h"

static fabgl::Keyboard * port0 = nullptr;  // port 0: its queue is the one the screens read
static std::atomic<int> seen(0);
static std::atomic<bool> padLast(false);
static std::atomic<bool> keyboard(false);
static std::atomic<int> padPorts(0);
// PS/2 mice: bit 0 port 0, bit 1 port 1 (they answer the reset, and Identify as mice)
static std::atomic<int> mousePorts(0);
static std::atomic<int> padTypes(0), megaDrive(0);  // inputPadTypes; pads of a DB9 adapter known as Mega Drive

static void padType(int pad, PadType type) {
  int shift = 4 * pad;
  padTypes = (padTypes & ~(15 << shift)) | type << shift;
}
static std::atomic<bool> port1Keyboard(false);  // the device of port 1 is a keyboard
static fabgl::Keyboard * port1Dev = nullptr;
// What answers on each PS/2 port (PS2Device::probe): -2 not known yet, -1 nothing (or a DB9 adapter,
// which answers nothing), 0 a keyboard, 1 a mouse
static std::atomic<int> portKind[2] = { { -2 }, { -2 } };
static std::atomic<bool> watching(false);
static bool startingKey(int p, fabgl::Keyboard * dev, fabgl::VirtualKey vk);
static bool port0Answered = false, port0Checked = false;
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
// A joystick of Atari type (a DB9 pad before a button only a Mega Drive pad has): fire 2 held is a shift.
// With a direction or fire 1 it does what that combination does (padAtariCombo), and the direction or
// fire 1 do nothing else; let go alone, it does its own key (padKey).
static bool atariHeld[2], atariUsed[2];
static fabgl::VirtualKey atari(int pad, PadButton b, bool down, fabgl::VirtualKey key) {
  PadScreen screen = (PadScreen)(int)padScreen;
  auto press = [](fabgl::VirtualKey vk) {
    if (vk == fabgl::VK_NONE || !port0) return;
    port0->injectVirtualKey(vk, true);
    port0->injectVirtualKey(vk, false);
  };
  if (b == PAD_C) {
    if (down) {
      atariHeld[pad] = true;
      atariUsed[pad] = false;
    } else {
      if (atariHeld[pad] && !atariUsed[pad]) press(key);
      atariHeld[pad] = false;
    }
    return fabgl::VK_NONE;
  }
  if (!atariHeld[pad]) return key;
  if (down) {
    atariUsed[pad] = true;
    PadKey k = padAtariCombo(b, screen);
    if (k == PADKEY_SCREENSHOT) {
      char from[32];
      snprintf(from, sizeof(from), "DB9 joystick %d, 2+1", pad + 1);
      captureRequest(from);
    } else
      press(keyOf(k));
  }
  return fabgl::VK_NONE;
}

static fabgl::VirtualKey translate(fabgl::VirtualKey vk, bool down) {
  fabgl::VirtualKey k = translateKey(vk);  // a joystick: marks the pad, and what it is
  if (vk >= fabgl::VK_JOY1LEFT && vk <= fabgl::VK_JOY2Z) {
    int n = vk - fabgl::VK_JOY1LEFT, pad = n / PAD_BUTTONS;
    if (!(megaDrive >> pad & 1)) return atari(pad, (PadButton)(n % PAD_BUTTONS), down, k);
  }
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
  int pad = n / PAD_BUTTONS;
  seen |= 1 << pad;
  if (megaDriveButton((PadButton)(n % PAD_BUTTONS))) megaDrive |= 1 << pad;
  padType(pad, megaDrive >> pad & 1 ? PADTYPE_MEGADRIVE : PADTYPE_ATARI);
  padLast = true;
  padKind = megaDrive >> pad & 1 ? PADKIND_DB9 : PADKIND_ATARI;
  return keyOf(padKey((PadButton)(n % PAD_BUTTONS), (PadKind)(int)padKind, (PadScreen)(int)padScreen));
}

static char padFrom[2][48] = { "Bluetooth pad 1", "Bluetooth pad 2" };

void inputPadFrom(int pad, const char * from) {
  if (pad >= 0 && pad <= 1) strlcpy(padFrom[pad], from, sizeof(padFrom[pad]));
}

void inputPadButton(int pad, PadButton b, bool down) {
  if (pad < 0 || pad > 1 || !port0) return;
  seen |= 1 << pad;
  padType(pad, PADTYPE_BLUETOOTH);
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
int inputPadTypes() { return padTypes; }
bool inputKeyboard() { return keyboard; }
bool inputPadLast() { return padLast; }
void inputKeyboardUsed() { padLast = false; }

// The keyboard of port 1 answers its reset slowly or never (a DB9 adapter does not): started apart, so
// the screens do not wait for it
static void port1Task(void * p) {
  fabgl::Keyboard * second = (fabgl::Keyboard *)p;
  // its keys go to the queue of port 0; nothing is kept in its own
  second->onVirtualKey = [](fabgl::VirtualKey * vk, bool down) {
    if (*vk >= fabgl::VK_JOY1LEFT && *vk <= fabgl::VK_JOY2Z)
      padPorts |= 2;
    else if (*vk != fabgl::VK_NONE && startingKey(1, port1Dev, *vk)) {
      *vk = fabgl::VK_NONE;
      return;
    }
    fabgl::VirtualKey k = translate(*vk, down);
    if (k != fabgl::VK_NONE && port0) port0->injectVirtualKey(k, down);
    *vk = fabgl::VK_NONE;
  };
  second->begin(true, false, 1);
  // what answered: a keyboard, or a mouse (its reports stay off); a DB9 adapter does not answer
  int kind = -1;
  if (second->isKeyboardAvailable()) {
    if (second->isMouse()) {
      mousePorts |= 2;
      kind = 1;
    } else {
      keyboard = port1Keyboard = true;
      kind = 0;
    }
  }
  port1Dev = second;
  portKind[1] = kind;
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
    if (*vk >= fabgl::VK_JOY1LEFT && *vk <= fabgl::VK_JOY2Z)
      padPorts |= 1;
    else if (*vk != fabgl::VK_NONE && startingKey(0, port0, *vk)) {
      *vk = fabgl::VK_NONE;
      return;
    }
    *vk = translate(*vk, down);
  };
  port0->begin(true, true, 0);
  // a mouse answers the reset too: told apart later (inputCheckMouse), not to touch the boot keys
  if ((port0Answered = port0->isKeyboardAvailable())) keyboard = true;
}

// A device plugged in (its self test passed) sends for some seconds what is not keys: a DB9 adapter
// starting, keys before the loader knows what it is. Those keys are left out, so that an adapter is
// not taken for a keyboard.
static bool startingKey(int p, fabgl::Keyboard * dev, fabgl::VirtualKey vk) {
  int64_t at = dev ? dev->selfTestTime() : 0;
  return at && esp_timer_get_time() - at <= 3000000 && portKind[p] < 0;
}

// A device came, went or changed on a port: the marks follow it. A keyboard or a mouse where a DB9
// adapter was takes its place (one device a port): its joysticks go.
static void portChanged(int p, int was, int now) {
  static const char * const NAME[] = { "nothing", "a keyboard", "a mouse" };
  LOG("PS/2 port %d: %s, was %s", p, NAME[now + 1], was < -1 ? "not known" : NAME[was + 1]);
  portKind[p] = now;
  if (now == 1)
    mousePorts |= 1 << p;
  else
    mousePorts &= ~(1 << p);
  if (now == 0)
    keyboard = true;
  else if (was == 0)
    keyboard = portKind[1 - p] == 0;
  if (p == 1) port1Keyboard = now == 0;
  if (now >= 0 && (padPorts >> p & 1)) {
    padPorts &= ~(1 << p);
    for (int pad = 0; pad < 2; ++pad) {
      int type = padTypes >> (4 * pad) & 15;
      if (type == PADTYPE_ATARI || type == PADTYPE_MEGADRIVE) {
        seen &= ~(1 << pad);
        padTypes &= ~(15 << (4 * pad));
        megaDrive &= ~(1 << pad);
      }
    }
  }
}

// Asks the ports with a keyboard or a mouse, now and then, whether it is still there: a keyboard by its
// echo (its keys are not stopped), a mouse by what it is; twice without an answer before taking it for
// gone. A port with nothing (or a DB9 adapter) is asked only when a device plugged in there.
static void watchTask(void *) {
  int silent[2] = { 0, 0 };
  int64_t next[2] = { 0, 0 };
  while (watching) {
    vTaskDelay(pdMS_TO_TICKS(250));
    int64_t now = esp_timer_get_time() / 1000;
    for (int p = 0; p < 2 && watching; ++p) {
      fabgl::Keyboard * dev = p ? port1Dev : port0;
      int was = portKind[p];
      if (!dev || was < -1) continue;
      int kind;
      if (was == -1) {
        // nothing there, or a DB9 adapter: never asked (an adapter does not read commands, and cannot
        // send its buttons while one waits). A mouse plugged in says it is one (PS2Device::plugged) and
        // is asked. Keys do not tell a keyboard from an adapter (it may send arrows): a keyboard plugged
        // in shows with its keys (inputKeyboard), and is not asked whether it is still there.
        int plug = dev->plugged();
        if (plug) LOG("PS/2 port %d: %s plugged in", p, plug == 2 ? "a mouse" : "a device");
        if (plug != 2) continue;
        vTaskDelay(pdMS_TO_TICKS(300));  // the mouse gets ready
        kind = dev->probe();
      } else {
        if (now < next[p]) continue;
        next[p] = now + 1500;
        kind = was == 0 && dev->echo() ? 0 : dev->probe();
      }
      if (kind == -1 && was >= 0 && ++silent[p] < 2) continue;
      silent[p] = 0;
      if (kind != was) portChanged(p, was, kind);
    }
  }
  vTaskDelete(nullptr);
}

bool inputCheckMouse() {
  if (port0Checked) return false;
  port0Checked = true;
  bool mouse = port0Answered && port0->isMouse();
  portKind[0] = !port0Answered ? -1 : mouse ? 1 : 0;
  // from now on, devices are seen coming and going
  if (!watching.exchange(true)) xTaskCreate(watchTask, "ps2watch", 3072, nullptr, 3, nullptr);
  if (!mouse) return false;
  mousePorts |= 1;
  keyboard = port1Keyboard.load();  // the answer of port 0 was not a keyboard
  return true;
}

// A pad of Bluetooth (bt.cpp) went: its mark too
void inputPadGone(int pad) {
  if (pad < 0 || pad > 1 || (padTypes >> (4 * pad) & 15) != PADTYPE_BLUETOOTH) return;
  seen &= ~(1 << pad);
  padTypes &= ~(15 << (4 * pad));
}

int inputMousePorts() { return mousePorts; }

void inputStartPort1() {
  if (!port1Free || port1Started) return;
  port1Started = true;
  xTaskCreate(port1Task, "port1", 3072, new fabgl::Keyboard, 5, nullptr);
}

void inputStop() {
  watching = false;  // the ports are the emulator's from now on
  // the coprocessor fetches its instructions from RTC slow memory: with a HALT in every word of its
  // reserved part (program and data), the program running stops at its next step
  static constexpr uint32_t ULP_HALT = 0xB0000000;  // the word of I_HALT()
  CLEAR_PERI_REG_MASK(RTC_CNTL_STATE0_REG, RTC_CNTL_ULP_CP_SLP_TIMER_EN);
  for (int i = 0; i < CONFIG_ESP32_ULP_COPROC_RESERVE_MEM / 4; ++i) RTC_SLOW_MEM[i] = ULP_HALT;
  for (gpio_num_t pin : { GPIO_NUM_33, GPIO_NUM_32, GPIO_NUM_26, GPIO_NUM_27 })
    if (rtc_gpio_is_valid_gpio(pin)) rtc_gpio_deinit(pin);
}

int inputPadPorts() { return padPorts; }
