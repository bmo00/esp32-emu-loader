#include "vddsdio.h"

#include "esp_efuse.h"
#include "esp_flash.h"
#include "esp_heap_caps.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "soc/efuse_reg.h"
#include "soc/rtc.h"

#include "logger.h"
#include "restart.h"

// The flash takes 3.3 V: the ESP32-PICO-D4 has a 3.3 V flash inside, and the second byte of the JEDEC id
// is 0x40 in the 3.3 V series of GigaDevice, Winbond, XMC and others (their 1.8 V series have 0x60)
static bool flashIs3V3() {
  if (esp_efuse_get_pkg_ver() == EFUSE_RD_CHIP_VER_PKG_ESP32PICOD4) return true;
  uint32_t id = 0;
  if (esp_flash_read_id(nullptr, &id) != ESP_OK) return false;
  return ((id >> 8) & 0xff) == 0x40;
}

void fixFlashVoltage() {
  if (heap_caps_get_total_size(MALLOC_CAP_SPIRAM) > 0) return;  // the PSRAM is there
  rtc_vddsdio_config_t cfg = rtc_vddsdio_get_config();
  if (cfg.tieh == RTC_VDDSDIO_TIEH_3_3V) return;  // already 3.3 V (or set by eFuse): no PSRAM on this board
  // a new loader running from esp0 (an update) is left alone: the mark would send the restart to the
  // loader partition, the version before. Its starts are restarts of the CPU, which keep the voltage.
  esp_partition_t const * running = esp_ota_get_running_partition();
  if (!running || running->subtype != ESP_PARTITION_SUBTYPE_APP_FACTORY) return;
  if (!flashIs3V3()) {
    LOG("flash at 1.8 V and not a known 3.3 V part: left as it is");
    return;
  }
  LOG("flash and PSRAM at 1.8 V (GPIO12 high at reset): 3.3 V set, restarting");
  cfg.force = 1;
  cfg.enable = 1;
  cfg.tieh = RTC_VDDSDIO_TIEH_3_3V;
  rtc_vddsdio_set_config(cfg);
  // back to this same loader: a restart without the mark follows otadata, to the emulator
  REG_WRITE(RTC_CNTL_STORE0_REG, LOADER_MENU_MAGIC);
  esp_restart();
}
