# ESPectrum: version history

[README](../../README.md) · [ESPectrum](espectrum.md) · [CPCESP](cpcesp.md) · [MSPX](mspx.md)

ESPectrum, the ZX Spectrum emulator. Releases on [GitHub](https://github.com/EremusOne/ESPectrum/releases) up to 1.4.15 and, from 1.5, on its [web page](https://retroespmachine.com/espectrum/); the prereleases are private.

The changes of each version as the author published them, in the order they were published, newest first, in the style of [Keep a Changelog](https://keepachangelog.com/): Added, Changed, Fixed. The changes of test versions and of builds for patrons are listed once, in the version that includes them. Versions handed out privately are not listed. *Kind* is how the loader classes each version (its filter F).

| Version | Kind | Where | Date | Notes |
|---|---|---|---|---|
| [1.5](#15---2026-12-08) | release | web | 2026-12-08 | yes |
| [1.5.rc6](#15rc6---2026-11-21) | release candidate | private | 2026-11-21 | not known |
| [1.5.rc5](#15rc5---2026-09-21) | release candidate | private | 2026-09-21 | not known |
| [1.5.rc4](#15rc4---2026-09-09) | release candidate | private | 2026-09-09 | not known |
| [1.5.rc3](#15rc3---2026-09-04) | release candidate | private | 2026-09-04 | not known |
| [1.5.rc2.1](#15rc21---2026-08-21) | release candidate | private | 2026-08-21 | not known |
| [1.5.rc1](#15rc1---2026-07-23) | release candidate | private | 2026-07-23 | not known |
| [1.5.pr4](#15pr4---2026-04-05) | prerelease | private | 2026-04-05 | not known |
| [1.4.15](#1415---2026-03-01) | release | GitHub | 2026-03-01 | yes |
| [1.5.pr3](#15pr3---2026-01-20) | prerelease | private | 2026-01-20 | not known |
| [1.5.pr2](#15pr2---2026-01-19) | prerelease | private | 2026-01-19 | not known |
| [1.5.pr1](#15pr1---2026-01-14) | prerelease | private | 2026-01-14 | not known |
| [1.4.14](#1414---2025-11-16) | prerelease | Patreon | 2025-11-16 | yes |
| [1.4.13](#1413---2025-11-14) | prerelease | Patreon | 2025-11-14 | yes |
| [1.4.12](#1412---2025-11-12) | prerelease | Patreon | 2025-11-12 | yes |
| [1.4.11](#1411---2025-08-11) | release | GitHub | 2025-08-11 | yes |
| [1.4.pr6.12](#14pr612---2025-04-25) | prerelease | Patreon | 2025-04-25 | yes |
| [1.4.pr6.11](#14pr611---2025-04-06) | prerelease | Patreon | 2025-04-06 | yes |
| [1.4.pr6](#14pr6---2025-03-31) | prerelease | Patreon | 2025-03-31 | yes |
| [1.4.pr5.1](#14pr51---2025-03-14) | prerelease | Patreon | 2025-03-14 | yes |
| [1.4.pr5](#14pr5---2025-03-13) | prerelease | Patreon | 2025-03-13 | yes |
| [1.4.pr4](#14pr4---2025-02-11) | prerelease | Patreon | 2025-02-11 | yes |
| [1.4.pr3.3](#14pr33---2024-12-09) | prerelease | Patreon | 2024-12-09 | yes |
| [1.4.pr3.2](#14pr32---2024-12-04) | prerelease | Patreon | 2024-12-04 | yes |
| [1.4.pr3.1](#14pr31---2024-12-03) | prerelease | Patreon | 2024-12-03 | yes |
| [1.4.pr3](#14pr3---2024-12-02) | prerelease | Patreon | 2024-12-02 | yes |
| [1.4.pr2](#14pr2---2024-11-28) | prerelease | Patreon | 2024-11-28 | yes |
| [1.4.pr1](#14pr1---2024-11-25) | prerelease | Patreon | 2024-11-25 | yes |
| [1.3.2](#132---2024-10-28) | release | GitHub | 2024-10-28 | yes |
| [1.3.1](#131---2024-10-07) | prerelease | Patreon | 2024-10-07 | yes |
| [1.3](#13---2024-10-07) | release | GitHub | 2024-10-07 | yes |
| [1.3.pr7](#13pr7---2024-09-24) | prerelease | Patreon | 2024-09-24 | yes |
| [1.3.pr6](#13pr6---2024-09-06) | prerelease | Patreon | 2024-09-06 | yes |
| [1.3.pr3](#13pr3---2024-08-16) | prerelease | Patreon | 2024-08-16 | yes |
| [1.2](#12---2024-05-25) | release | GitHub | 2024-05-25 | yes |
| [1.2rc1](#12rc1---2024-05-24) | release candidate | Patreon | 2024-05-24 | yes |
| [1.2beta3](#12beta3---2024-05-13) | beta | Patreon | 2024-05-13 | yes |
| [1.2beta2](#12beta2---2024-05-06) | beta | Patreon | 2024-05-06 | yes |
| [1.2beta1](#12beta1---2024-05-02) | beta | Patreon | 2024-05-02 | yes |
| [1.1.3.1](#1131---2024-04-09) | prerelease | Patreon | 2024-04-09 | yes |
| [1.1.3](#113---2024-04-08) | prerelease | Patreon | 2024-04-08 | yes |
| [1.1.2.1](#1121---2024-04-05) | prerelease | Patreon | 2024-04-05 | yes |
| [1.1.2](#112---2024-04-04) | prerelease | Patreon | 2024-04-04 | yes |
| [1.1.1](#111---2024-03-06) | prerelease | Patreon | 2024-03-06 | yes |
| [1.1](#11---2024-03-03) | release | GitHub | 2024-03-03 | yes |
| [1.0.7](#107---2024-02-23) | prerelease | Patreon | 2024-02-23 | yes |
| [1.0.6](#106---2024-02-20) | prerelease | Patreon | 2024-02-20 | yes |
| [1.0.5](#105---2024-02-20) | prerelease | Patreon | 2024-02-20 | yes |
| [1.0.4.1](#1041---2024-02-19) | prerelease | Patreon | 2024-02-19 | yes |
| [1.0.4](#104---2024-02-19) | prerelease | Patreon | 2024-02-19 | yes |
| [1.0.3](#103---2024-02-06) | prerelease | Patreon | 2024-02-06 | yes |
| [1.0.2](#102---2024-01-28) | prerelease | Patreon | 2024-01-28 | yes |
| [1.0.1](#101---2024-01-12) | prerelease | Patreon | 2024-01-12 | yes |
| [1.0](#10---2023-12-29) | release | GitHub | 2023-12-29 | yes |
| [1.0pr1.231213](#10pr1231213---2023-12-13) | prerelease | Patreon | 2023-12-13 | yes |
| [1.0pr1.231212.2](#10pr12312122---2023-12-12) | prerelease | Patreon | 2023-12-12 | yes |
| [1.0pr1.231212](#10pr1231212---2023-12-12) | prerelease | Patreon | 2023-12-12 | yes |
| [1.0pr1.231205](#10pr1231205---2023-12-05) | prerelease | Patreon | 2023-12-05 | yes |
| [1.0pr1.231204](#10pr1231204---2023-12-04) | prerelease | Patreon | 2023-12-04 | yes |
| [1.0pr1.231128](#10pr1231128---2023-11-28) | prerelease | Patreon | 2023-11-28 | yes |
| [1.0pr1.231120](#10pr1231120---2023-11-20) | prerelease | Patreon | 2023-11-20 | yes |
| [1.0pr1.231113](#10pr1231113---2023-11-13) | prerelease | Patreon | 2023-11-13 | yes |
| [1.0pr1.231111](#10pr1231111---2023-11-11) | prerelease | Patreon | 2023-11-11 | yes |
| [1.0pr1.231027](#10pr1231027---2023-10-27) | prerelease | Patreon | 2023-10-27 | yes |
| [1.0pr1](#10pr1---2023-10-26) | prerelease | Patreon | 2023-10-26 | yes |
| [1.0rc3](#10rc3---2023-10-22) | release candidate | GitHub | 2023-10-22 | yes |
| [1.0rc3.pr5](#10rc3pr5---2023-10-04) | prerelease | Patreon | 2023-10-04 | yes |
| [1.0rc3.pr4](#10rc3pr4---2023-09-30) | prerelease | Patreon | 2023-09-30 | yes |
| [1.0rc3.pr3](#10rc3pr3---2023-09-26) | prerelease | Patreon | 2023-09-26 | yes |
| [1.0rc3.pr2](#10rc3pr2---2023-09-24) | prerelease | Patreon | 2023-09-24 | yes |
| [1.0rc3.pr1](#10rc3pr1---2023-09-04) | prerelease | Patreon | 2023-09-04 | yes |
| [1.0rc2](#10rc2---2023-09-01) | release candidate | GitHub | 2023-09-01 | yes |
| [1.0rc2.pr3.3](#10rc2pr33---2023-08-22) | prerelease | Patreon | 2023-08-22 | yes |
| [1.0rc2.pr3.2](#10rc2pr32---2023-08-10) | prerelease | Patreon | 2023-08-10 | yes |
| [1.0rc2.pr3.1](#10rc2pr31---2023-08-10) | prerelease | Patreon | 2023-08-10 | yes |
| [1.0rc2.pr3](#10rc2pr3---2023-08-06) | prerelease | Patreon | 2023-08-06 | yes |
| [1.0rc2.pr2](#10rc2pr2---2023-08-01) | prerelease | Patreon | 2023-08-01 | yes |
| [1.0rc2.pr1.1](#10rc2pr11---2023-07-25) | prerelease | Patreon | 2023-07-25 | yes |
| [1.0rc1.1](#10rc11---2023-07-24) | release candidate | GitHub | 2023-07-24 | yes |
| [1.0rc1.1.villena](#10rc11villena---2023-07-24) | release candidate | GitHub | 2023-07-24 | yes |
| [1.0rc2.pr1](#10rc2pr1---2023-07-15) | prerelease | Patreon | 2023-07-15 | yes |
| [1.0rc1.villena](#10rc1villena---2023-06-07) | release candidate | GitHub | 2023-06-07 | yes |
| [1.0rc1](#10rc1---2023-06-07) | release candidate | GitHub | 2023-06-07 | yes |
| [1.0beta5.3](#10beta53---2023-04-25) | beta | GitHub | 2023-04-25 | yes |
| [1.0beta5.2](#10beta52---2023-04-11) | beta | GitHub | 2023-04-11 | yes |
| [1.0beta5.1](#10beta51---2023-04-01) | beta | GitHub | 2023-04-01 | yes |
| [1.0beta5](#10beta5---2023-03-29) | beta | GitHub | 2023-03-29 | yes |
| [1.0beta4](#10beta4---2023-03-06) | beta | GitHub | 2023-03-06 | yes |
| [1.0beta3](#10beta3---2023-02-18) | beta | GitHub | 2023-02-18 | yes |
| [1.0beta2](#10beta2---2023-02-08) | beta | GitHub | 2023-02-08 | yes |
| [1.0beta1](#10beta1---2023-02-08) | beta | GitHub | 2023-02-08 | yes |

## 1.5 - 2026-12-08

### Added

- Added an option to disable BetaDisk on non-Pentagon machines, including Z80 core optimizations when checking for TR-DOS ROM activation is unnecessary.
- Added 175% and 200% turbo modes (DAC audio mode only).
- Added support for Nintendo Switch-compatible gamepads, including joystick number LED support (Player 1 or 2).
- Added a Load Monitor feature that lets you listen to the audio received by the emulated Spectrum, whether it comes from a virtual tape or a real audio source.
- Added automatic positioning for menus and dialogs. Unexpected resets caused by drawing UI elements outside the framebuffer boundaries should now be a thing of the past.
- Added I²C clock speed selection for the ESPectrum+ board bus (experimental, for stubborn keyboards and membranes).
- New file navigation system: Repeatedly pressing the enter key in the browser (or using SHIFT + T or SS + T on a ZX keyboard) allows you to cycle through the visible file types, including, as a new feature, all file types simultaneously. The selected file type is saved for future sessions in EACH of the available browsers on the F2, F3, F4, and F6 keys.
- New recent directory read cache system: Speeds up entry into the last four visited directories that contain more than 1,024 files. This is very noticeable when reopening the file navigator while positioned in a folder with many files.
- New support for ULAPlus featuring three types of dithering: spatial, spatiotemporal, and temporal. You can check the options in the Display menu. No action is required to enable it: if a program uses the specification, ESPectrum will respond accordingly.
- Support for .zip files: Files with a .zip extension will be displayed regardless of the file type enabled in the file browser, applying the same filter to their contents as the file browser itself. The contents of .zip files are displayed in list mode, and any folders inside will appear as part of the file names. The search function can be used while browsing inside a zip. Creating, deleting, and renaming files or directories will not work within a zip file. Unzipping and loading files contained in the .zip uses a temporary folder (which is cleared when the emulator boots), so it is recommended to have some available space on the card.
- On-the-fly video refresh rate selection and switching: Starting with this version, the video frequency for VGA modes can be changed on the fly at any time via the corresponding option in the display options menu. Each machine (or machines sharing a refresh rate) will remember the selected setting. When changing the frequency, a timed confirmation dialog is displayed. If the new frequency is not confirmed, the emulator will revert to the original frequency within 15 seconds. The video mode selection keys at boot now work slightly differently:
  - 1+Q -> Change video mode to VGA 320x240 (4:3) and reset video frequency to standard for all machines.
  - 1+W -> Change video mode to VGA 360x200 (16:9) and reset video frequency to standard for all machines.
  - 3+Q -> Change video mode to CRT 15kHz.
  - 0+Z -> Restore emulator settings (factory reset).
- DivIDE, first version: two hard disks (master and slave) as .hdf or .img images, 32 KB or 128 KB of RAM, and the firmware (esxDOS, FATware...) loaded from the SD card at .espectrum/rom/divide.rom. There's also an IDE-only mode for the new +3e 1.43 ROM, selected among the +3 ROMs.
- Full DivIDE: per-drive write protection (on by default), a hard disk menu in the main menu while the interface is connected, and more images accepted (trimmed or with misaligned data).
- DivMMC on ESPectrum's own SD card. While the Spectrum is using it, the card belongs to the Spectrum: ESPectrum's file browsers warn that it's busy and get it back when the interface is removed.
- Built-in esxDOS 0.9.0 on both: you no longer need any ROM on the card, just its BIN and SYS folders from the same version. To use a different firmware, copy it to .espectrum/rom/divide.rom or divmmc.rom.
- ZX-Uno +2e with DivMMC and no firmware, which is the one the Mar Océana distribution needs: it boots straight from the SD card. Interfaces are now chosen in Options → Storage → Disk interface.
- Fast loading for .tzx: standard-speed blocks load instantly, like a .tap, and the rest (turbo loaders, special blocks) still plays in real time with the tape already running. Games with their own loader work the same, they just get to it sooner.
- .pok cheats (CTRL+F9): the pokes menu lists the cheats for the loaded game, and you toggle them on and off with ENTER, as in Fuse. The .pok file is looked for next to the game and in the POKES/ folder, and can also be picked manually or from the file browser.
- .esp_ini boot file in the root of the SD card: machine, ROM, what to load at power-on and whether the tape uses fast loading (machine=, rom=, load=, flashload=). It only applies to that boot. Enable it in Options → Storage → Read ini file (off by default, so the card isn't touched at boot).
- Original, untouched ROMs for the TK90X v2 (Spanish and Brazilian) and the TK95 (Spanish and Brazilian), also thanks to Rodolfo Guerra. Before, there was one of each, patched to choose the language like the v1; now they're the genuine ones, with their correct CRC.
- TKMEM-128 interface, which gives the TKs the Spectrum 128's 128 KB of paged memory (Others → TKMEM-128).
- Translate Sinclair joy (Options → Joystick emulation): keys 6-0 and 1-5 also act as a Kempston (ports 31 and 55) or Fuller joystick, wherever they come from. "Replace Sinclair key" also removes them from the keyboard while translating.
- Board detection and confirmation as in CPCESP, including the RobGo-RG boards. The PS/2 keyboard you answer with stays configured after the restart.
- Help screens by machine and board. CTRL+F1 shows only the keyboard of the running machine (Spectrum, TK or ZX81+). The menu help shows your board's keyboard (ZX, PS/2 or the new RobGo-RG one) and the PS/2 one, and you switch between them with the left and right arrows.
- Hardware info pages (Shift+F1): hardware, Bluetooth and storage.
- Italian language (thanks to Anto).
- AY music recorder (VGM): Shift+F6 starts and stops recording, which is saved to the SD card as ayrec_NNNN.vgm. Plus a player for PT3, PSG, VGM and VGZ, with a tracker view for PT3 files (F key).
- OpenSE BASIC 3.2.1 as a 48K ROM, with tape autoload, and the 128Kse set.

### Changed

- Spectrum +3 emulation, with .dsk disk files.
- A new real audio sampling algorithm, much more efficient and tested with OTLA loads of over 20,000 baud.
- Major deferred ULA rendering optimizations with a significant impact on performance.
- Improvements to the audio input system for better coexistence with Bluetooth, along with performance optimizations and new sampling rate options (31.25 kHz, 62.5 kHz, 100 kHz, and 125 kHz). Modern loading systems such as deciLoad now work flawlessly, even with the simplest signal adaptation circuits.
- The joystick assignment dialog now returns to the menu it was opened from instead of resuming emulation when pressing ESC.
- File indexing optimizations: it's now faster than ever.
- More optimizations to file indexing: It is now even faster.
- Separated the load monitor option into two independent settings: Audio In and Beeper. Audio In allows enabling/disabling audio playback from external sources, and Beeper does the same for loading audio through the beeper.
- Tweaks to mitigate potential SD card access issues: vTaskDelays in indexing processes and a new option to select the SPI bus frequency: 16MHz (the current and default option) and 13.3MHz (safer).
- Memory optimization. The three components that work hardest during emulation—screen rendering, Z80 memory accesses, and AY sound chip emulation—have been moved to the ESP32's fast internal memory (IRAM). Previously, they were read from slower flash memory, causing the processor to spend part of every frame waiting for them. The speed gain depends on how demanding the software is: around 1–3% under normal usage, and up to 17% in demos that heavily push the AY chip.
- ULA+: new "Disabled" option, so programs can't detect it. Also, the standard Spectrum palette no longer looks dithered: white paper comes out clean. If you're coming from an earlier version, check the ULA+ type, because it may start disabled.
- Physical button submenu (Reset → Hardware button): GPIO and action (reset, NMI, stats or menu). On the ESPectrum+, whose button is wired to a fixed GPIO, you only choose the action.
- Everything ESPectrum stores on the SD card now goes in the .espectrum folder. Screenshots move to .espectrum/bmp.
- The AY behaves more like the real one: its tone and noise generators keep running while the channels are muted.
- The screen only repaints the lines that have changed, and memory writes that can't change the image no longer force a redraw. On a still screen or in a game like Manic Miner the savings are large (up to 14% in the Manic Miner demo), and in demos that change everything the gain is somewhat smaller.
- The keyboard help screens are compressed: the firmware is about 170 KB smaller.
- The binary is flashed at address 0x0 and erases the configuration: 1.5 starts with a clean configuration.
- On first boot, ESPectrum tries to detect the board and asks whether it got it right. The question defaults to "No": confirm with "Yes" or pick your board from the list.
- The Beta Disk (TR-DOS) has more breathing room and saves to the SD card without waiting for the disk to be ejected.
- The Microdigital ULA, measured on real machines: contention, border position, the effect of the I register between 40h and 7Fh (also during HALT) and FLASH every 32 frames. The emulated Microdigital ULA now behaves exactly like its real counterpart. Thanks to Rodolfo Guerra for the measurements on his TKs.
- The TKs are once again treated as a 48K where it matters: tape autoload, snapshots, TR-DOS, the 48K AY option and the pokes dialog.
- The End key pauses and resumes, like the Pause key.
- A keyboard on the second PS/2 port now works fully: CTRL+ALT+DEL, the browser's SHIFT shortcuts and the boot keys.
- PS/2 Reset option (Others): Normal, the default, with the delays some keyboards need, and Fast. If a keyboard doesn't respond in Fast, ESPectrum falls back to Normal on its own.
- The ROMs are compressed: the firmware takes up quite a bit less space.
- The busiest parts of the emulation now live in fast internal memory and the PSRAM runs at 80 MHz: 1 to 3% more headroom in normal use and up to 17% in demos that push the AY hard.

### Fixed

- Fixed detection of Bluetooth keyboard modifier keys in the interface.
- Fixed and refined the EAR and MIC amplification feature. It now behaves like SpecEmu: enabling either option mutes all audio output except tape playback or the SAVE command. While either amplification is active, the volume OSD displays "AMP" instead of "VOL".
- Fixed a disk issue on the +3 model if the "Betadisk 48/128/TK" option was enabled.
- Fixed an issue with the Mainscreen_opcode function (visible in the Ganzfeld demo on +2A/+3 models).
- Fixed the "snow" render mode, which was pending adjustment to the new deferred drawing system.
- Fix for the deferred drawing system during video page switching on 128 models (issue detected in the ptime-128.tap test by J. Bobrowski, modified by Weiv).
- Fixed an issue with loading .tap and .tzx files when using the "all file types" view mode in the file browser (Thanks @peerlow!).
- Fixed an issue with the ULA deferred drawing system in 128K mode.
- Fixed an issue with Draw_OSD and DrawBorder pointers visible under certain conditions.
- Fixed several potential stack overflow situations in the main task.
- Fixed incomplete initialization of Z80Ops functions after toggling video mode with snow effect support.
- ESPectrum+: I2C bus errors no longer cause ghost key presses on the ZX keyboard. The stats show the number of I2C errors.
- Audio input: every time it was enabled or its sample rate was changed, a system interrupt was used up and never released.
- In 16:9 modes, the image could draw over the bottom status bar.
- Turbo blocks with no pilot tone no longer hang the load (thanks to Molitronix for the heads-up ;D).
- The 360x200 (16:9) modes and the TK modes with scanlines run at their exact refresh rate (they were running slightly slow).
- Fix for the PSRAM bug in older ESP32s (LilyGo, TTGO), where some programs lost memory writes.

## 1.5.rc6 - 2026-11-21

*Notes not known yet.*

## 1.5.rc5 - 2026-09-21

*Notes not known yet.*

## 1.5.rc4 - 2026-09-09

*Notes not known yet.*

## 1.5.rc3 - 2026-09-04

*Notes not known yet.*

## 1.5.rc2.1 - 2026-08-21

*Notes not known yet.*

## 1.5.rc1 - 2026-07-23

*Notes not known yet.*

## 1.5.pr4 - 2026-04-05

*Notes not known yet.*

## 1.4.15 - 2026-03-01

### Changed

- Now, when moving back through directories (using BACKSPACE, the “..” entry of left arrow when positioned at first item), the browser will position itself in the folder you are returning from. Much more natural and comfortable for navigating file collections
- WD1793 Step functions optimizations.
- Background reset after post firmware flash corrected.

### Fixed

- Fixed the WD1793 emulation so that it behaves correctly when a bug present in the TR-DOS 5.03 ROM appears.
- There was a bug in the creation of .esp files that could cause potential issues when loading files created using ROMs other than the default one, in models where ROM selection is available. This should no longer be a problem.

## 1.5.pr3 - 2026-01-20

*Notes not known yet.*

## 1.5.pr2 - 2026-01-19

*Notes not known yet.*

## 1.5.pr1 - 2026-01-14

*Notes not known yet.*

## 1.4.14 - 2025-11-16

Its changes are listed in [1.4.15](#1415---2026-03-01).

## 1.4.13 - 2025-11-14

Its changes are listed in [1.4.15](#1415---2026-03-01).

## 1.4.12 - 2025-11-12

Its changes are listed in [1.4.15](#1415---2026-03-01).

## 1.4.11 - 2025-08-11

### Added

- Complete Spectrum +2A emulation (cycle accurate, floating bus, etc.)
- Emulation of mono COVOX (port 0xFB), stereo Covox, and SoundDrive 1.05 modes 1 and 2. More info at [https://velesoft.speccy.cz/da_for_zx-cz.htm](https://velesoft.speccy.cz/da_for_zx-cz.htm)
- Added Pentagon floating bus emulation.
- Mouse support with Kempston mouse emulation. To use it, you must select "Mouse" under "Other/Second PS/2 device" and then check "Kempston" under "Other/Mouse". **Important:** After selecting "Mouse" as the second PS/2 device, you must restart the hardware to activate mouse support on the port. If you want to try mouse-adapted software, you can find a lot of things at the following link: [https://velesoft.speccy.cz/da_for_zx-cz.htm](https://velesoft.speccy.cz/da_for_zx-cz.htm)
- Hotkeys for the second PS/2 device and the mouse resolution:
    - Shift + F3 -> Choose second PS/2 device (requires a subsequent restart).
    - Shift + F4 -> Mouse resolution (25, 50, 100, 200 dpi). Applied instantly.
- The same on the ZX keyboard:
    - CS + SS + S -> Choose second PS/2 device.
    - CS + SS + D -> Mouse resolution.
- **New WD1793 emulation:** Much more accurate and at a lower level, based on the Retro Virtual Machine implementation, solving compatibility problems with some Pentagon demos. The ability to create empty TRD disks with 80/40 tracks and 1/2 sides has been added. Real-time and accelerated controller emulation modes, in addition to the option to choose between two TR-DOS ROMs. Bicolor read/write LED indicator in the statistics OSD.
- **New custom snapshot system:** From now on, custom snapshots are created as .esp files. These files, in addition to containing information about the machine and the selected ROM, also store all joystick system settings, including joystick types and mappings. They no longer need to be in a specific folder and can be freely created, named, renamed, and deleted. Additionally, a Quick Save key has been added, which automates the sequential numbering of saves while keeping the name of the last loaded snapshot (.sna, .z80, or .esp).
- **New TRD and SCL disk browser, and ESP custom snapshot browser.**
- **New function layout on PS/2 and ZX keyboards.** More intuitive and comfortable (at least for the author 😜).
- Support for a physical reset button on Lilygo and Olimex boards via GPIOs 34, 36 (corresponds to the physical button on Lilygo) or 39.
- New key combination to return ESPectrum to its configuration values after flashing: 0 + Z at startup.
- Added read compatibility for old ESPectrum snapshots.
- Added keyboard shortcuts for the new file browser to the ZX keyboard and changed the combinations to CAPS SHIFT+<letter> for both keyboard options (PS/2 and ZX).
- **New audio loading system from analog audio devices.** The system allows you to select the method by which the signal will be connected to the board via the "Cassette/Audio input" menu. To activate/deactivate the reading of the analog signal, you must use the shortcut SHIFT+F2 on the PS/2 keyboard or CS+SS+A on the ZX keyboard.
- **New file information pop-up window** for full-screen file browsers that replaces the autoscrolling mechanism for long names.
- Added a check for SD card mounting to the firmware update option.
- Added code to manage the last block with 0 pause in TZX files.
- New vertical scroll effect for the “About” dialog.
- **New block indexing system for .tap files** that speeds up their location in both normal loading and flashload. It was specially developed to optimize the operation of the PlayOnRetro Final Pack. More info at: [https://playonretro.com/](https://playonretro.com)
- Added Portuguese language to the “About” dialog.

### Changed

- ZX81 ROM changed to the + version, which fixes some bugs from edition 3. More info at [http://www.fruitcake.plus.com/Sinclair/Interface2/Cartridges/Interface2_RC_New_ZX81.htm](http://www.fruitcake.plus.com/Sinclair/Interface2/Cartridges/Interface2_RC_New_ZX81.htm)
- Modified the flashload system. It now simulates the key sequence that makes each machine enter load mode: it's more reliable and takes up less space in the firmware.
- Adjustments to ZX keyboard reading that give a few more frames to ESPectrum on Antonio Villena's board.
- Adjusted the +2A model's contention, which was not entirely correct (and caused problems in the Ganzfeld demo).
- Improved detection of devices connected to the second PS/2 port. There should no longer be resets or reset cycles in case of problems.
- The automatic loading system has also been modified for 48K models. It now simulates the pressing of the `LOAD ""` sequence. More reliable and less costly in terms of code and firmware size.
- Slight optimization in audio generation code.
- **Improvements in instant search** (now includes folders) and new functions in the file manager: create files, create folders, rename (files and folders), and delete (files and folders). The appearance of the browser and keyboard shortcuts for these functions have also been redesigned.
- **EXPERIMENTAL:** Improved emulator startup speed. Now, without devices connected to the second PS/2 port, startup takes 7-8 tenths of a second. This could cause problems with PS/2 keyboard initialization—please report any failures.
- It is no longer necessary to repeatedly press keys to change the video mode on the PS/2 keyboard. You can just hold them down.
- Improved player mode: It will now correctly play non-standard loading schemes.
- Changed the alternative TR-DOS version to 5.05D, considered the most advanced and stable.
- Noted improvement in file indexing speed.
- The second PS/2 device is automatically adjusted on Antonio Villena's board to "Keyboard/Adapt. DB9" after flashing/updating to be able to use the board even without a ZX keyboard.
- The left and right keys can now be used to navigate the emulator menus. In the file browser, the left key also allows you to close the browser if it was invoked from a menu or move to the previous folder if you are on the first item.
- The functionality previously called "Player mode" is now called "Amplification" and now allows you to amplify the EAR signal, which is equivalent to the previous player mode, and/or the MIC signal, which allows you to amplify the output of the SAVE command to be able to record programs on real devices. The amplification of the EAR signal implies the suppression of any other sound from the emulator and is reflected in the volume indicator by substituting the acronym VOL with AMP.
- Improved ZX keyboard detection on Antonio Villena's board to avoid false positives on Lilygo or Olimex boards that use GPI34 or GPI39 for the reset button or audio loading.
- Minor performance improvements.
- Inverted tape polarity (fits better with some special cases).
- Set Issue 3 as the default in the 48K model.

### Removed

- Removed the unnecessary vertical sync compensation mechanism in VGA50 and CRT modes.

### Fixed

- Fixed a bug in video initialization in +2A mode that, under certain conditions, caused the video code of the 48/128 model to be used.
- Fixed a bug in the second PS/2 device menu in Portuguese that caused a reset.
- Fixed some bugs in external joysticks that could cause action blocks, in addition to other small adjustments.
- Fixed a problem introduced in previous versions with Issue 2 and Issue 3 emulation.
- Fixed a bug in the directory deletion function.
- Fixed shortcut to activate audio input on the ZX keyboard. It is now CS + SS + L.
- Fixed a problem with file access in the disk browser.
- Fixed the modelines of the Pentagon VGA50 and CRT TV that caused tearing.
- Fixed the TRD disk creation option.
- Fixed TRD and SCL files that did not appear in the disk browser.
- Fix for NVS item names that were too long and did not work correctly.
- Fix for the NVS value reset function (using 0 + Z at startup).
- Fix to prevent the ENTER key used as an exit key in the interface from propagating to the emulation.
- Fixed a problem with operation on boards without PSRAM.
- Fixed incorrect modeline in 16:9 video mode.
- Fixed a problem with creating .ESP snapshots with file names that were too short.

## 1.4.pr6.12 - 2025-04-25

Its changes are listed in [1.4.11](#1411---2025-08-11).

## 1.4.pr6.11 - 2025-04-06

Its changes are listed in [1.4.11](#1411---2025-08-11).

## 1.4.pr6 - 2025-03-31

Its changes are listed in [1.4.11](#1411---2025-08-11).

## 1.4.pr5.1 - 2025-03-14

Its changes are listed in [1.4.11](#1411---2025-08-11).

## 1.4.pr5 - 2025-03-13

Its changes are listed in [1.4.11](#1411---2025-08-11).

## 1.4.pr4 - 2025-02-11

Its changes are listed in [1.4.11](#1411---2025-08-11).

## 1.4.pr3.3 - 2024-12-09

Its changes are listed in [1.4.11](#1411---2025-08-11).

## 1.4.pr3.2 - 2024-12-04

Its changes are listed in [1.4.11](#1411---2025-08-11).

## 1.4.pr3.1 - 2024-12-03

Its changes are listed in [1.4.11](#1411---2025-08-11).

## 1.4.pr3 - 2024-12-02

Its changes are listed in [1.4.11](#1411---2025-08-11).

## 1.4.pr2 - 2024-11-28

Its changes are listed in [1.4.11](#1411---2025-08-11).

## 1.4.pr1 - 2024-11-25

Its changes are listed in [1.4.11](#1411---2025-08-11).

## 1.3.2 - 2024-10-28

### Fixed

- Fixed a problem with the snapshot menu in Portuguese language.
- Fixed an implementation error in loading .sp files that caused the loading of some files to fail.
- Fixed some problems with new virtual tape system and tape browser.

## 1.3.1 - 2024-10-07

Its changes are listed in [1.3.2](#132---2024-10-28).

## 1.3 - 2024-10-07

### Added

- Microdigital TK90X and TK95 models emulation with selectable ULA for TK models (Ferranti, Microdigital 50hz and Microdigital 60hz) and selectable TK90X v1, v2 and v3 (Rodolfo Guerra) ROMs.
- Possibility of using one TK90X custom ROM.
- Betadisk: new option to reset to TR-DOS, which also supports auto-start of trd or scl disks if inserted before reset.
- New option to disable Betadisk emulation.
- Complete overscan supported in CRT 15Khz mode (at 352x272 resolution for 50hz machines and 352x224 for 60hz ones).
- New accelerated speed modes at 125% and 150% with sound: to activate them, you need to use the same turbo key as always (CTRL + F2 on the PS/2 keyboard and CS+SS+T on the ZX keyboard. The OSD background will change color to reflect the selected turbo mode:
    * Blue -> Normal mode, 100% speed
    * Red -> 125% speed mode
    * Magenta -> 150% speed mode
    * Black -> Maximum speed mode (without sound)
- New support for Pedro Gimeno's emulator .sp format with support of .sp files with 16K ROM included (Shadow of the Unicorn i.e.). ESPectrum snapshots will save also the ROM to be able to save games of these titles
- New virtual tape system: now you can create empty tapes and fill them with support for SAVE command and block renaming, deleting and moving
- Added graphical keyboard layout help screens inspired by Gerton Lunter's Z80 emulator (adapted by Rodolfo Guerra and used with Gerton's knowledge and permission).
- Volume level is now saved and remembered between sessions.
- Tape isn't ejected after soft reset.
- Eject tape shortcut added: SHIFT+F6 or CS + SS + E in ZX kbd.
- Added Portuguese language.

### Changed

- File browser enhancements:
    * Improved file indexing algorithm: indexing is now a lot faster.
    * Sorting (and searching) is now case insensitive.
    * Expanded browser file name length support: up to 127 characters long.
    * Improved SD management and error conditions: emulator will show error message if can't find media. Also, now you can swap the card on the fly and the emulator will remount it.
- Border drawing size is extended horizontally on 360x200 (16:9) mode: now is 48 pixels wide on each side.
- Hardware info shortcut is now SHIFT+F1 and CS + SS + I in ZX kbd.

## 1.3.pr7 - 2024-09-24

Its changes are listed in [1.3](#13---2024-10-07).

## 1.3.pr6 - 2024-09-06

Its changes are listed in [1.3](#13---2024-10-07).

## 1.3.pr3 - 2024-08-16

Its changes are listed in [1.3](#13---2024-10-07).

## 1.2 - 2024-05-25

### Added

- **TZX file format support:** ESPectrum now can load TZX files with complete and top-notch support for every kind of block described in [revision 1.20](https://www.alessandrogrussu.it/tapir/tzxform120.html) of the format.
- **Accurate snow effect emulation** (as [described](https://spectrumcomputing.co.uk/forums/viewtopic.php?t=8240) by Weiv and MartianGirl).
- **New "fake" scanlines option for VGA video modes.**
- **New video options available:**
  - **Video/Render type:** For selecting between "Standard" mode and "Snow effect" mode (requires more computing power and is only needed to mimic exactly the behavior of a real Speccy that shows that effect, so 99.99% of the time, you're good with Standard mode).
  - **Video/Scanlines:** For enabling or disabling new "fake" scanlines.
- **New volume on-screen bar indicator.**
- **Enabled multimedia volume up and down keys support**.

### Changed

- **Performance Improvements:** ESPectrum is up to 20% faster on average in some scenarios thanks to a completely rewritten video render code and new CPU cycle optimizations.
- **Fixed a bug in the Z80 core** that caused a failure in the loader for Digital Integration games (ATF, Bobsleigh, TT-Racer).
- **Updated [Paul Farrow's ZX81+ IF2 ROM](http://www.fruitcake.plus.com/Sinclair/Interface2/Cartridges/Interface2_RC_New_ZX81.htm) to version 3.13, which includes the following enhancements:**
  - Added support for a few more pseudo high-resolution display drivers, e.g., Brian Lewis' "Pacman" and "Invaders".
  - Added support for two advanced low-resolution display techniques, utilized by several of Dr. beep's lo-res games, e.g., "LoadRunner".
  - Added support for ZX81 programs written in C using the z88dk development kit.
- **Added Spectrum+ special keys emulation to PS/2 keyboard:**
  - **TAB key** -> Extended mode
  - **CAPS LOCK** -> Spectrum Caps Lock
  - **GRAVE ACCENT** -> Edit
  - **SEMICOLON** -> Spectrum semicolon
  - **BACKSLASH** -> Spectrum double quote
  - **ESC** -> Break
- **Added new "TAB as fire 1" option to joystick PS/2 keyboard emulation:** This option assigns the TAB key the same function as RIGHT ALT: joystick fire 1. It also makes the GRAVE ACCENT key act as joystick fire 2 if Kempston emulation is selected. If this option is enabled, the TAB and GRAVE ACCENT keys will not behave as described in the previously described change.
- **Added new reset shortcuts to PS/2 keyboard:**
  - **LEFT ALT + BACKSPACE** -> Soft reset (resets Spectrum with autoload of the last loaded snapshot if present).
  - **CTRL + LEFT ALT + BACKSPACE** -> Reset Spectrum.
  - **CTRL + LEFT ALT + SUPR** -> Reset ESP32.
- **Firmware update:** From this version on, the firmware update file name for SD firmware update procedure needs to be "firmware.upg".

## 1.2rc1 - 2024-05-24

Its changes are listed in [1.2](#12---2024-05-25).

## 1.2beta3 - 2024-05-13

Its changes are listed in [1.2](#12---2024-05-25).

## 1.2beta2 - 2024-05-06

Its changes are listed in [1.2](#12---2024-05-25).

## 1.2beta1 - 2024-05-02

Its changes are listed in [1.2](#12---2024-05-25).

## 1.1.3.1 - 2024-04-09

Its changes are listed in [1.2](#12---2024-05-25).

## 1.1.3 - 2024-04-08

Its changes are listed in [1.2](#12---2024-05-25).

## 1.1.2.1 - 2024-04-05

Its changes are listed in [1.2](#12---2024-05-25).

## 1.1.2 - 2024-04-04

Its changes are listed in [1.2](#12---2024-05-25).

## 1.1.1 - 2024-03-06

Its changes are listed in [1.2](#12---2024-05-25).

## 1.1 - 2024-03-03

### Added

- Several user-selectable ROMs have been added: 48k Spanish, 128k Spanish, +2 English and Spanish and ZX81+ IF2 ROM by Paul Farrow.
- .P file (ZX81) loading support integrated in the same snapshot loading dialog as SNA and Z80 files. 128K and Paul Farrow ROM is auto-selected and .P file loaded instantly.
- Ability to choose the preferred architecture and ROM (including remembering the last one used). The emulator will start with the desired selection and will also use these preferences, appropriately, when loading .z80 files.
- Added option to flash and use custom ROMs, one for 48k model and one for 128k model of 16 and 32kb size each one.
- Expanded own snapshot space to 100 slots. In addition, the snapshots themselves will save (and load) info about the ROM used when it was taken, which allows you to also take snapshots of ZX81 games.
- Added poke introduction dialog: CTRL-F9 or CS+SS+O on ZX keyboard.
- Added shortcut to send NMI signal: CTRL + F10 or CS+SS+N on ZX keyboard.
- Added tape player mode. If selected, ESPectrum will output only boosted EAR sound so you can use ESPectrum as .tap file player sending its audio to a real ZX Spectrum machine.
- Added Rodolfo Guerra ROMs timing support to .tap loading routines: if you activate it and use some ROM from Rodolfo, ESPectrum will send .tap data at 4000bps speed.
- Added "turbo" mode shortcut (CTRL + F2 or CS+SS+T on ZX keyboard). It makes ESPectrum run "without brake" and at the maximum possible speed. Audio is disabled and the stats OSD turns red when turbo mode is activated.

### Changed

- Average emulator speed improved by 3.24%.
- SRAM optimizations (about 6 kb saved).
- Reduced interface click volume by about 66%.
- Improved response time and accuracy of calculations in the CPU statistics OSD.
- Stats OSD now can be cycled between tape loading (if there's some tape playing) and CPU stats using its keyboard shortcut.
- It's no longer necessary to create the folders /.c and /.p on the SD card for screenshots and own snapshots respectively. The emulator will create them automatically if needed.
- Help screen updated to reflect new shortcuts.

## 1.0.7 - 2024-02-23

Its changes are listed in [1.1](#11---2024-03-03).

## 1.0.6 - 2024-02-20

Its changes are listed in [1.1](#11---2024-03-03).

## 1.0.5 - 2024-02-20

Its changes are listed in [1.1](#11---2024-03-03).

## 1.0.4.1 - 2024-02-19

Its changes are listed in [1.1](#11---2024-03-03).

## 1.0.4 - 2024-02-19

Its changes are listed in [1.1](#11---2024-03-03).

## 1.0.3 - 2024-02-06

Its changes are listed in [1.1](#11---2024-03-03).

## 1.0.2 - 2024-01-28

Its changes are listed in [1.1](#11---2024-03-03).

## 1.0.1 - 2024-01-12

Its changes are listed in [1.1](#11---2024-03-03).

## 1.0 - 2023-12-29

> [!IMPORTANT]
> To be able to use new joystick system with ESPjoy, you have to use new firmware at: https://github.com/dacarsoft/DB9_2_Keyboard/tree/DB9_2_Keyboard_ESPectrum

### Added

- Improved SD file system support:
	* Folder support with top status bar showing current folder.
	* Autoindexing of folders with process info through progress bars. No need of manual regeneration of folder indexes from now on.
	* 48 character long file names (plus 4 for extension).
	* Bigger snapshot and tape file open dialog.
	* Special ascii characters support: á,à,ä,â,é,è,ë,ê,í,ì,ï,î,ó,ò,ö,ô,ú,ù,ü,û,Ñ,ñ,Ç,ç,¿,¡,º and ª.
	* Positioning at item on file list starting with A-Z or a-z pressing corresponding letter on PS/2 or ZX Keyboard (SS + letter).
	* Case insensitive search option: press F3 on PS/2 keyboard or F, B on ZX Keyboard and input search text to realtime filter item list.
	* Status bar with total number of items and current item focused on folder.
	* Name autoscroll (keeping focus for more than two seconds) for items with name longer than dialog width.
- New joystick system through ESPjoy DB9 to PS/2 converter (or DIY converter using ESPectrum joystick special scancodes):
	* Support of two up to 8 buttons joysticks.
	* Easy customization dialog: you can assign Spectrum keys, PS/2 special keys, Kempston actions or Fuller actions to any joystick input.
- Support of flashing new firmware through SD card: just put firmware file on SD root dir and select update option.
- New interface elements (progress bars and confirmation dialogs).
- Overwrite confirmation dialog added to snapshot save and SAVE command.
- New screen centering system for CRT 15Khz 50hz modes: use CRTL F5-F8 or CS+SS Z,X,C,V in ZX Keyboard.
- New hardware information dialog (CTRL-F1 or CS+SS+I on ZX kbd).

### Changed

- Z80 Core: Add accurate emulation of WZ according to the latest discoveries as described in https://spectrumcomputing.co.uk/forums/viewtopic.php?t=10555 Thanks to @redcode !
- Optimized video and port management routines (emulator is about 5% average faster than previous release).
- PS/2 joystick emulation improved: added Sinclair and Fuller type joystick emulation.
- Improved OSD: quicker response and more precise calcs.
- 16:9 70hz (360x200) modeline adjusted to better comply with IBM 720x400 standard.

### Fixed

- Solved rare sound mute bug after snapshot load.

## 1.0pr1.231213 - 2023-12-13

Its changes are listed in [1.0](#10---2023-12-29).

## 1.0pr1.231212.2 - 2023-12-12

Its changes are listed in [1.0](#10---2023-12-29).

## 1.0pr1.231212 - 2023-12-12

Its changes are listed in [1.0](#10---2023-12-29).

## 1.0pr1.231205 - 2023-12-05

Its changes are listed in [1.0](#10---2023-12-29).

## 1.0pr1.231204 - 2023-12-04

Its changes are listed in [1.0](#10---2023-12-29).

## 1.0pr1.231128 - 2023-11-28

Its changes are listed in [1.0](#10---2023-12-29).

## 1.0pr1.231120 - 2023-11-20

Its changes are listed in [1.0](#10---2023-12-29).

## 1.0pr1.231113 - 2023-11-13

Its changes are listed in [1.0](#10---2023-12-29).

## 1.0pr1.231111 - 2023-11-11

Its changes are listed in [1.0](#10---2023-12-29).

## 1.0pr1.231027 - 2023-10-27

Its changes are listed in [1.0](#10---2023-12-29).

## 1.0pr1 - 2023-10-26

Its changes are listed in [1.0](#10---2023-12-29).

## 1.0rc3 - 2023-10-22

### Added

- New Spectrum model: Pentagon 128.
- Betadisk emulation with read/write TRD & read only SCL support. Available in all Spectrum models.
- Dual PS/2 keyboard support at both ports of Lilygo & Olimex board.
- New option to tell emulator if there is a device connected to first PS/2 port on ESPectrum board or second PS/2 on Lilygo and Olimex board. This is useful to speed up boot process. Before this if you didn't have a device connected to the port, there was a delay while emulator tried to reset it.
- New option to select if you want cursor keys act as Spectrum cursor keys or Joystick emulation. It can be selected in menu or switched using Scroll Lock key. Regardless of cursor keys mode selected, joystick emulation will be always available at keypad cursor keys.
- Support for second fire button in Kempston emulation. It is binded to Slash key or Right Gui key.

### Changed

- Boot speed optimizations: now emulator boots in less than two seconds.
- Sna and z80 files load optimized.
- Cursor joystick emulation now sends 5678 and 0 again.
- Help screen now shows keys for ESPectrum board if emulator is running on it.
- You can use CS+SS+P as pause on ZX Keyboard.
- Pause message will not stay fixed on screen.

### Fixed

- Solved some bugs in z80 load: wrong R register, writing in ROM pages and uncompressed block load in v2 y v3 not implemented. Now, many z80 that didn't work before now load perfectly.
- Solved OSD bug after hard reset.

### Known issues

- In rare cases, sound doesn't get initialized on emu start or gets corrupted or muted after sna, z80 or snapshot load. Restarting ESP32 (using F12 or powering off/on) solves it always.

## 1.0rc3.pr5 - 2023-10-04

Its changes are listed in [1.0rc3](#10rc3---2023-10-22).

## 1.0rc3.pr4 - 2023-09-30

Its changes are listed in [1.0rc3](#10rc3---2023-10-22).

## 1.0rc3.pr3 - 2023-09-26

Its changes are listed in [1.0rc3](#10rc3---2023-10-22).

## 1.0rc3.pr2 - 2023-09-24

Its changes are listed in [1.0rc3](#10rc3---2023-10-22).

## 1.0rc3.pr1 - 2023-09-04

Its changes are listed in [1.0rc3](#10rc3---2023-10-22).

## 1.0rc2 - 2023-09-01

### Added

- Fast TAP file load implemented and selectable through Options/Storage menu.
- Ability to flash load or just insert tape from TAP file selector: use ENTER for flashload and SPACE for insert tape (ENTER and 0 in ZX keyboard).
- New Tape Browser (F7) which allows to navigate the tape and (re)start loading from any point.
- Tape status realtime OSD: if tape is loading OSD (F8) will change to reflect info about loading status.
- SAVE command is now trapped: if you use the command, it will save a .tap file in the SD card with the name you put between quotes.
- Emulation of "Early" and "Late" ULA timings. Now, with "Late timings"  the "128k Spectrum Timing Test" works perfectly.
- Spectrum 48K Issue 2 emulation is now selectable (Options/Other/48K Issue 2).
- Detection of different supported boards in software. Now, there's only one binary for all supported boards: Lilygo TTGO VGA32, Antonio Villena's ESPectrum and ESP32-SBC FabGL from Olimex.

### Changed

- Video system and CPU cycle optimizations resulting in ~10.65% of emulation speed boost.
- Changes to Z80 core to reflect block instructions behaviour as described in [https://github.com/hoglet67/Z80Decoder/ ... nted-Flags](https://github.com/hoglet67/Z80Decoder/wiki/Undocumented-Flags)
- Added changes in HALT instruction emulation as described in [https://github.com/jsanchezv/JSpeccy/co ... 0d1eb40cfd](https://github.com/jsanchezv/JSpeccy/commit/2a685f7e171a9f867b6de1e29d22530d1eb40cfd)
- Fixed screen bank switch timing. Now Patrik Rak's ptime.tap test works right. (We can also pass perfectly Weiv's ptime128.tap test, but it needs a more precise and slower drawing functions so we decided to leave faster drawing functions because it is a test not supported in most emulators and with no practical use. More info in [https://softspectrum48.weebly.com/notes ... -challenge](https://softspectrum48.weebly.com/notes/another-timing-challenge)
- The SPIFFS file system is no longer used. The SD card is the only storage option at this time and the settings are now stored in the NVS partition.
- F7 key is no longer "Stop tape" and F6 key changes from "Play/Pause tape" to "Play/Stop tape".
- F11 key is now a shortcut to "Hard reset" (CS + SS + Q in ZX keyboard).
- BMP screen capture changes to CS + SS + S in ZX keyboard.
- Reduced AY emulation RAM consumption in 6kb.
- Improved Kempston joystick emulation for reading also port 0xDF. Joystick works now right in Nonamed and probably other games.

### Known issues

- In rare cases, sound doesn't get initialized on emu start or gets corrupted or muted after sna, z80 or snapshot load. Restarting ESP32 (using F12 or powering off/on) solves it always.

## 1.0rc2.pr3.3 - 2023-08-22

Its changes are listed in [1.0rc2](#10rc2---2023-09-01).

## 1.0rc2.pr3.2 - 2023-08-10

Its changes are listed in [1.0rc2](#10rc2---2023-09-01).

## 1.0rc2.pr3.1 - 2023-08-10

Its changes are listed in [1.0rc2](#10rc2---2023-09-01).

## 1.0rc2.pr3 - 2023-08-06

Its changes are listed in [1.0rc2](#10rc2---2023-09-01).

## 1.0rc2.pr2 - 2023-08-01

Its changes are listed in [1.0rc2](#10rc2---2023-09-01).

## 1.0rc2.pr1.1 - 2023-07-25

Its changes are listed in [1.0rc2](#10rc2---2023-09-01).

## 1.0rc1.1 - 2023-07-24

### Fixed

- Fixed functions peek16 and poke16 to check if first and last byte of address are on different ram pages. This fixes problems detected on Cabal, 1k intros included in "Ahh... the tape loading era" and "Back to the gemba" demo speech samples.

## 1.0rc1.1.villena - 2023-07-24

The build of 1.0rc1.1 for the board of Antonio Villena, in the same release: see [1.0rc1.1](#10rc11---2023-07-24).

## 1.0rc2.pr1 - 2023-07-15

Its changes are listed in [1.0rc2](#10rc2---2023-09-01).

## 1.0rc1.villena - 2023-06-07

The build of 1.0rc1 for the board of Antonio Villena, in the same release: see [1.0rc1](#10rc1---2023-06-07).

## 1.0rc1 - 2023-06-07

### Added

- Support of real Spectrum 48k keyboard using [Antonio Villena's new ESPectrum board](https://antoniovillena.es/store/product/espectrum/). From now on, there will be two binaries: one for Lilygo VGA32 and similar boards and one for Villena's board.
- Support for three video modes: VGA Standard (60 and 70hz), VGA 33-40k 50hz and CRT 15k 50hz modes. For VGA 50hz modes you only need a monitor that supports them. CRT 50hz mode is supported in ESPectrum board through [Antonio Villena's VGA-Scart adapter](https://antoniovillena.es/store/product/vga-scart-cable/) (it also works in Lilygo board but a little hack, which we'll detail on ESPectrum website, is needed).
- You can switch between modes using the following key combinations during emu boot sequence and check later current video mode on lower bar of Help screen:
      - 1 + Q -> VGA Standard 4:3 (60hz)
      - 1 + W -> VGA Standard 16:9 (70hz)
      - 2 + Q -> VGA 40khz 50hz 4:3
      - 2 + W -> VGA 33khz 50hz 16:9
      - 3 + Q -> CRT 15khz 50hz 4:3
      - 3 + W -> CRT 15khz 50hz 16:9
      (On PS/2 keyboards you should alternate between the two keys. On ZX Spectrum keyboard you can keep both keys pressed)

### Changed

- More optimizations: improved emu speed.
- Improved menu system: you can move forward and backward menu levels flawlessly.
- Multicolor "ESPectrum" name on main menu.

### Known issues

- In rare cases, sound doesn't get initialized on emu start or gets corrupted or muted after sna, z80 or snapshot load. Restarting ESP32 (using F12 or powering off/on) solves it always.

## 1.0beta5.3 - 2023-04-25

### Added

- Added "Spectrum like" typematic rate delay and click sounds (48 and 128k versions) to menu and FKeys interactions.
- Added Help Screen as suggested by azesmbog.

### Changed

- Improved overall AY emulation quality and fixed AY chip detection (Now AY doesn't shows as YM)
- PS/2 keyboard revamped to meet Spectrum emulation standards: now both Shifts act as Spectrum Caps Shift and both Ctrls act as Spectrum Symbol Shift. The only "convenience" keys are now Backspace, comma and dot keys.
- Cursor joystick emulation now generates Caps Shift+Cursor keys and 0 as fire.
- Now, emu will not remember last snapshot loaded on restart. It will always boot to last used Spectrum ROM.

### Fixed

- Fixed AY envelope emulation. The problem with sound in "The Addams Family", and probably other titles, is solved.

### Known issues

- In rare cases, sound doesn't get initialized on emu start or after sna, z80 or snapshot load. Restarting ESP32 (using F12 or powering off/on) solves it always.

## 1.0beta5.2 - 2023-04-11

### Changed

- Updated pwm audio library to v1.1.1
- Sound and video sync is perfect now. This results in totally clean audio output. No more clicks, artifacts or desync issues.
- Better beeper emulation. Emulating EAR and MIC bits and output levels according to issue 2 ULA levels
- Better AY emulation. AY audio buffer is now built during frame. This makes effects like voice in Robocop work like charm.
- AY vs. Beeper output levels adjusted.

### Fixed

- Sometimes, after emu start or after sna, z80 or snapshot load, sound isn't as clean as usual. This is fixed.

### Known issues

- In rare cases, sound doesn't get initialized on emu start or after sna, z80 or snapshot load. Restarting ESP32 (using F12 or powering off/on) solves it always.

## 1.0beta5.1 - 2023-04-01

### Fixed

- AY envelope type register management was incorrect. It is now corrected and everything sounds ok.

## 1.0beta5 - 2023-03-29

### Added

- AY-3-8912 emulation complete!

### Changed

- Sound quality improved a lot through better comprension and use of pwm_audio lib.
- Improved border management in Ports::output. It solves a glitch in Escher2 48K and ULA128 Timing test which where driving me crazy
- More optimizations: emu is a little bit faster.
- Optimized RAM memory consumption. Emu should be more stable now and now there's more RAM free for future improvements

### Fixed

- Corrected a bug in delay calcs which produced hangs after more than about 1,19 hours with a menu opened.

## 1.0beta4 - 2023-03-06

### Added

- Floating bus emulated!
- Active mode (48K, 128K) now shows on main menu.
- AY emulation is now selectable in 48K mode.
- Joystick mode (Cursor, Kempston) selectable in realtime.
- Cyclic menu movement.

### Changed

- Optimized video generation (about 10% speed boost).
- Optimized memory access and contention code (about 10% speed boost too).
- Perfect timings in 48K and 128K mode.
- Changed arch and rom selection to machine selection: ZX Spectrum 48K and ZX Spectrum 128K. Sinclair ROM in both cases.
- Moved sound post proccessing to second core.

### Fixed

- Beeper sound generation lag fixed in 128K mode.
- Arch bug on SNA and Z80 load corrected.

## 1.0beta3 - 2023-02-18

### Added

- Interface localization in English and Spanish.
- Support for US English, Spanish, German, French and UK British keyboard layouts.
- New directory index system for supporting BIG number of files in SNA, Z80 and TAP directories (check README.md for details)

### Changed

- Kempston emulation activated by default and moved to Keypad direction keys and Right Alt.

### Fixed

- Fix for 16:9 screen not correctly centered.

## 1.0beta2 - 2023-02-08

### Added

- BMP screen capture: use PrtScr to dump a screen capture in BMP format to /scr directory on SD Card.

### Fixed

- Fixed boot if SD Card was selected as storage and no SD Card inserted.

## 1.0beta1 - 2023-02-08

First beta release.
