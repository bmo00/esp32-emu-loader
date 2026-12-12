# Emulator settings

[README](../../README.md) · [SD card](sd-card.md) · [Menu](menu.md) · [Settings](loader-ini.md) · [How the loader works](technical.md) · [Español](../es/emulator-settings.md)

Each emulator keeps its own settings (model, video, joysticks...) in the board. The loader looks
after them so that every version finds its own again, and can write a few of them for you.

## Saved for each version
- **Saved** to the card before another version is flashed, in
  `/.loader/settings/<emulator>/<version>/`, and **restored** when that version is booted again.
- **A new version** is offered the settings of the last version used of the same emulator, when both
  share their first two numbers and the last one is older (1.5.rc5 to 1.5.rc6, not back): an emulator
  reads the settings of the versions before it, not those of a later one.
- **Delete** in the menu removes the settings saved for the selected version.
- Every copy is read back and checked before it replaces the previous one, which is kept. If a copy
  is damaged the previous one is used; if neither is good, the loader asks before starting with
  empty settings.

## What the loader writes before booting
| Option | Emulators | What is written |
|---|---|---|
| *Apply the video mode to the emulators* | all | the video mode of the menu (`videomode`; table below) |
| *Apply the video mode to the emulators*, menu in a CRT mode | ESPectrum 1.5 on, CPCESP 1.0 on | `csync` = the *composite sync* of the menu (`csync` in `loader.ini`), so they give the same signal |
| `board_sync` (O, web, `loader.ini`) | ESPectrum 1.4.pr6 on, CPCESP 1.0.rc1 on, MSPX | what they find at their first start after being flashed: ESPectrum up to 1.5.rc5 and MSPX only with their start message on (without it, an ESPectrum board started as a TTGO VGA32 without PSRAM, with a picture out of sync); ESPectrum from 1.5.rc6 and CPCESP ask for the board. `psram_size` = the PSRAM in KB (ESPectrum 1.4.pr6.11 on, MSPX), and `Board` = the board the loader found (0 TTGO VGA32, 1 Olimex, 2 ESPectrum without PSRAM, 3 with it, 4 ESPectrum+ where the image reads its keyboard; on ESPectrum boards over any value, elsewhere only where it is missing or 255, so they no longer ask). With the board, what the emulator sets for it: `PS2Dev2` 1 on ESPectrum boards; on the ESPectrum+ `rst_button` 34 (CPCESP 0), `AudioInGPIO` 36 and `ayConfig` 1 (ESPectrum 1.5, CPCESP). The ones that ask also set them to 0 on the other boards |
| *Turn on DB9 adapter or mouse in emulators* | ESPectrum, CPCESP 1.0.rc2 on, MSPX 0.1 on (those with the text *Kbd / DB9 adapter* in their image) | its *second PS/2 device* (`PS2Dev2`) to *keyboard / DB9 adapter* (1) or *mouse* (2), as the loader found an adapter or a mouse where the emulator reads it, when it was *none* or the other one; other values stay. With a mouse, also the mouse of the emulator when it was off: `Mouse` 1 (Kempston) in ESPectrum 1.4.pr2 on, `mouse` 1 (AMX) in CPCESP. MSPX has no mouse |
| *Turn off the reset button (once)* | ESPectrum 1.4.11 on, CPCESP 1.0.rc1 on, MSPX (those with the setting `rst_button` in their image) | `rst_button` = 0, *no hardware button*, in the next one booted; then the option turns itself off. For a board that restarts again and again: a button set on a pin with nothing on it (GPI34, 36 and 39 have no pull-up) reads as held down, and a long press resets the ESP32 |
| `start_msg_off` (web, `loader.ini`) | ESPectrum 1.2 on, CPCESP, MSPX | `StartMsg` off, as the emulator saves it after showing its start message once, in the type it uses: `false` (1.2 to 1.5.pr3, in `storage` up to 1.4) or 0 (1.5). Where the emulator wrote it already, its type is kept and other copies go; CPCESP and MSPX only then |
| *Share the pairings with the emulators* | those with Bluetooth (ESPectrum 1.5, MSPX 0.1) | the [Bluetooth pairings](technical.md#bluetooth-pairings); in ESPectrum and MSPX also their joystick and keyboard slots, and in ESPectrum 1.5 its mouse slot (`btMouseMAC`, with `Mouse` 1) |

The options are described in [Settings](loader-ini.md).

## Reference
### Where each emulator keeps its settings
The settings are in the NVS partition of the flash, in a namespace of the emulator:

| Emulator | Versions | Namespace |
|---|---|---|
| ESPectrum | 1.1 to 1.4.x | `storage` |
| ESPectrum | 1.5 | `espectrum` |
| CPCESP | 0.84.1 to 0.90.pr4 | `storage` |
| CPCESP | 0.90.pr5 and later | `cpcesp` |
| MSPX | all | `espectrum` |

### Video mode written for each mode of the menu
`videomode` is an unsigned 8 bit integer:

| Mode of the menu | CPCESP 1.0.rc2 on | CPCESP 0.84.1 to 1.0.rc1 | CPCESP 0.90.pr4 to pr8 | ESPectrum, MSPX |
|---|---|---|---|---|
| 0 VGA 384x288 60Hz | 0 | 0 | 0 | 0 |
| 1 VGA 400x300 60Hz | 1 | 1 | 1 | 0 |
| 2 VGA 720x288 60Hz | 2 | 2 | 0 | 0 |
| 3 VGA 384x288 50Hz | 3 | 3 | 3 | 1 |
| 4 VGA 400x300 50Hz | 4 | 4 | 4 | 1 |
| 5 VGA 720x288 50Hz | 5 | 5 | 3 | 1 |
| 6 CRT 384x288 50Hz | 6 | 6 | not changed | 2 |
| 7 CRT 384x288 50Hz | 7 | 7 | not changed | 2 |
| 8 CRT 768x288 50Hz | 8 | 8 | not changed | 2 |
| 9 VGA 720x576 50Hz | 9 | 5 | 3 | 1 |

In ESPectrum and MSPX it means: 0 VGA at 60 Hz, 1 VGA at the frequency of the machine emulated
(50 Hz, or 60 Hz for NTSC machines), 2 CRT at 15 kHz. Their resolution is another setting of theirs
(`asp169` in ESPectrum: 320x240 4:3 or 360x200 16:9), which the loader does not change. CPCESP 0.84
has another table of modes and is left alone. CPCESP 0.90.pr4 to pr8 only show 384x288 and 400x300
in VGA, as their notes say: the wide modes get 384x288 and the CRT ones are not changed.

### Notes per emulator
- **ESPectrum before 1.4.11** may start in VGA even with the CRT mode set: when it starts it can find
  a ZX membrane keyboard that is not there (GPIO 34, 35 and 39 read high, as an audio input can leave
  them; 1.4.11 reads them several times) and read 1+Q in it, which saves VGA over the CRT mode. Press
  3+Q on the PS/2 keyboard several times while it starts: it wins over that. The menu says so before
  starting one of these versions in CRT.
- **CPCESP** takes settings without the key `arch` (the CPC model) as a first start and ignores the
  rest, the video mode included. So when `arch` is missing the loader writes it too: the model used
  last by any CPCESP version, or `6128`. CPCESP 1.0 also keeps a settings version in `version`
  (1000099).
- **ESPectrum 1.5** starts with clean settings: those of the 1.4 versions are not offered to it.
- **MSPX** uses the C-BIOS 0.29 inside its image unless an MSX BIOS (BIOS + BASIC, 32 KB) is in
  `/.mspx/rom/`: `msx1p.rom` (PAL) or `msx1n.rom` (NTSC) from 0.1, with an optional extension ROM of
  16 KB, `msx1p_extra.rom` or `msx1n_extra.rom`; `msx.rom` in 0.27.683.

### Keys held at power on, in the emulators
They choose the video mode of the emulator itself, when it shows no picture:

| Emulator | Digit | Letter |
|---|---|---|
| CPCESP | resolution: 1 384x288, 2 400x300, 3 720/768 wide (4+W: 720x576) | Q VGA 60 Hz, W VGA 50 Hz, E CRT |
| ESPectrum | 1 VGA 60 Hz, 2 VGA 50 Hz, 3 CRT | Q 4:3, W 16:9 |
| MSPX | 1 VGA 60 Hz, 2 VGA 50 Hz (60 Hz for NTSC; from 0.27.683.1), 3 CRT (from 0.1); 320x240 | Q |

ESPectrum and MSPX 0.1 also delete all their settings with 0+Z.
