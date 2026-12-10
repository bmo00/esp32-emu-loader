// Which board the loader runs on, found as ESPectrum does:
// 1. an MCP23017 keyboard expander at I2C 0x20 on GPIO 27/0 (zxkeyboard.h): ESPectrum+
// 2. card on MISO GPIO 35: RobGo-RG+ if a clock shows on GPIO 2 once GPIO 27 is pulled low,
//    otherwise Olimex ESP32-SBC-FabGL
// 3. a ZX Spectrum membrane on the shift register (GPIO 0, 26, 27; columns GPIO 34, 35, 39 all high
//    with every row high): ESPectrum board by Antonio Villena, with or without PSRAM
// 4. card on MISO GPIO 2: Lilygo TTGO VGA32
// 5. no card: chip revision below 3 is a TTGO VGA32; otherwise the clock test of 2
// The RobGo-RG (without +) is not told apart by ESPectrum either: it is chosen in its menu.
#pragma once
#include <string>

enum Board {
  BOARD_UNKNOWN,
  BOARD_TTGO_VGA32,
  BOARD_OLIMEX,
  BOARD_ESPECTRUM,
  BOARD_ESPECTRUM_PLUS,
  BOARD_ROBGO_RG_PLUS
};

struct BoardInfo {
  Board board = BOARD_UNKNOWN;
  bool zxKeyboard = false;   // membrane on the shift register (ESPectrum board)
  bool mcpKeyboard = false;  // membrane on an MCP23017 (ESPectrum+)
  int columns = 0;           // GPIO 34, 35, 39 (bits 0, 1, 2) with every row high
  int chipRevision = 0;
  int psramKB = -1;           // -1: not known (built without PSRAM support)
  bool clockOnGpio2 = false;  // RobGo-RG+ test
  int flashId = 0;            // JEDEC id of the flash chip
  int sdMiso = -1;            // GPIO the card answered on, -1 if none
  uint8_t rows[8] = {};       // membrane half rows as read (zxkeyboard.h), for the log
};

// Looks for the ZX keyboard and reads the chip; call before PS/2 starts (GPIO 26 and 27)
BoardInfo detectBoard();
// The audio output (GPIO 25 on every board the emulators run on) held low: the loader makes no sound,
// and a pin left as an input picks up the radio (Bluetooth, WiFi) into the speaker
void silenceAudio();
// Decides the board once the card was tried (sdMiso set)
void classifyBoard(BoardInfo & b);
const char * boardName(BoardInfo const & b);    // as ESPectrum names it; nullptr if unknown
const char * boardShortName(Board b);           // for the foot of the menu; nullptr for BOARD_UNKNOWN
std::string boardSummary(BoardInfo const & b);  // for the log: every value read
