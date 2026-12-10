#include "zxkeyboard.h"

#include <stdio.h>

#include "driver/gpio.h"
#include "driver/i2c.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "rom/ets_sys.h"

#include "input.h"

#define SR_CLK GPIO_NUM_0
#define SR_LOAD GPIO_NUM_26
#define SR_DATA GPIO_NUM_27
static const gpio_num_t COLUMNS[5] = { GPIO_NUM_3, GPIO_NUM_34, GPIO_NUM_35, GPIO_NUM_36, GPIO_NUM_39 };
// Shift register pattern of each half row, in the order of the ports (ESPectrum's ZXKeyb::process)
static const uint8_t ROW_PATTERN[8] = { 0xDF, 0xFB, 0xFD, 0xFE, 0xF7, 0xEF, 0xBF, 0x7F };

static ZxKind kind = ZX_SHIFT_REGISTER;

#define MCP_PORT I2C_NUM_1
static constexpr uint8_t MCP_ADDRESS = 0x20;
#define MCP_TIMEOUT pdMS_TO_TICKS(10)
static bool i2cReady = false;

static bool mcpWrite(uint8_t reg, uint8_t value) {
  uint8_t b[2] = { reg, value };
  return i2c_master_write_to_device(MCP_PORT, MCP_ADDRESS, b, 2, MCP_TIMEOUT) == ESP_OK;
}

void zxSetup(ZxKind k) {
  kind = k;
  if (k == ZX_SHIFT_REGISTER) {
    for (auto p : { SR_CLK, SR_LOAD, SR_DATA }) {
      gpio_reset_pin(p);
      gpio_set_direction(p, GPIO_MODE_OUTPUT);
    }
    for (auto p : COLUMNS) {
      gpio_reset_pin(p);
      gpio_set_direction(p, GPIO_MODE_INPUT);
    }
    return;
  }
  if (i2cReady) return;
  i2c_config_t c = {};
  c.mode = I2C_MODE_MASTER;
  c.sda_io_num = GPIO_NUM_27;
  c.scl_io_num = GPIO_NUM_0;
  c.sda_pullup_en = GPIO_PULLUP_ENABLE;
  c.scl_pullup_en = GPIO_PULLUP_ENABLE;
  c.master.clk_speed = 100000;
  i2cReady =
      i2c_param_config(MCP_PORT, &c) == ESP_OK && i2c_driver_install(MCP_PORT, I2C_MODE_MASTER, 0, 0, 0) == ESP_OK;
}

bool zxMcpFound() {
  // port A outputs (columns), port B inputs with pull-ups (half rows)
  return i2cReady && mcpWrite(0x00, 0x00) && mcpWrite(0x01, 0xFF) && mcpWrite(0x0C, 0x00) && mcpWrite(0x0D, 0xFF);
}

void zxRelease() {
  if (i2cReady) i2c_driver_delete(MCP_PORT);
  i2cReady = false;
  for (auto p : { SR_CLK, SR_LOAD, SR_DATA }) gpio_reset_pin(p);
}

// Port B with the given columns selected on port A (the register pointer moves on to GPIOB)
static bool mcpRead(uint8_t columns, uint8_t & rows) {
  uint8_t b[2] = { 0x12, columns };
  return i2c_master_write_read_device(MCP_PORT, MCP_ADDRESS, b, 2, &rows, 1, MCP_TIMEOUT) == ESP_OK;
}

static void putRows(uint8_t rows) {
  gpio_set_level(SR_LOAD, 0);
  for (int i = 0; i < 8; ++i) {
    gpio_set_level(SR_CLK, 0);
    gpio_set_level(SR_DATA, (rows & 0x80) != 0);
    ets_delay_us(1);
    gpio_set_level(SR_CLK, 1);
    rows <<= 1;
  }
  gpio_set_level(SR_LOAD, 1);
  ets_delay_us(2);
}

// Bit of port B that holds each half row, in the order of the ports
static const uint8_t MCP_ROW_BIT[8] = { 5, 2, 1, 0, 3, 4, 6, 7 };

