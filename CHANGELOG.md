# Changelog

## [1.0.0] - 2026-12-12

First release of Emu Loader ESP32: a boot menu for ESP32 boards with VGA and an SD card slot. It is
built around the ESP32 emulators of Eremus (ESPectrum, CPCESP and MSPX), which it knows natively, and
it leaves room for emulators by other authors. Installed once over USB, from the web installer or with
esptool; later versions install themselves.

### Features

**Emulator images**

- Several versions of each emulator on the SD card, in subfolders, under any name: each image is
  recognised by its fingerprint.
- `.bin` images, `.upg` update files and `.zip` files with one or several images.
- Flashing that only writes the sectors that change.
- Versions in the order they were published, and filtered by kind: release, release candidate,
  prerelease, beta, alpha.
- Up to 16 extra emulators described in `loader.ini` (name, system, computers, GitHub repository,
  files of its releases and web installer); they run from the menu like the others, with their
  settings kept, though the loader writes none of them.

**Fingerprints**

- Every image recognised by its SHA-256 (computed by the SHA accelerator) against a list of more than
  150 known images of ESPectrum, CPCESP and MSPX: real version, kind, date, where it is published and
  whether it is a confirmed copy.
- What an image needs, read in the image: PSRAM, the ESPectrum+ keyboard, Bluetooth, SPIFFS, DB9
  adapter, reset button.
- Images that cannot run on the board are marked and not flashed (old partitions, PSRAM, size).

**Settings of the emulators**

- The settings of each version saved to the card and restored when it runs again, checked, with a
  previous copy.
- The settings of the last version of the same emulator offered to a new one.
- Settings written before booting: the video mode of the menu (with composite sync for SCART), the
  DB9 adapter or the PS/2 mouse found, the Bluetooth pairings, the start message turned off and the
  hardware reset button turned off once (for boards that restart again and again).
- The board and its PSRAM told to the emulators, as they find them at their first start (ESPectrum,
  CPCESP, MSPX): they start with the right picture and keyboard without their start message, and do
  not ask for the board.
- _Scan on boot_ turned on in the emulators that have it when they get a Bluetooth pad.
- MSPX on ESPectrum boards: a warning that it does not read their ZX keyboard, unless a PS/2 or
  Bluetooth keyboard is ready for it.
- ESPectrum before 1.4.11 in a CRT mode: a reminder to press 3+Q as it starts, as it may read keys
  of a ZX keyboard that is not there and go back to VGA.

**Menu**

- 320x240 menu in English, Spanish, Portuguese, Italian and French; the language is chosen by its
  flag on the first start.
- Three views of the menu: a list (the emulators in a column and a table of their versions, with
  where each one is published, its fingerprint, its kind and its date), a carousel and three cards
  side by side. With no images on the card, the menu says where to copy them and the WiFi mode still
  works.
- Six themes: Graphite (the default), Night, Greys, Spectrum, Amstrad and MSX; every screen, the
  progress bars, the screen saver and the thanks screen follow the one chosen.
- Ten video modes (VGA 60 and 50 Hz, CRT 15 kHz), automatic search and keys held at power on;
  composite sync for SCART in the CRT modes.
- Board detection: Lilygo TTGO VGA32, ESPectrum, ESPectrum+, Olimex ESP32-SBC-FabGL, RobGo-RG+.
- Options by section (General, Appearance, Video, Emulators, Bluetooth, Updates), with what the
  selected one does under them.
- Help in sections: keys, the buttons of each kind of pad, the marks of the foot and those of the
  versions.
- Auto boot, screen saver, screenshots and a thanks screen.
- Every screen names the keys of the device used last: keyboard, ZX membrane, DB9 joystick or
  Bluetooth pad.
- A start-up screen that says what it is doing.
- X: a diagnosis panel with the internal memory, the PSRAM, the load of each core and the tasks
  shortest of stack; also in the WiFi mode and on the web page.
- Logos of the emulators on the card (`/.loader/logos`), from any image on the web page or with
  `tools/make_logo.py`; they also replace the logos built in.
