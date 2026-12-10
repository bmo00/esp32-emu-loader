#include "board.h"

#include <stdio.h>

#include "driver/gpio.h"
#include "esp_flash.h"
#include "esp_heap_caps.h"
#include "esp_spi_flash.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "rom/ets_sys.h"

#include "sdkconfig.h"
#include "zxkeyboard.h"

void silenceAudio() {
  gpio_reset_pin(GPIO_NUM_25);
  gpio_set_pull_mode(GPIO_NUM_25, GPIO_FLOATING);
  gpio_set_direction(GPIO_NUM_25, GPIO_MODE_OUTPUT);
  gpio_set_level(GPIO_NUM_25, 0);
}

BoardInfo detectBoard() {
  BoardInfo b;
  esp_chip_info_t chip;
  esp_chip_info(&chip);
  b.chipRevision = chip.revision;
#ifdef CONFIG_ESP32_SPIRAM_SUPPORT
  b.psramKB = heap_caps_get_total_size(MALLOC_CAP_SPIRAM) / 1024;
#endif
  uint32_t id = 0;
  if (esp_flash_read_id(nullptr, &id) == ESP_OK) b.flashId = id;

  zxSetup(ZX_SHIFT_REGISTER);
  uint8_t none[8];
  zxScan(none);  // leaves every row high
  // high for about 1 ms, so an audio signal on the same pins is not taken for the keyboard
  bool c34 = true, c39 = true;
  for (int i = 0; i < 20; ++i) {
    if (!gpio_get_level(GPIO_NUM_34)) c34 = false;
    if (!gpio_get_level(GPIO_NUM_39)) c39 = false;
    ets_delay_us(50);
  }
  bool c35 = gpio_get_level(GPIO_NUM_35);
  b.columns = (c34 ? 1 : 0) | (c35 ? 2 : 0) | (c39 ? 4 : 0);
  b.zxKeyboard = c34 && c35 && c39;
  if (!b.zxKeyboard) {
    // GPIO 27 and 0 are also the I2C bus of the keyboard expander of the ESPectrum+
    zxSetup(ZX_MCP23017);
    b.mcpKeyboard = zxMcpFound();
  }
  zxScan(b.rows);  // every half row, for the log
  // the pins go back to how they were: GPIO 26 and 27 are also the second PS/2 port
  if (!b.zxKeyboard && !b.mcpKeyboard) zxRelease();
  return b;
}

// RobGo-RG+: with GPIO 27 pulled low, a clock shows on GPIO 2 (3 rising edges within 3 ms), as
// ESPectrum checks it. Not used where GPIO 2 is the card (TTGO VGA32).
static bool clockOnGpio2() {
  const gpio_num_t IN = GPIO_NUM_2, ENABLE = GPIO_NUM_27;
  gpio_reset_pin(IN);
  gpio_set_direction(IN, GPIO_MODE_INPUT);
  gpio_set_pull_mode(IN, GPIO_PULLUP_ONLY);
  gpio_reset_pin(ENABLE);
  gpio_set_level(ENABLE, 1);
  gpio_set_direction(ENABLE, GPIO_MODE_INPUT_OUTPUT_OD);
  ets_delay_us(100);
  bool clock = false;
  if (gpio_get_level(IN)) {
    gpio_set_level(ENABLE, 0);
    int64_t until = esp_timer_get_time() + 1000000;
    while (gpio_get_level(IN) && esp_timer_get_time() < until) {}
    if (!gpio_get_level(IN)) {
      int edges = 0, last = 0;
      until = esp_timer_get_time() + 3000;
      while (edges < 3 && esp_timer_get_time() < until) {
        int level = gpio_get_level(IN);
        if (level && !last) ++edges;
        last = level;
      }
      clock = edges >= 3;
    }
  }
  gpio_set_level(ENABLE, 1);
  gpio_reset_pin(ENABLE);
  gpio_reset_pin(IN);
  return clock;
}

void classifyBoard(BoardInfo & b) {
  if (b.mcpKeyboard)
    b.board = BOARD_ESPECTRUM_PLUS;
  else if (b.sdMiso == 35)
    b.board = (b.clockOnGpio2 = clockOnGpio2()) ? BOARD_ROBGO_RG_PLUS : BOARD_OLIMEX;
  else if (b.zxKeyboard)
    b.board = BOARD_ESPECTRUM;
  else if (b.sdMiso == 2 || b.chipRevision < 3)
    b.board = BOARD_TTGO_VGA32;
  else
    b.board = (b.clockOnGpio2 = clockOnGpio2()) ? BOARD_ROBGO_RG_PLUS : BOARD_OLIMEX;
}

const char * boardName(BoardInfo const & b) {
  switch (b.board) {
  case BOARD_TTGO_VGA32: return "Lilygo TTGO VGA32";
  case BOARD_OLIMEX: return "Olimex ESP32-SBC-FabGL";
  case BOARD_ESPECTRUM: return b.psramKB < 0 ? "ESPectrum" : b.psramKB ? "ESPectrum (PSRAM)" : "ESPectrum (No PSRAM)";
  case BOARD_ESPECTRUM_PLUS: return "ESPectrum+";
  case BOARD_ROBGO_RG_PLUS: return "RobGo-RG+";
  default: return nullptr;
  }
}

const char * boardShortName(Board b) {
  switch (b) {
  case BOARD_TTGO_VGA32: return "TTGO VGA32";
  case BOARD_OLIMEX: return "Olimex SBC";
  case BOARD_ESPECTRUM: return "ESPectrum";
  case BOARD_ESPECTRUM_PLUS: return "ESPectrum+";
  case BOARD_ROBGO_RG_PLUS: return "RobGo-RG+";
  default: return nullptr;
  }
}

std::string boardSummary(BoardInfo const & b) {
  char t[260];
  snprintf(
      t, sizeof(t),
      "board %s: ZX keyboard %d (GPIO 34/35/39 = %d%d%d), MCP23017 %d, clock on GPIO 2 %d, chip rev %d, PSRAM %d KB, "
      "flash id %06x, card MISO GPIO %d, membrane rows %s",
      boardName(b) ? boardName(b) : "unknown", b.zxKeyboard, b.columns & 1, (b.columns >> 1) & 1, (b.columns >> 2) & 1,
      b.mcpKeyboard, b.clockOnGpio2, b.chipRevision, b.psramKB, b.flashId, b.sdMiso, zxDump(b.rows).c_str());
  return t;
}
