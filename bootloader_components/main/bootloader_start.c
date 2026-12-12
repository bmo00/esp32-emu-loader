// Copyright 2015-2019 Espressif Systems (Shanghai) PTE LTD
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
#include <stdbool.h>
#include "esp_log.h"
#include "bootloader_init.h"
#include "bootloader_utility.h"
#include "bootloader_common.h"
#include "bootloader_hooks.h"
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"
#include "soc/rtc.h"
#include "soc/efuse_reg.h"
#include "esp32/rom/spi_flash.h"
#include "esp_rom_sys.h"

static const char *TAG = "boot";

static int select_partition_number(bootloader_state_t *bs);

static void force_vddsdio_3v3(void)
{
    rtc_vddsdio_config_t cfg = rtc_vddsdio_get_config();
    if (cfg.tieh == RTC_VDDSDIO_TIEH_3_3V) {
        return;
    }
    uint32_t id = g_rom_flashchip.device_id;
    bool pico = bootloader_common_get_chip_ver_pkg() == EFUSE_RD_CHIP_VER_PKG_ESP32PICOD4;
    if (!pico && ((id >> 8) & 0xFF) != 0x40) {
        ESP_LOGW(TAG, "flash at 1.8 V, id %06x not a known 3.3 V part: left as it is", id);
        return;
    }
    cfg.force = 1;
    cfg.enable = 1;
    cfg.tieh = RTC_VDDSDIO_TIEH_3_3V;
    rtc_vddsdio_set_config(cfg);
    esp_rom_delay_us(10);
    ESP_LOGW(TAG, "flash and PSRAM at 1.8 V (GPIO12 high at reset): set to 3.3 V");
}
static int selected_boot_partition(const bootloader_state_t *bs);

/*
 * We arrive here after the ROM bootloader finished loading this second stage bootloader from flash.
 * The hardware is mostly uninitialized, flash cache is down and the app CPU is in reset.
 * We do have a stack, so we can do the initialization in C.
 */
void __attribute__((noreturn)) call_start_cpu0(void)
{
    // (0. Call the before-init hook, if available)
    if (bootloader_before_init) {
        bootloader_before_init();
    }

    // 1. Hardware initialization
    if (bootloader_init() != ESP_OK) {
        bootloader_reset();
    }

    // 1.0 The flash and the PSRAM at 3.3 V (main/vddsdio.h): with the SD card in, GPIO12 can be high at
    // power on or at the reset button, and the chip gives them 1.8 V; the PSRAM is then not found, by
    // the loader or by the emulators. Only for 3.3 V flash: the ESP32-PICO-D4, or a JEDEC id with 0x40
    // in its second byte (0x60 is the 1.8 V series)
    force_vddsdio_3v3();

    // (1.1 Call the after-init hook, if available)
    if (bootloader_after_init) {
        bootloader_after_init();
    }

#ifdef CONFIG_BOOTLOADER_SKIP_VALIDATE_IN_DEEP_SLEEP
    // If this boot is a wake up from the deep sleep then go to the short way,
    // try to load the application which worked before deep sleep.
    // It skips a lot of checks due to it was done before (while first boot).
    bootloader_utility_load_boot_image_from_deep_sleep();
    // If it is not successful try to load an application as usual.
#endif

    // 2. Select the number of boot partition
    bootloader_state_t bs = {0};
    int boot_index = select_partition_number(&bs);
    if (boot_index == INVALID_INDEX) {
        bootloader_reset();
    }

    // 3. Load the app image for booting
    bootloader_utility_load_boot_image(&bs, boot_index);
}

// Select the number of boot partition
static int select_partition_number(bootloader_state_t *bs)
{
    // 1. Load partition table
    if (!bootloader_utility_load_partition_table(bs)) {
        ESP_LOGE(TAG, "load partition table error!");
        return INVALID_INDEX;
    }

    // 2. Select the number of boot partition
    return selected_boot_partition(bs);
}

/*
 * Selects a boot partition.
 * The conditions for switching to another firmware are checked.
 */