- Every setting in `loader.ini`, by section, with its default and meaning; the loader writes it, with its
  folders, on an empty card.

**Controllers**

- PS/2 keyboard and the ZX Spectrum membrane.
- Bluetooth pads and keyboards, with or without PSRAM: pairing, battery, rumble, and pairings shared
  with the emulators that have Bluetooth (ESPectrum 1.5, MSPX 0.1), with their Bluetooth turned on;
  Wii and Wii U pads too.
- Mice for the emulators: a PS/2 mouse is turned on in ESPectrum (Kempston) and CPCESP (AMX) when
  they are booted, and a Bluetooth mouse can be paired for ESPectrum 1.5.
- Pads numbered by pairing order, whatever order they are switched on in; the joystick slots of the
  emulators follow it.
- DB9 joysticks through a DB9 adapter: Mega Drive pads, and joysticks of Atari type with their own
  buttons (fire 2 held with a direction does what the other buttons do).
- The buttons of the pads by screen: the menu, the WiFi mode and the rest.
- A mark at the foot of the menu for each keyboard, mouse and joystick found, by its kind; keyboards
  and mice can be plugged in and out while the loader runs.

**WiFi mode and web page**

- A web page for phones and computers at `http://esp32loader.local`, on a network or on the own
  network of the board; a QR code on the screen opens it, or joins the own network.
- A keyboard on the screen for the name and the password of a network: a board with a joystick or
  pad alone can join one.
- Emulator images: upload (recognised before they are sent), download, rename, move, delete and zip
  contents; boot or flash a version from the page.
- New versions of the loader and the emulators found on GitHub and in the web installers of the
  emulators (ESPectrum 1.5, CPCESP 1.0), downloaded over HTTPS and checked; each one says whether it
  suits the board (PSRAM, keyboard, partitions) before it is downloaded.
- The search on the screen of the board: one line for each emulator with its sources, how far it is,
  and at the end what each one found.
- The list of known images updates itself at each search (`db_update`).
- A newer loader looked for when the WiFi mode starts (quick) and offered on the screen and at the
  top of the page.
- A card without emulators: the latest versions of ESPectrum and CPCESP offered when the WiFi mode
  starts, on the screen and on the page.
- Loader updates from the page or from GitHub, safe against power cuts and against a new version
  that does not start; the emulator loaded is put back afterwards.
- NVS editor: the settings each emulator keeps, shown, compared, and changed in place (at once in the
  emulator loaded, with undo; in the copy of another version, when it is next loaded).
- Explorer of the whole SD card, with the emulators that read each file.
- Settings by section, the log, live diagnosis, screenshots that open enlarged, and the last fault
  of the loader ready for a report, with the debug files of its version.
- Size and speed of each transfer on the screen of the board.

**Reliability**

- Boards without PSRAM: the menu with Bluetooth, the WiFi mode, HTTPS downloads and `.zip` images
  work there; the emulators that need PSRAM are marked, and ESPectrum 1.4.15 is offered instead.
- A fault of the loader (a crash, a watchdog) restarts the loader, not the emulator loaded, and its
  place goes to the log.
- The flash and the PSRAM set to 3.3 V again when the board started at 1.8 V (the reset button with
  the SD card in), by the bootloader and the loader: the PSRAM is found, by the loader and by the
  emulators.

**Web installer**

- A page on GitHub Pages that installs the loader from Chrome, Edge or Opera with a USB cable:
  backup of the board, install of any published version, restore of a backup.
- It asks for the microSD card to be out of the board first, and says so when the flash did not take
  what was written (the card was in).
- In English, Spanish, Portuguese, Italian and French.

**Tools**

- `check_firmware.py`, `video_modes.py` and `make_db.py` to inspect images and keep the fingerprint
  list; `make_logo.py` for the logos.
- Each release brings `SHA256SUMS` and `debug-<version>.zip`, to decode a fault recorded in
  `loader.log`.
- Version histories of the emulators in `docs/changelogs/`, and what each key of a PC keyboard does
  in ESPectrum, CPCESP and MSPX in the docs.
- [Roadmap](ROADMAP.md): ideas for later versions.
