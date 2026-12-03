// Software restart that comes back to the loader instead of the emulator.
// The magic value is read by bootloader_components/main/bootloader_start.c: keep both in sync.
#pragma once
#include "soc/rtc_cntl_reg.h"
#include "esp_system.h"
#include "soc/rtc_wdt.h"

#define LOADER_MENU_MAGIC 0x4C445231u

// Starts the firmware selected in otadata with a reset of the RTC domain too, as ESPectrum does for
// its own hard reset: the PS/2 coprocessor program and pins of the loader do not survive, so the
// emulator finds the keyboard as after power on. Not a power-on reset, so the loader is skipped.
[[noreturn]] static inline void restartIntoFirmware() {
  rtc_wdt_protect_off();
  rtc_wdt_disable();
  rtc_wdt_set_length_of_reset_signal(RTC_WDT_SYS_RESET_SIG, RTC_WDT_LENGTH_3_2us);
  rtc_wdt_set_stage(RTC_WDT_STAGE0, RTC_WDT_STAGE_ACTION_RESET_RTC);
  rtc_wdt_set_time(RTC_WDT_STAGE0, 100);
  rtc_wdt_enable();
  rtc_wdt_protect_on();
  for (;;) {}
}

[[noreturn]] static inline void restartToMenu() {
  REG_WRITE(RTC_CNTL_STORE0_REG, LOADER_MENU_MAGIC);
  esp_restart();
}
