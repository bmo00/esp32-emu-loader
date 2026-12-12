// ZX Spectrum membrane keyboards, read as ESPectrum 1.5 does:
// - ESPectrum board (Antonio Villena): rows selected (active low) through a shift register on
//   GPIO 0 (clock), 26 (load) and 27 (data), columns read on GPIO 3, 34, 35, 36 and 39
// - ESPectrum+: an MCP23017 at I2C address 0x20 (SDA GPIO 27, SCL GPIO 0, 100 kHz); port A bits
//   0-4 select a column (active low), port B gives the 8 half rows
// Keys are put into the queue of the PS/2 keyboard, so the rest of the program reads both the same way:
//   CAPS SHIFT + 5 6 7 8   arrows (repeated while held)     ENTER         Enter
//   CAPS SHIFT + SPACE     ESC (BREAK)                      CAPS + 0      Backspace (DELETE)
//   CAPS SHIFT + 1         F1 (EDIT)                        SYMBOL + key  red symbol of the 48K
//   CAPS + SYMBOL SHIFT    TAB (EXTEND MODE)
#pragma once
#include <stdint.h>
#include <string>

#include "fabgl.h"

enum ZxKind { ZX_SHIFT_REGISTER, ZX_MCP23017 };

void zxSetup(ZxKind kind);  // pins of the shift register and of the columns, or the I2C bus
bool zxMcpFound();          // an MCP23017 answers at 0x20 (call after zxSetup(ZX_MCP23017))
// Reads the 8 half rows, in the order of the Spectrum ports (0xFEFE first); bits 0-4 the
// columns, 0 = pressed
void zxScan(uint8_t rows[8]);
std::string zxDump(uint8_t const rows[8]);  // "1f 1f ...", for the log
void zxRelease();                           // gives back the pins (and the I2C bus) when there is no membrane
void zxStart(fabgl::Keyboard * keyboard, ZxKind kind);  // scans in a task and puts the keys into the queue
void zxStop();                                          // before the PS/2 controller ends; waits for the task to stop
