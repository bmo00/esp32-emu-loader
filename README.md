# ESP32 Emu Loader

**English** · [Español](README.es.md)

Boot menu for ESP32 boards with VGA and an SD card slot (Lilygo TTGO VGA32, ESPectrum, ESPectrum+,
Olimex ESP32-SBC-FabGL, RobGo-RG+; see [Boards](docs/en/controllers.md#boards)) that runs the emulators
ESPectrum (ZX Spectrum), CPCESP (Amstrad CPC) and MSPX (MSX).

> **Independent project.** ESP32 Emu Loader is not an official product: the author of ESPectrum,
> CPCESP and MSPX does not make it or give support for it. Please report problems with the loader in
> the [issues of this repository](https://github.com/bmo00/esp32-emu-loader/issues), not to the
> emulators.

The emulator images are kept on the SD card. Choosing one flashes it into the emulator slot of the
board, restores the settings it had the last time it ran and starts it. Pressing the reset button or
powering the board on returns to the menu. New images can also be sent over WiFi from a browser or
downloaded from GitHub, without taking the card out. Keyboards (PS/2, the ZX Spectrum membrane,
Bluetooth), DB9 joysticks and Bluetooth pads work in the menu.

<img src="docs/images/menu.png" width="480" alt="Main menu">

## Quick start
1. **Install** from the [web installer](https://bmo00.github.io/esp32-emu-loader/) (Chrome, Edge or Opera on a computer, with a USB
   cable), after a backup of the board, or with esptool: see [Installation](docs/en/installation.md).
2. **Put an SD card** (FAT32), even an empty one: the loader makes `loader.ini` and its folders. Copy the
   emulator images into `/.loader/firmwares/espectrum`, `cpcesp` or `mspx`, or get them over WiFi (W).
3. **Switch the board on.** It tries the video modes one by one: press Enter when you see the
   picture well. Then choose the language by its flag, and an emulator, and press Enter.

## Documentation
**Using it**

| Page | What is in it |
|---|---|
| [Installation](docs/en/installation.md) | installing, updating, going back, the files of a release |
| [SD card](docs/en/sd-card.md) | what goes on the card, the kinds of image (`.bin`, `.zip`, `.upg`), what can run, the files each emulator reads |
| [Menu and video modes](docs/en/menu.md) | keys, what the screen says, fingerprints, how the video mode is chosen |
| [Keyboards, controllers and boards](docs/en/controllers.md) | PS/2 and ZX keyboards, DB9 joysticks, Bluetooth pads and keyboards, the boards recognised |
| [Emulator keyboards](docs/en/keyboards.md) | what each PC key does in ESPectrum, CPCESP and MSPX |
| [WiFi mode and web page](docs/en/wifi.md) | managing the card from a browser: images, games, flashing, updates, versions from GitHub |
| [Settings](docs/en/loader-ini.md) | every setting: what it does, its values, where it is changed |
| [Extra emulators](docs/en/extra-emulators.md) | other emulators for the same boards, with their line for `loader.ini` and a logo |

**Knowing more**

| Page | What is in it |
|---|---|
| [Emulator settings](docs/en/emulator-settings.md) | how the settings of each version are kept, and what the loader writes into them |
| [How the loader works](docs/en/technical.md) | flash layout, flashing, updates, fingerprints, Bluetooth pairings, memory, web API |
| [Building](docs/en/building.md) | building, patches, tests, releases, tools |
| [Changes](CHANGELOG.md) | what changed in each version of the loader |
| [Roadmap](ROADMAP.md) | ideas for later versions |
| History of the emulators: [ESPectrum](docs/changelogs/espectrum.md), [CPCESP](docs/changelogs/cpcesp.md), [MSPX](docs/changelogs/mspx.md) | the notes of every version the loader knows, from GitHub and Patreon |

## Limitations
- The program of an emulator can take at most 1920 KB, and ESPectrum 1.0 rc1 and earlier cannot run
  ([What can run](docs/en/sd-card.md#what-can-run)).
- The emulators cannot update themselves from their own menus: add the new image to the card, from
  the web page or from GitHub.
- Updating the loader over WiFi flashes the emulator loaded again the next time it is booted.
- WiFi works on 2.4 GHz networks only.
- Bluetooth works in the menu, not in the WiFi mode (no memory for both), and remembers 4 devices; in
  the emulators, only those that have it (ESPectrum 1.5, MSPX 0.1).

## Licenses
This project is licensed under the GNU General Public License version 3 ([`LICENSE`](LICENSE)).

Software built into the firmware:

| Component | Use | License |
|---|---|---|
| [ESP-IDF](https://github.com/espressif/esp-idf) 4.4.8 | framework; `bootloader_components/main` is based on its bootloader | Apache 2.0 |
| [FabGL](https://github.com/fdivitto/FabGL) (commit 484eeac) | VGA output, fonts, PS/2 keyboard; patched by `patches/fabgl-*.patch` | GPL v3 |
| [Arduino-ESP32](https://github.com/espressif/arduino-esp32) 2.0.17 | needed by FabGL | LGPL 2.1 |
| [Bluepad32](https://github.com/ricardoquesada/bluepad32) 4.2.0 | Bluetooth pads and keyboards; patched by `patches/bluepad32-*.patch` | Apache 2.0 |
| [BTstack](https://github.com/bluekitchen/btstack) 1.6.2 (the one Bluepad32 4.2.0 brings) | Bluetooth host; patched by `patches/btstack-*.patch` | BlueKitchen license: free for personal, non-commercial use |
| mbedTLS, lwIP, FatFs, wpa_supplicant, mDNS, esp_http_server (in ESP-IDF) | TLS support, network stack, card file system, WiFi, `.local` name, web server | Apache 2.0, BSD 3-clause, FatFs (BSD style), BSD, Apache 2.0, Apache 2.0 |
| tinfl / miniz (in the ESP32 ROM; for the PC tests, the copy in ESP-IDF's esptool) | inflate of zip entries | MIT |

BTstack may only be redistributed for personal benefit and not for any commercial purpose (its
[license](https://github.com/bluekitchen/btstack/blob/master/LICENSE)); that applies to the binaries
of this project too, on top of the GPL. ESPectrum ships it the same way.

Code written after other projects:

| Source | What | License |
|---|---|---|
| [ESPectrum](https://github.com/EremusOne/ZX-ESPectrum-IDF) | board detection, reading the ZX Spectrum membrane (shift register and MCP23017), SD card clock setting | GPL v3 |
| CPCESP, ESPectrum and MSPX images | video mode tables, NVS namespaces and keys (read from the official images, `tools/video_modes.py`) | facts about the images; the images are not included |

The tools used to build, test and make the screenshots, with their licenses, are in
[docs/en/building.md](docs/en/building.md#tools).

Artwork: the logos of ESPectrum and CPCESP are downloaded from their sites by
`tools/make_assets.js` when building, and used with the permission of their author; they belong to
him and appear in this repository only in the screenshots of `docs/images`. The logo of the loader,
the name of MSPX and the flags are drawn by the same script. The firmware fingerprint database
(`tools/firmware.db`) holds SHA-256 digests of the emulator images, not the images.

## Thanks
To Eremus, author of ESPectrum, CPCESP and MSPX: this loader only exists because of his work. And to
everyone who helped build them, the patrons, donors, beta testers and the RetroESPMachine community.
The C key shows a small demo dedicated to them (`main/demo.cpp`).

Emulator images are not included.