void zxScan(uint8_t rows[8]) {
  if (kind == ZX_MCP23017) {
    for (int r = 0; r < 8; ++r) rows[r] = 0x1F;
    uint8_t any;
    if (!mcpRead(0x00, any) || any == 0xFF) return;  // no key down: one transfer instead of five
    for (int c = 0; c < 5; ++c) {
      uint8_t b;
      if (!mcpRead(~(1 << c) & 0x1F, b)) return;
      for (int r = 0; r < 8; ++r)
        if (!(b & (1 << MCP_ROW_BIT[r]))) rows[r] &= ~(1 << c);
    }
    return;
  }
  for (int r = 0; r < 8; ++r) {
    putRows(ROW_PATTERN[r]);
    uint8_t c = 0;
    for (int k = 0; k < 5; ++k) c |= gpio_get_level(COLUMNS[k]) << k;
    rows[r] = c;
  }
  putRows(0xFF);
}

std::string zxDump(uint8_t const rows[8]) {
  std::string s;
  char t[4];
  for (int r = 0; r < 8; ++r) {
    snprintf(t, sizeof(t), "%02x", rows[r]);
    s += (r ? " " : "") + std::string(t);
  }
  return s;
}

// Keys of each half row and column: plain character, character with SYMBOL SHIFT (red, 48K)
struct Key {
  char plain, symbol;
};
static const Key KEYS[8][5] = {
  { { 0, 0 }, { 'z', ':' }, { 'x', 0 }, { 'c', '?' }, { 'v', '/' } },  // CAPS Z X C V
  { { 'a', 0 }, { 's', 0 }, { 'd', 0 }, { 'f', 0 }, { 'g', 0 } },
  { { 'q', 0 }, { 'w', 0 }, { 'e', 0 }, { 'r', '<' }, { 't', '>' } },
  { { '1', '!' }, { '2', '@' }, { '3', '#' }, { '4', '$' }, { '5', '%' } },
  { { '0', '_' }, { '9', ')' }, { '8', '(' }, { '7', '\'' }, { '6', '&' } },
  { { 'p', '"' }, { 'o', ';' }, { 'i', 0 }, { 'u', 0 }, { 'y', 0 } },
  { { '\r', 0 }, { 'l', '=' }, { 'k', '+' }, { 'j', '-' }, { 'h', '^' } },  // ENTER L K J H
  { { ' ', 0 }, { 0, 0 }, { 'm', '.' }, { 'n', ',' }, { 'b', '*' } },       // SPACE SYMBOL M N B
};

static fabgl::VirtualKey vkOf(char c) {
  if (c >= 'a' && c <= 'z') return (fabgl::VirtualKey)(fabgl::VK_a + (c - 'a'));
  if (c >= 'A' && c <= 'Z') return (fabgl::VirtualKey)(fabgl::VK_A + (c - 'A'));
  if (c >= '0' && c <= '9') return (fabgl::VirtualKey)(fabgl::VK_0 + (c - '0'));
  if (c == '\r') return fabgl::VK_RETURN;
  if (c == ' ') return fabgl::VK_SPACE;
  return fabgl::VK_NONE;  // symbols: only their ASCII code
}

static fabgl::Keyboard * volatile target = nullptr;
static volatile bool stopping = false, stopped = true;

static void send(fabgl::VirtualKey vk, uint8_t ascii, bool down) {
  fabgl::VirtualKeyItem item = {};
  item.vk = vk;
  item.down = down;
  item.ASCII = ascii;
  inputKeyboardUsed();  // the screens name the keys of the keyboard again
  target->injectVirtualKey(item);
}