static int selected_boot_partition(const bootloader_state_t *bs)
{
    // The loader asks to come back to itself (see main/restart.h)
    if (REG_READ(RTC_CNTL_STORE0_REG) == 0x4C445231u && bs->factory.offset != 0) {
        REG_WRITE(RTC_CNTL_STORE0_REG, 0);
        return FACTORY_INDEX;
    }
    // A new loader being installed from esp0 (main/restart.h, LOADER_UPDATE_MAGIC): its starts are
    // counted; after 3 that did not come to install it (it restarts or crashes before), back to the
    // loader partition, which still holds the version before
    uint32_t mark = REG_READ(RTC_CNTL_STORE0_REG);
    if ((mark & 0xFFFFFF00u) == 0x55504400u && bs->factory.offset != 0) {
        uint32_t starts = (mark & 0xFF) + 1;
        if (starts > 3) {
            REG_WRITE(RTC_CNTL_STORE0_REG, 0);
            ESP_LOGW(TAG, "new loader started %u times without installing itself: back to the loader", starts - 1);
            return FACTORY_INDEX;
        }
        REG_WRITE(RTC_CNTL_STORE0_REG, (mark & 0xFFFFFF00u) | starts);
    }
    // Loader: power on or reset button (EN) always opens the menu (factory partition).
    // A software restart (issued by the emulator itself) follows otadata.
    if (bootloader_common_get_reset_reason(0) == POWERON_RESET && bs->factory.offset != 0) {
        return FACTORY_INDEX;
    }
    int boot_index = bootloader_utility_get_selected_boot_partition(bs);
    if (boot_index == INVALID_INDEX) {
        return boot_index; // Unrecoverable failure (not due to corrupt ota data or bad partition contents)
    }
    if (bootloader_common_get_reset_reason(0) != DEEPSLEEP_RESET) {
        // Factory firmware.
#ifdef CONFIG_BOOTLOADER_FACTORY_RESET
        bool reset_level = false;
#if CONFIG_BOOTLOADER_FACTORY_RESET_PIN_HIGH
        reset_level = true;
#endif
        if (bootloader_common_check_long_hold_gpio_level(CONFIG_BOOTLOADER_NUM_PIN_FACTORY_RESET, CONFIG_BOOTLOADER_HOLD_TIME_GPIO, reset_level) == GPIO_LONG_HOLD) {
            ESP_LOGI(TAG, "Detect a condition of the factory reset");
            bool ota_data_erase = false;
#ifdef CONFIG_BOOTLOADER_OTA_DATA_ERASE
            ota_data_erase = true;
#endif
            const char *list_erase = CONFIG_BOOTLOADER_DATA_FACTORY_RESET;
            ESP_LOGI(TAG, "Data partitions to erase: %s", list_erase);
            if (bootloader_common_erase_part_type_data(list_erase, ota_data_erase) == false) {
                ESP_LOGE(TAG, "Not all partitions were erased");
            }
            return bootloader_utility_get_selected_boot_partition(bs);
        }
#endif
        // TEST firmware.
#ifdef CONFIG_BOOTLOADER_APP_TEST
        if (bootloader_common_check_long_hold_gpio(CONFIG_BOOTLOADER_NUM_PIN_APP_TEST, CONFIG_BOOTLOADER_HOLD_TIME_GPIO) == 1) {
            ESP_LOGI(TAG, "Detect a boot condition of the test firmware");
            if (bs->test.offset != 0) {
                boot_index = TEST_APP_INDEX;
                return boot_index;
            } else {
                ESP_LOGE(TAG, "Test firmware is not found in partition table");
                return INVALID_INDEX;
            }
        }
#endif
        // Customer implementation.
        // if (gpio_pin_1 == true && ...){
        //     boot_index = required_boot_partition;
        // } ...
    }
    return boot_index;
}

// Return global reent struct if any newlib functions are linked to bootloader
struct _reent *__getreent(void)
{
    return _GLOBAL_REENT;
}
