#include "sdcard.h"
#include "catalog.h"
#include "driver/sdspi_host.h"
#include "driver/spi_common.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"

// TTGO VGA32 SD pins
#define PIN_MISO GPIO_NUM_2
#define PIN_MOSI GPIO_NUM_12
#define PIN_CLK  GPIO_NUM_14
#define PIN_CS   GPIO_NUM_13

static sdmmc_card_t * card = nullptr;
static sdmmc_host_t host = SDSPI_HOST_DEFAULT();
static bool busReady = false;
static int clockKHz = 0;

bool sdMount(int kHz) {
  if (card) return true;
  host.slot = HSPI_HOST;
  host.max_freq_khz = kHz;
  if (!busReady) {
    spi_bus_config_t bus = {};
    bus.mosi_io_num = PIN_MOSI;
    bus.miso_io_num = PIN_MISO;
    bus.sclk_io_num = PIN_CLK;
    bus.quadwp_io_num = -1;
    bus.quadhd_io_num = -1;
    bus.max_transfer_sz = 4096;
    esp_err_t e = spi_bus_initialize((spi_host_device_t) host.slot, &bus, 2);
    if (e != ESP_OK && e != ESP_ERR_INVALID_STATE) return false;
    busReady = true;
  }
  sdspi_device_config_t slot = SDSPI_DEVICE_CONFIG_DEFAULT();
  slot.gpio_cs = PIN_CS;
  slot.host_id = (spi_host_device_t) host.slot;
  esp_vfs_fat_sdmmc_mount_config_t mount = {};
  mount.format_if_mount_failed = false;
  mount.max_files = 4;
  mount.allocation_unit_size = 16 * 1024;
  if (esp_vfs_fat_sdspi_mount(SD_ROOT, &host, &slot, &mount, &card) != ESP_OK) {
    card = nullptr;
    return false;
  }
  // the card may report a lower limit than ours
  clockKHz = card->max_freq_khz && card->max_freq_khz < kHz ? card->max_freq_khz : kHz;
  host.set_card_clk(host.slot, clockKHz);
  return true;
}

void sdUnmount() {
  if (!card) return;
  esp_vfs_fat_sdcard_unmount(SD_ROOT, card);
  card = nullptr;
}

int sdClockKHz() { return clockKHz; }