// What a key gives, with the shifts held at the moment it was pressed
static void translate(int r, int c, bool caps, bool sym, fabgl::VirtualKey & vk, uint8_t & ascii) {
  Key k = KEYS[r][c];
  vk = fabgl::VK_NONE;
  ascii = 0;
  if (caps) {
    if (r == 3 && c == 4) {
      vk = fabgl::VK_LEFT;
      return;
    }  // 5
    if (r == 4 && c == 4) {
      vk = fabgl::VK_DOWN;
      return;
    }  // 6
    if (r == 4 && c == 3) {
      vk = fabgl::VK_UP;
      return;
    }  // 7
    if (r == 4 && c == 2) {
      vk = fabgl::VK_RIGHT;
      return;
    }  // 8
    if (r == 4 && c == 0) {
      vk = fabgl::VK_BACKSPACE;
      ascii = 8;
      return;
    }  // DELETE
    if (r == 7 && c == 0) {
      vk = fabgl::VK_ESCAPE;
      ascii = 27;
      return;
    }  // BREAK
    if (r == 3 && c == 0) {
      vk = fabgl::VK_F1;
      return;
    }  // EDIT
  }
  if (sym) {
    if (!k.symbol) return;
    ascii = k.symbol;
    return;
  }
  char ch = k.plain;
  if (!ch) return;
  if (caps && ch >= 'a' && ch <= 'z') ch -= 32;
  vk = vkOf(ch);
  ascii = ch;
}

static void task(void *) {
  uint8_t last[8], now[8];
  for (auto & v : last) v = 0x1F;
  fabgl::VirtualKey held = fabgl::VK_NONE;  // arrow being repeated
  uint8_t heldAscii = 0;
  int64_t nextRepeat = 0;
  // what each key sent when pressed, to release the same one
  fabgl::VirtualKey sentVk[8][5] = {};
  uint8_t sentAscii[8][5] = {};
  while (!stopping) {
    zxScan(now);
    uint8_t again[8];
    vTaskDelay(pdMS_TO_TICKS(5));
    zxScan(again);  // the same twice: no bounces
    bool caps = !(now[0] & 1), sym = !(now[7] & 2);
    // EXTEND MODE (both shifts) is TAB
    static bool extend = false;
    bool both = caps && sym && !(again[0] & 1) && !(again[7] & 2);
    if (both != extend) {
      extend = both;
      send(fabgl::VK_TAB, 9, both);
    }
    for (int r = 0; r < 8; ++r) {
      uint8_t stable = now[r] | (again[r] ^ now[r]);  // a key counts as pressed only if both scans saw it
      uint8_t changed = stable ^ last[r];
      for (int c = 0; c < 5; ++c) {
        if (!(changed & (1 << c)) || (r == 0 && c == 0) || (r == 7 && c == 1)) continue;  // the shifts alone
        bool down = !(stable & (1 << c));
        if (down) {
          translate(r, c, caps, sym, sentVk[r][c], sentAscii[r][c]);
          if (sentVk[r][c] == fabgl::VK_NONE && !sentAscii[r][c]) continue;
          send(sentVk[r][c], sentAscii[r][c], true);
          bool arrow = sentVk[r][c] >= fabgl::VK_UP && sentVk[r][c] <= fabgl::VK_RIGHT;
          held = arrow ? sentVk[r][c] : fabgl::VK_NONE;
          heldAscii = 0;
          nextRepeat = esp_timer_get_time() + 500000;
        } else {
          if (sentVk[r][c] != fabgl::VK_NONE || sentAscii[r][c]) send(sentVk[r][c], sentAscii[r][c], false);
          if (held == sentVk[r][c]) held = fabgl::VK_NONE;
          sentVk[r][c] = fabgl::VK_NONE;
          sentAscii[r][c] = 0;
        }
      }
      last[r] = stable;
    }
    if (held != fabgl::VK_NONE && esp_timer_get_time() >= nextRepeat) {
      send(held, heldAscii, true);
      send(held, heldAscii, false);
      nextRepeat = esp_timer_get_time() + 100000;
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
  zxRelease();
  stopped = true;
  vTaskDelete(nullptr);
}

void zxStop() {
  if (stopped) return;
  stopping = true;
  while (!stopped) vTaskDelay(pdMS_TO_TICKS(5));
}

void zxStart(fabgl::Keyboard * keyboard, ZxKind k) {
  target = keyboard;
  stopping = false;
  stopped = false;
  zxSetup(k);
  if (k == ZX_MCP23017) zxMcpFound();                                     // directions and pull-ups
  xTaskCreatePinnedToCore(task, "zxkeyb", 2304, nullptr, 5, nullptr, 1);  // it uses 1.3 KB (logMemory)
}
