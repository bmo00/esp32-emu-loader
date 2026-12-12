# CPCESP: version history

[README](../../README.md) · [ESPectrum](espectrum.md) · [CPCESP](cpcesp.md) · [MSPX](mspx.md)

CPCESP, the Amstrad CPC emulator. Releases on [GitHub](https://github.com/EremusOne/CPCESP_alpha/releases) (0.84.1, 0.85) and the web of the author (1.0); prereleases on Patreon, or private.

The changes of each version as the author published them, in the order they were published, newest first, in the style of [Keep a Changelog](https://keepachangelog.com/): Added, Changed, Fixed. The changes of test versions and of builds for patrons are listed once, in the version that includes them. Versions handed out privately are not listed. *Kind* is how the loader classes each version (its filter F).

| Version | Kind | Where | Date | Notes |
|---|---|---|---|---|
| [1.0](#10---2026-11-08) | release | web | 2026-11-08 | yes |
| [1.0.rc3](#10rc3---2026-11-03) | release candidate | Patreon | 2026-11-03 | yes |
| [1.0.rc2](#10rc2---2026-10-18) | release candidate | Patreon | 2026-10-18 | yes |
| [1.0.rc1](#10rc1---2026-10-12) | release candidate | Patreon | 2026-10-12 | yes |
| [0.90.pr9](#090pr9---2025-12-20) | alpha | Patreon | 2025-12-20 | yes |
| [0.90.pr8](#090pr8---2025-12-15) | alpha | Patreon | 2025-12-15 | yes |
| [0.90.pr5](#090pr5---2025-11-20) | alpha | private | 2025-11-20 | not known |
| [0.90.pr4](#090pr4---2025-08-03) | alpha | Patreon | 2025-08-03 | yes |
| [0.90.pr3](#090pr3---2025-07-24) | alpha | Patreon | 2025-07-24 | yes |
| [0.90.pr2](#090pr2---2025-07-18) | alpha | private | 2025-07-18 | not known |
| [0.90.pr1.2](#090pr12---2025-07-07) | alpha | private | 2025-07-07 | not known |
| [0.90.pr1.1](#090pr11---2025-07-01) | alpha | private | 2025-07-01 | not known |
| [0.90.pr1](#090pr1---2025-07-01) | alpha | private | 2025-07-01 | not known |
| [0.85 alpha](#085-alpha---2025-06-13) | alpha | GitHub | 2025-06-13 | yes |
| [0.86.pr1](#086pr1---2025-06-02) | alpha | private | 2025-06-02 | not known |
| [0.85.pr3](#085pr3---2025-06-02) | alpha | private | 2025-06-02 | not known |
| [0.85.pr2](#085pr2---2025-06-02) | alpha | private | 2025-06-02 | not known |
| [0.85.pr1](#085pr1---2025-05-27) | alpha | private | 2025-05-27 | not known |
| [0.84.1 alpha](#0841-alpha---2024-07-07) | alpha | GitHub | 2024-07-07 | yes |
| [0.84 alpha](#084-alpha---2024-06-23) | alpha | Patreon | 2024-06-23 | yes |

## 1.0 - 2026-11-08

If you are updating from 0.85 alpha, this release includes everything from the 0.90 alpha prereleases and everything done since. Please read before updating:

### Added

#### Video

- New CRTC 0 based on the Retro Virtual Machine implementation. All games tested work, including Relentless, Super Cauldron, Prehistorik 2, Pinball Dreams and The Abduction of Oscar Z amongst others. Most demanding demos also work perfectly: Batman Forever, PHX, From Scratch, One Screen Colonies, Scroll Factory and Still Rising amongst others.
- Added CRTC type 1, working perfectly with Rupture For Dummies effect (seen in DSC 4's monster).

#### Disk

- Added the possibility to create blank disks: Data, System, PARADOS 41, PARADOS 80, ROMDOS D1 and unformatted. Use SHIFT+N on file browser while using all files mode or disk mode.
- Added two drives to emulated models with disk support.
- Added disk write support with two write modes: Auto and Offline. In Auto mode, data is written on disk by another task; when the disk is ejected pending data is written automatically. In Offline mode, the disk is asked to be written on eject.

#### Tape

- Load CDT and CSW tape files, or real audio through the audio input.
- Fast load: tapes load much faster, with the same result as loading in real time. It covers the firmware loader and many turbo loaders (Speedlock, Alkatraz, Ocean's level loader and several others). Loaders it doesn't recognise load with accelerated emulation which switches itself off once the motor stops or the program is running.
- Auto load: auto typing of load commands in every model and rom (works with the French AZERTY keyboard).
- Create empty tapes from the interface and SAVE to them. The firmware's long waits are skipped, so SAVE"TEST" takes a few seconds instead of minutes.
- With no tape inserted, the cassette output can go to the audio output at full scale, so you can record on a real cassette recorder.
- Tape browser (F7): lists CPC files with name, type, block and address. You can rename, delete and move files on writable tapes.
- OSD with tape type, scrolling name, play/stop icon, block number and percentage. F6 toggles play and stop.
- Added tape files and audio in monitor options to hear CDT or CSW virtual tapes or external source sound when audio in is active.

#### Audio

- Improved AY-3-8910 emulation with stereo (ABC/ACB) on stereo boards like the ESPectrum+ board and the RobGo_RG stereo version.

#### SNA snapshots

- Standard SNA snapshots can be created anywhere from the file browser using the "New" shortcut.

#### Languages and ROMs

- Spanish and French ROMs for the 464 and 6128 (the 664 has English only), selectable in Options.
- Disc ROM choice: AMSDOS 0.5 or ParaDOS 1.2.
- French interface, alongside English and Spanish.

#### Interface

- New main menu with new color scheme: right opens submenus and left closes them.
- New file browser with several improvements and new file management options: New, Mkdir, Rename and Delete.
- File info card added to file browser with floating and fixed selectable display.
- Very improved and faster file indexing code.
- Full codepage 850 Amstrad style variable-width font added to the interface, so more characters are displayed at a time in menus and file browsers.

#### Hardware

- New board detection code with manual confirmation on first boot.
- Reorganized function keys (CTRL+F1 displays all of them).
- F4: active disk drive (A/B), with SHIFT+F4 to eject and CTRL+F4 to flip the disk.
- F6: snapshot browser with its own folder. F7: quick snapshot.
- New welcome, About, help, and hardware information screens.
- Credits are disabled in this version; they will return in 1.0.

### Changed

- Snapshots (.sna) made with versions older than 0.90 may not work correctly, because the PPI changed.
- For best results, start from a clean NVS: use "Erase" before flashing new firmware. Settings are now versioned, and the emulator detects your board on first boot and asks you to confirm it.
- CPCESP still requires PSRAM and a PS/2 keyboard.
- Performance work in the Z80 loop and the CRTC: faster HALT handling, batched drawing and cheaper mode changes. While loading a tape in real time at 720 px, a frame costs about 27 % fewer cycles.
- Z80 timings adjusted for the CPC. Emulation speed is now correct, and Robocop's synthetic voice has the right pitch.
- New 8255 PPI based on the Retro Virtual Machine's.
- Snapshot saving and loading adapted to the new CRTC0.
- The CPU/FPS OSD (F8) is now shown at the top, and the window is shifted 20 pixels down.
- The disk drive is no longer available on the CPC 464, as on the real machine.
- The volume OSD was readjusted.
- PSRAM run speed increased to 80 MHz.

### Fixed

- New PPI fixed keyboard problems in Barbarian, Match Point II and Golden Tail, amongst other games.
- Disk controller: better handling of damaged, incorrect or non-standard disks, which fixes "R-Type Reloaded" and "Lo mejor de Dinamic (S) (1988)".
- Keys are no longer left pressed after entering and leaving the interface.
- Fixed a line lost in the monitor model, which made the logo in One Screen Colonies' scroller jump up one line.
- A full-volume AY no longer wraps around at 150 % speed.

## 1.0.rc3 - 2026-11-03

Its changes are listed in [1.0](#10---2026-11-08).

## 1.0.rc2 - 2026-10-18

Its changes are listed in [1.0](#10---2026-11-08).

## 1.0.rc1 - 2026-10-12

Its changes are listed in [1.0](#10---2026-11-08).

## 0.90.pr9 - 2025-12-20

Its changes are listed in [1.0](#10---2026-11-08).

## 0.90.pr8 - 2025-12-15

Its changes are listed in [1.0](#10---2026-11-08).

## 0.90.pr5 - 2025-11-20

*Notes not known yet.*

## 0.90.pr4 - 2025-08-03

Its changes are listed in [1.0](#10---2026-11-08).

## 0.90.pr3 - 2025-07-24

Its changes are listed in [1.0](#10---2026-11-08).

## 0.90.pr2 - 2025-07-18

*Notes not known yet.*

## 0.90.pr1.2 - 2025-07-07

*Notes not known yet.*

## 0.90.pr1.1 - 2025-07-01

*Notes not known yet.*

## 0.90.pr1 - 2025-07-01

*Notes not known yet.*

## 0.85 alpha - 2025-06-13

### Added

- Joystick1 support via PS/2 emulation using cursor keys: Can be enabled/disabled from the menu or with the Scroll Lock key. The keyboard LED indicates whether the option is active.
- Option to toggle fire button mappings for PS/2 joystick emulation: In normal mode, FIRE1 → LGUI and RALT, FIRE2 → LALT and RGUI. In "switched" mode, FIRE1 → LALT and RGUI, FIRE2 → LGUI and RALT.
- Load and save custom snapshots (Load with F3, Save with F4): The interface style and functionality are still similar to previous ESPectrum versions. In the future, this will be unified with ESPectrum. Currently, files are saved in the .p folder and are standard version 2 .sna files, compatible with any other Amstrad CPC emulator.
- Added the ability to use the COPY key on the Amstrad Mini as ENTER in the interface (Requires a firmware update for the Arduino Nano in the Amstrad Mini).

### Changed

- Improved SNA support: Supports SNA v1, v2, and v3 and automatically selects the correct machine for each file.

### Fixed

- Improved AY emulation (voice synthesis now sounds ok in Robocop).

## 0.86.pr1 - 2025-06-02

*Notes not known yet.*

## 0.85.pr3 - 2025-06-02

*Notes not known yet.*

## 0.85.pr2 - 2025-06-02

*Notes not known yet.*

## 0.85.pr1 - 2025-05-27

*Notes not known yet.*

## 0.84.1 alpha - 2024-07-07

First alpha release on GitHub.

## 0.84 alpha - 2024-06-23

*In Spanish: the post has no English version.*
Primera versión (alpha) de CPCESP, el emulador de Amstrad del proyecto. Es un firmware completo, independiente de ESPectrum.
Necesita PSRAM: por ahora solo funciona en la Lilygo TTGO VGA32, en la ESP32-SBC-FabGL de Olimex y en placas DIY con PSRAM conectada como en ellas.

### Changed

- Emulación CPC 464, 664 y 6128
- Modo de vídeo: 384x288 60hz, 50hz y CRT (con overscan)
- Emulación Z80 perfecta (la misma que ESPectrum)
- Emulación CRTC aún algo básica (a nivel de línea) y con soporte de modos 0 y 1. El modo 2 es "fake" ya que no se soporta la resolución real.
- Emulación AY muy correcta (es la misma que la de ESPectrum aunque hay algún pequeño glitch a solucionar).
- Soporte teclado completo CPC (la tecla COPY está en la tecla END del teclado PS/2).
- Soporte (muy simple y aún inestable) de SNA de 64kb
- Soporte de archivos DSK (algo simple también pero bastante funcional)
