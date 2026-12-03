// microSD card on the SPI pins of the TTGO VGA32, mounted at SD_ROOT.
#pragma once

// Mounts the card and then sets its clock explicitly, as ESPectrum does: with a big frame buffer
// the card may otherwise stay at the 400 kHz used to start it.
bool sdMount(int kHz);
void sdUnmount();
int sdClockKHz();  // the clock in use after mounting, for the log
