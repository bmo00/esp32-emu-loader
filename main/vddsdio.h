// The voltage of the flash and the PSRAM (VDD_SDIO), set again when the board started at 1.8 V.
#pragma once

// On the TTGO VGA32 and similar boards the SD card can hold GPIO12 (MTDI) high when the chip reads its
// strapping pins (the reset button with the card in): the chip then feeds the flash and the PSRAM
// with 1.8 V instead of 3.3 V and the PSRAM is not found. When that happened, and the flash is a 3.3 V
// part, this sets 3.3 V in the RTC registers (which a restart of the CPU keeps, so the emulators started
// later get it too) and restarts; the next start finds the PSRAM. Without returning when it restarts.
void fixFlashVoltage();
