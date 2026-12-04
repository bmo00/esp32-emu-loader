# loader-retroespmachine

Boot menu for the **TTGO VGA32** (ESP32, 4 MB flash, PS/2 keyboard, VGA, microSD) that runs the
emulators of [www.retroespmachine.com](https://www.retroespmachine.com): ESPectrum (ZX Spectrum),
CPCESP (Amstrad CPC) and MSPX (MSX).

The emulator images are kept on the microSD card. Choosing one flashes it into the emulator slot of
the board, restores the settings it had the last time it ran and starts it. Pressing the reset button
or powering the board on returns to the menu.

<img src="docs/images/menu.png" width="480" alt="Main menu">

## Contents
- [Installation](#installation)
- [microSD card](#microsd-card)
- [Menu](#menu)
- [Video modes](#video-modes)
- [Emulator settings](#emulator-settings)
- [loader.ini](#loaderini)
- [Saved settings](#saved-settings)
- [Fingerprints](#fingerprints)
- [Flash layout](#flash-layout)
- [Building](#building)
- [Tools](#tools)
- [Limitations](#limitations)
- [Thanks](#thanks)

## Installation
The files are in the [releases](../../releases); `<version>` is the number of the release. Back up
the board first:

    esptool.py --chip esp32 read_flash 0 0x400000 backup.bin

First installation (erases the whole flash):

    esptool.py --chip esp32 erase_flash
    esptool.py --chip esp32 --baud 460800 write_flash 0x0 loader-full-<version>.bin

Updates, keeping the settings and the loaded emulator:

    esptool.py --chip esp32 --baud 460800 write_flash 0x220000 loader-update-<version>.bin

| File | Address | Use |
|---|---|---|
| `loader-full-<version>.bin` | `0x0` | first installation, after `erase_flash` |
| `bootloader.bin` | `0x1000` | only when a release changes the bootloader |
| `loader-update-<version>.bin` | `0x220000` | loader updates |
| `loader.ini.example` | | every option of `loader.ini` |
| `sd.zip` | | folders for the microSD card |

Then unzip `sd.zip` in the root of the card (FAT32) and copy the emulator images into their folders.
The loader version is shown in the bottom right corner of the menu.

## microSD card

    /loader.ini                              settings (created on the first start)
    /.loader/firmwares/espectrum/*.bin       ESPectrum images
    /.loader/firmwares/cpcesp/*.bin          CPCESP images
    /.loader/firmwares/mspx/*.bin            MSPX images
    /.loader/settings/<emulator>/<version>/  settings saved by the loader for each version
    /.loader/settings/<emulator>/            also: last (version saved last), selected (version
                                             booted last), arch (CPCESP model)
    /.loader/cache/                          fingerprints and compatibility; rebuilt when missing

The firmware folders may contain subfolders (for example `Releases/` and `Prereleases/`), up to three
levels. Files other than `.bin` and `.zip` (such as `.upg`) are ignored. Any other folder inside
`/.loader/firmwares` gets its own entry in the menu.

### Zip files
Images may also be kept compressed in `.zip` files, alone or several in one file. Each `.bin` inside
a zip is a version of the emulator of the folder, named after that `.bin` (its folder inside the zip
does not matter). The image is decompressed while it is flashed, with the inflate code of the ESP32
ROM and about 44 KB of memory; nothing is written to the card. Entries stored or compressed with
deflate are supported; encrypted entries and ZIP64 files are listed as not compatible. Fingerprints
and compatibility are those of the `.bin` inside, and the saved settings follow its name, so moving
an image into a zip keeps them.

### File names
`<emulator><separator><version>.bin`, case insensitive, with `-`, `_`, `.` or a space as separator.
The official names work as they are:

    ESPectrum.1.5.rc2.1.bin    CPCESP 0.84.1 alpha.bin    CPCESP-1.0.bin    MSPX.0.27.683.alpha.bin

### Release kinds
The kind of release comes from the version text:

| Text in the version | Kind |
|---|---|
| `alpha` | alpha |
| `beta` | beta |
| `pr`, `pre` | prerelease |
| `rc` | release candidate |
| none of them | stable |

Versions are sorted by their numbers, newest first. Within the same number the order is stable,
release candidate, prerelease, beta, alpha; a `hotfix` goes before the plain build. The newest
stable version that can run is preselected, unless another one was booted last.

### Compatibility
Images of ESPectrum 1.0 and earlier use a SPIFFS partition and another partition table, which this
layout does not have. They are listed in red and are not flashed. `tools/check_firmware.py` reports
which images fit (see [Tools](#tools)).

## Menu
| Key | Action |
|---|---|
| Left / Right | Emulator |
| Up / Down | Version |
| Page Up / Page Down | 10 versions up or down |
| Home / End | Newest / oldest version |
| Enter | Boot the selected version |
| Delete | Delete the saved settings of the selected version (asks first) |
| F | Filter: all, stable, release candidate, prerelease, beta, alpha |
| V | Video modes |
| O | Options |
| C | Thanks screen |
| F1 | Help |
| Ctrl+Alt+Delete, F12 | Restart the loader |

When an emulator is already loaded, or `default=` is set in `loader.ini`, it starts after
`autoboot` seconds unless a key is pressed.

### Options (O)
<img src="docs/images/options.png" width="480" alt="Options screen">

| Option | Values |
|---|---|
| Language | English, Español, Português, Italiano, Français |
| Verify firmwares (SHA-256 fingerprint) | on / off |
| Apply the video mode to the emulators | on / off |
| Write the log file (`/loader.log`) | on / off |

Leaving the screen saves the options to `loader.ini` and applies them at once.

## Video modes
The loader uses the video modes of CPCESP 1.0: the same numbers, the same keys to hold at power on and
the same timing (read from the official image with `tools/video_modes.py`).

| # | Keys | Mode | Horizontal | Vertical |
|---|---|---|---|---|
| 0 | 1+Q | VGA 384x288 60Hz | 35.4 kHz | 59.1 Hz |
| 1 | 2+Q | VGA 400x300 60Hz | 37.9 kHz | 60.3 Hz |
| 2 | 3+Q | VGA 720x288 60Hz | 35.8 kHz | 60.0 Hz |
| 3 | 1+W | VGA 384x288 50Hz | 31.3 kHz | 50.1 Hz |
| 4 | 2+W | VGA 400x300 50Hz | 31.3 kHz | 50.1 Hz |
| 5 | 3+W | VGA 720x288 50Hz | 31.3 kHz | 50.1 Hz |
| 6 | 1+E | CRT 384x288 50Hz | 15.6 kHz | 50.1 Hz |
| 7 | 2+E | CRT 384x288 50Hz (same as 6) | 15.6 kHz | 50.1 Hz |
| 8 | 3+E | CRT 768x288 50Hz | 15.6 kHz | 50.1 Hz |
| 9 | 4+W | VGA 720x576 50Hz | 31.3 kHz | 50.1 Hz |

The menu is drawn in a 320x240 area in the middle of the screen (352x272 in the CRT modes, which
leaves room for `center_x` and `center_y`). The 720 and 768 pixel wide modes are drawn with half the
pixels at half the pixel clock, which gives the same signal.

<img src="docs/images/video-modes.png" width="480" alt="List of video modes">

How the mode is chosen:
- **Keys held at power on** select the mode at once.
- **V** opens the list of modes. The chosen one restarts the loader and is kept if Enter is pressed
  within 10 seconds; otherwise the previous mode returns.
- **Mode search**: with `video=auto` (the default, so also on the first start) or holding V alone at
  power on, the modes are shown one after another, `scan_seconds` each, starting with the most
  compatible ones. Enter keeps the mode on screen.

## Emulator settings
Each emulator keeps its settings in the NVS partition, in a namespace of its own. With the option
*Apply the video mode to the emulators* (`video_sync=1`), the loader writes the key `videomode`
(an unsigned 8 bit integer) before starting the emulator.

### Namespaces
| Emulator | Versions | Namespace |
|---|---|---|
| ESPectrum | 1.1 to 1.4.x | `storage` |
| ESPectrum | 1.5 | `espectrum` |
| CPCESP | 0.84.1 and later | `cpcesp` |
| MSPX | all | `espectrum` |

### Value written for each loader mode
| Loader mode | CPCESP 1.0 | CPCESP 0.84.1 to 0.90 | ESPectrum, MSPX |
|---|---|---|---|
| 0 VGA 384x288 60Hz | 0 | 0 | 0 |
| 1 VGA 400x300 60Hz | 1 | 1 | 0 |
| 2 VGA 720x288 60Hz | 2 | 2 | 0 |
| 3 VGA 384x288 50Hz | 3 | 3 | 1 |
| 4 VGA 400x300 50Hz | 4 | 4 | 1 |
| 5 VGA 720x288 50Hz | 5 | 5 | 1 |
| 6 CRT 384x288 50Hz | 6 | 6 | 2 |
| 7 CRT 384x288 50Hz | 7 | 7 | 2 |
| 8 CRT 768x288 50Hz | 8 | 8 | 2 |
| 9 VGA 720x576 50Hz | 9 | 5 | 1 |

`videomode` in ESPectrum and MSPX: 0 standard VGA at 60 Hz, 1 VGA at the frequency of the emulated
machine (50 Hz, or 60 Hz for NTSC machines), 2 CRT at 15 kHz. Their resolution is their own setting
(`asp169` in ESPectrum: 320x240 4:3 or 360x200 16:9) and is not changed. CPCESP 0.84 uses another
table of modes, so its settings are left unchanged.

### Notes per emulator
- **CPCESP** treats settings without the key `arch` (the CPC model) as a first start: it saves its
  defaults and does not read the rest, `videomode` included. When `arch` is missing, the loader
  writes it too: the model used last by any CPCESP version (`settings/cpcesp/arch`), or `6128`. CPCESP 1.0 also keeps a
  settings version in `version` (1000099).
- **ESPectrum 1.5** starts with clean settings: the settings of 1.4 versions are not offered to it.
- **MSPX** uses the C-BIOS included in the image unless an MSX BIOS is on the card
  (`/.mspx/rom/msx1p.rom` or `msx1n.rom`).

### Keys at power on in the emulators
| Emulator | Digit | Letter |
|---|---|---|
| CPCESP | resolution: 1 384x288, 2 400x300, 3 720/768 wide (4+W: 720x576) | Q VGA 60 Hz, W VGA 50 Hz, E CRT |
| ESPectrum | 1 VGA 60 Hz, 2 VGA 50 Hz, 3 CRT | Q 4:3, W 16:9 |

ESPectrum also deletes all its settings with 0+Z.

## loader.ini
Created on the first start; it can be edited on a PC (comments are kept), and the loader writes
the values changed from the menu. [`tools/loader.ini.example`](tools/loader.ini.example) describes
every option.

| Option | Values | Default |
|---|---|---|
| `autoboot` | seconds before booting the loaded or default version, 0 to wait for a key | 3 |
| `default` | `espectrum`, `espectrum/1.4.11`, `cpcesp/CPCESP 0.84.1 alpha`... (empty: the loaded one) | empty |
| `video` | `auto`, `vga384_60`, `vga400_60`, `vga720_60`, `vga384_50`, `vga400_50`, `vga720_50`, `crt384`, `crt384_2e`, `crt768`, `vga720x576_50`, or the number | `auto` |
| `scan_seconds` | time on each mode during the mode search, 2 to 10 | 3 |
| `video_sync` | 1 writes the video mode into the emulator settings | 1 |
| `center_x`, `center_y` | position of the menu in the CRT modes, -16 to 16 | 0 |
| `language` | `en`, `es`, `pt`, `it`, `fr` | `en` |
| `filter` | `all`, `stable`, `rc`, `prerelease`, `beta`, `alpha` | `all` |
| `verify` | 1 checks the SHA-256 fingerprint of each image | 0 |
| `sd_khz` | SD card clock in kHz, 400 to 40000; 19000 is the value ESPectrum uses | 19000 |
| `log` | 1 writes `/loader.log` | 0 |

## Saved settings
- Before flashing another version, the NVS partition of the running emulator is saved to
  `/.loader/settings/<emulator>/<version>/nvs.bin`. If the emulator modified its own image (for example with
  its update function), the image is saved too and used instead of the file on the card, until that
  file changes.
- Every copy is read back and checked (size and CRC32) before it replaces the previous one, which is
  kept as `nvs.bin.prev`. A damaged copy is replaced by the previous one; if neither is valid, the
  loader asks before starting with empty settings. Copies that did not change are not written again.
- The first time a version is booted, the loader offers the settings of the last version used of the
  same emulator, when both have the same first two version numbers (1.5.rc5 and 1.5.rc6).
- Delete in the menu removes the saved settings of a version.

Flashing reads the image once, from start to end, and writes only the flash sectors that differ
from it; when the first sector of a 64 KB block changes, the whole block is erased.

## Fingerprints
With `verify=1` the loader computes the SHA-256 of each image while the menu waits for keys (the
selected version first), caches it in `/.loader/cache/sha256.cache` and compares it with a database built
into the firmware ([`tools/firmware_db.csv`](tools/firmware_db.csv)).

The database holds 54 confirmed images: the ESPectrum releases on GitHub, CPCESP 0.84.1 and 0.85
(repository CPCESP_alpha), CPCESP 1.0 and MSPX 0.1 alpha from the web pages, and the pre-releases
distributed to beta testers and patrons (ESPectrum 1.3.pr3 to 1.5.rc6, CPCESP 0.84 to 0.90.pr9, MSPX
0.27.683). `tools/make_db.py add` adds more as known; changing their source to `official` in the CSV
confirms them.

| Mark | Meaning |
|---|---|
| verified | a confirmed copy: official download, or an image supplied for this project |
| known | added with `tools/make_db.py add`, not confirmed yet |
| unknown | not in the database |
| does not match | the name or the folder says a version of the database, but the contents differ; the loader asks before booting it |
| checking | not computed yet |

A file in the database is shown with its real version, whatever its name.

## Flash layout

    address    partition        size      contents
    0x000000  +----------------+---------+
              | (reserved)     |    4 KB |
    0x001000  +----------------+---------+
              | bootloader     |   28 KB | opens the menu on power on, reset button or loader restart
    0x008000  +----------------+---------+
              | partition table|    4 KB |
    0x009000  +----------------+---------+
              | nvs            |  212 KB | settings of the loaded emulator
    0x03E000  +----------------+---------+
              | otadata        |    8 KB | app started after other resets
    0x040000  +----------------+---------+
              | esp0           | 1920 KB | emulator slot
    0x220000  +----------------+---------+
              | loader         |  512 KB | this menu (factory partition)
    0x2A0000  +----------------+---------+
              | esp1           | 1344 KB | spare slot, for updates made by an emulator
    0x3F0000  +----------------+---------+
              | ldrstate       |   64 KB | what is loaded in esp0
    0x400000  +----------------+---------+

`nvs`, `otadata` and `esp0` have the offsets of the official emulator images, so their apps run
unchanged. Emulators are started with a reset of the RTC domain too, as ESPectrum does for its own
hard reset. The partition table is `partitions.csv`.

## Building
ESP-IDF 4.4.8 with Arduino-ESP32 2.0.17 and FabGL as components:

    git clone --depth 1 -b 2.0.17 https://github.com/espressif/arduino-esp32 components/arduino
    git clone https://github.com/fdivitto/FabGL components/fabgl
    git -C components/fabgl checkout 484eeac
    git -C components/fabgl apply ../../patches/fabgl-keyboard-boot-keys.patch
    npm install playwright && npx playwright install chromium
    node tools/make_assets.js
    idf.py build

- `patches/fabgl-keyboard-boot-keys.patch` removes the "set scancode set 2" command FabGL sends after
  resetting the keyboard; many keyboards forget the keys held down after it (ESPectrum's FabGL does
  the same).
- `tools/make_assets.js` downloads the logos and flags from the official sites and writes
  `main/generated/assets.inc`. They belong to their authors and only appear in this repository in
  the screenshots of `docs/images`; without them the firmware builds and the menu shows text.
- `sdkconfig.defaults` selects newlib-nano formatting, no IDF log or error name strings and silent
  assertions, to keep the image small.
- Releases are built by the GitHub Actions workflow `.github/workflows/release.yml` (Actions ->
  Release -> Run workflow), from a branch, tag or commit. The version is `version.txt`, the tag
  `v<version>`, and the description of the release is the section of that version in
  [`CHANGELOG.md`](CHANGELOG.md) (`tools/release_notes.py`). The optional `version` input names the
  run ("Release 1.0.0") and must match `version.txt`. An existing release is only rebuilt with the
  `replace` option.
- `tests/run.sh` builds the parts that do not depend on the ESP32 (catalogue, `loader.ini`, card
  storage, flash writing, fingerprints, video modes, zip reading) for the PC and runs them, with the
  copy of miniz in ESP-IDF for inflate and zips made by `tests/make_zips.py`. It uses `c++`, or
  `CXX="python -m ziglang c++"` after `pip install ziglang`.

## Tools
| Tool | Use |
|---|---|
| `tools/check_firmware.py <files or folders>` | which emulator images (`.bin`, or inside `.zip`) fit the emulator slot |
| `tools/video_modes.py <files or folders>` | prints the video mode table, size and SHA-256 of each image (`.bin`, or inside `.zip`) |
| `tools/make_db.py add <folders>` | adds images to the fingerprint database; `tools/make_db.py` regenerates `main/firmware_db.inc` |
| `tools/preview.js` | renders the menu screens into `out/preview` (the images in `docs/images` come from it) |
| `tools/demo_preview.sh` | renders frames of the thanks screen into `out/preview/demo.png` |
| `tools/release_notes.py <version>` | prints the section of `CHANGELOG.md` for a version |

## Limitations
- `esp1` has 1344 KB, so the update function of the emulators does not fit for ESPectrum and CPCESP
  images larger than that. To update, add the new image to the card.
- ESPectrum 1.0 and earlier cannot run with this partition layout.
- The menu only reads the PS/2 keyboard on the first port.

## Thanks
To Eremus, author of ESPectrum, CPCESP and MSPX: this loader only exists because of his work. And to
everyone who helped build them, the patrons, donors, beta testers and the RetroESPMachine community.
The C key shows a small demo dedicated to them (`main/demo.cpp`).

`bootloader_components/main` is based on the ESP-IDF bootloader (Apache 2.0). Emulator images are
not included.
