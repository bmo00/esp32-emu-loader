// SD card on SPI, mounted at SD_ROOT. Same pins on every board but MISO: GPIO 2 (TTGO VGA32,
// ESPectrum) or GPIO 35 (Olimex ESP32-SBC-FabGL). Both are tried the first time.
#pragma once
#include <stdint.h>

// Mounts the card and then sets its clock explicitly, as ESPectrum does: with a big frame buffer
// the card may otherwise stay at the 400 kHz used to start it.
bool sdMount(int kHz);
void sdUnmount();
int sdClockKHz();  // the clock in use after mounting, for the log
int sdMisoPin();
uint64_t sdCapacity();  // bytes of the card mounted, 0 if none   // GPIO the card answered on, -1 if it never did
