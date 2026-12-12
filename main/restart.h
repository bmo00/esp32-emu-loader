// Software restart that comes back to the loader instead of the emulator.
// The magic value is read by bootloader_components/main/bootloader_start.c: keep both in sync.
#pragma once
#include "esp_system.h"
#include "soc/rtc_cntl_reg.h"

static constexpr uint32_t LOADER_MENU_MAGIC = 0x4C445231;
// A new loader started from esp0 to install itself ("UPD"); the bootloader counts its starts in the
// low byte and goes back to the loader partition after a few (a new loader that does not start)
static constexpr uint32_t LOADER_UPDATE_MAGIC = 0x55504400;

void inputStop();  // input.h
void videoStop();  // screen.h: the picture goes black instead of showing memory being reused

// Starts the firmware selected in otadata (an emulator, or a new loader being installed) with a restart
// of the CPU, which the bootloader follows to otadata. The PS/2 coprocessor of the loader is stopped
// and its pins given back first, so the emulator finds the keyboard as after power on.
// Not a reset of the whole chip (the RTC watchdog), which would read the strapping pins again: with
// the SD card in, GPIO12 can be high then, and the flash and the PSRAM get 1.8 V instead of 3.3 V
// ("VDDSDIO is not 3.3V": the PSRAM is not found and the flash misbehaves).
// mark: 0, or LOADER_UPDATE_MAGIC for a new loader (not the mark that brings the loader back)
[[noreturn]] static inline void restartIntoFirmware(uint32_t mark = 0) {
  videoStop();
  inputStop();
  REG_WRITE(RTC_CNTL_STORE0_REG, mark);
  esp_restart();
}

// While the menu or the WiFi mode run: a restart nobody asked for (a fault, a watchdog) comes back to
// the loader, which says so in its log, not to the emulator as if it had been chosen. The bootloader
// clears the mark when it follows it, and restartIntoFirmware() before an emulator is started; a new
// loader running from esp0 to install itself keeps its own mark.
static inline void restartsComeBack() {
  if ((REG_READ(RTC_CNTL_STORE0_REG) & 0xFFFFFF00u) != LOADER_UPDATE_MAGIC)
    REG_WRITE(RTC_CNTL_STORE0_REG, LOADER_MENU_MAGIC);
}

bool bluetoothStop();  // bt.h: the pads are told before the radio goes away

[[noreturn]] static inline void restartToMenu() {
  videoStop();
  bluetoothStop();
  REG_WRITE(RTC_CNTL_STORE0_REG, LOADER_MENU_MAGIC);
  esp_restart();
}

// The menu and the WiFi mode are one app that restarts between them, so each one starts with all
// the memory: the mode of the next start is kept in RTC memory, which a restart does not clear
// (main.cpp reads it; anything else, as after power on, is the menu).
static constexpr uint32_t LOADER_MODE_NETWORK = 0x4E455431;
extern uint32_t loaderMode;
[[noreturn]] static inline void restartToNetwork() {
  loaderMode = LOADER_MODE_NETWORK;
  restartToMenu();
}
