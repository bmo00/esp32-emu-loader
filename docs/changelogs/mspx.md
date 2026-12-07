# MSPX: version history

[README](../../README.md) · [ESPectrum](espectrum.md) · [CPCESP](cpcesp.md) · [MSPX](mspx.md)

MSPX, the MSX1 emulator. The public version is on the web of the author (download at [zxespectrum.speccy.org/flash](https://zxespectrum.speccy.org/flash/)); the alphas before it were posted on Patreon.

The changes of each version as the author published them, in the order they were published, newest first, in the style of [Keep a Changelog](https://keepachangelog.com/): Added, Changed, Fixed. The changes of test versions and of builds for patrons are listed once, in the version that includes them. Versions handed out privately are not listed. *Kind* is how the loader classes each version (its filter F).

| Version | Kind | Where | Date | Notes |
|---|---|---|---|---|
| [0.1.alpha](#01alpha---2026-06-28) | alpha | web | 2026-06-28 | yes |
| [0.27.683.1.alpha](#0276831alpha---2026-06-04) | alpha | Patreon | 2026-06-04 | yes |
| [0.27.683.alpha](#027683alpha---2026-06-02) | alpha | Patreon | 2026-06-02 | yes |

## 0.1.alpha - 2026-06-28

### Added

- MSX1 PAL and NTSC support in Standard VGA, VGA50, VGA60, and PAL/NTSC CRT modes
- Fake scanlines in VGA modes
- Switch to disable the VDP sprite-per-scanline limit
- MegaROM support up to 2.5 MB
- AY and SCC sound emulation
- File browser with automatic indexing for loading .rom files, featuring extensive mapper support
- Full MSX keyboard mapped to a PS/2 keyboard layout
- Optional emulation of MSX Joystick 1 using the numeric keypad, Space bar, and M key
- Bluetooth gamepad and keyboard support, with mapping to Cursor keys, MSX Joystick 1, or MSX Joystick 2

### Key bindings

- F6: main menu
- F7: cartridge browser (.ROM extension)
- F8: OSD
- Shift + F8: hardware info
- F9 - F10: volume
- F11: reset
- CTRL + F11: eject cartridge and reset
- F12: ESP32 reset

### Video mode selection

Keys held just after powering on or after a cold reset (F12):
- 1 + Q: 320x240 standard VGA 60 Hz (the most compatible mode)
- 2 + Q: 320x240 VGA at 50 Hz for PAL, or at 60 Hz for NTSC
- 3 + Q: CRT 15 kHz PAL or NTSC (needs a VGA to SCART RGB adapter)
- 0 + Z: back to the factory settings
The current video mode is shown in the bottom line of the help and hardware info screens.

### Custom BIOS

The emulator includes CBIOS 0.29 in the firmware so you can run a lot of ROM files with it. If you wish to use an original MSX ROM, you can do so by placing it, named msx1p.rom for PAL and msx1n.rom for NTSC, in the /.mspx/rom/ folder on the SD card. It must include MSX Bios + MSX Basic, and its size must be 32kb.
Additionally, you can place an extension rom sized 16kb in the same folder, as the one present in Sony HB75P i.e., naming it msx1p_extra.rom or msx1n_extra.rom.
## 0.27.683.1.alpha - 2026-06-04

### Fixed

- Fixed reboot loop issue when no card is in the SD slot: an error message was displayed on the screen before the screen was initialized, and it was impossible to boot MSPX without a card. Now it boots, with CBIOS.
- Fixed issue switching to VGA50 mode with keys 2 + Q at boot: a stray comment in the key detection switch block left the "2" key out.

## 0.27.683.alpha - 2026-06-02

First version of MSPX, the MSX1 emulator of the project.

### Added

- Full MSX1 PAL with 1 slot and 64kb of RAM.
- Full keyboard mapped to the 102-key layout.
- Cartridge loading with Megarom support up to 2Mb and SCC.
- Joystick 1 mapped to the numpad arrow keys (with Num Lock off). Fire1 and Fire2 buttons are mapped to SPACE and M.

### Changed

- For now, only 320x240 mode is supported in both Standard and VGA50 modes. The keys to switch modes are the usual ones (1+Q for Standard, 2+Q for VGA50).

### Key bindings

- F6: cartridge browser (.ROM extension)
- F7: hardware info
- F8: OSD
- F9 - F10: volume
- F11: reset
- F12: ESP32 reset

### BIOS

CBIOS 0.29 is built in. An original MSX ROM can be used instead, named msx.rom, in the /.mspx/rom/ folder of the SD card. It must include MSX Bios + MSX Basic, and its size must be 32kb.
