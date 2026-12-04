# Changelog

## [1.1.0] - unreleased

### Added
- Firmware images in `.zip` files, alone or several in one file: each `.bin` inside is a version,
  decompressed while it is flashed (inflate from the ESP32 ROM, about 44 KB of memory). Stored and
  deflate entries; encrypted entries and ZIP64 are listed as not compatible.
- Fingerprints, compatibility and saved settings of an image in a zip are those of its `.bin`.
- `check_firmware.py`, `video_modes.py` and `make_db.py add` read zips too.

### Changed
- Flashing reads the image once, forwards, and no longer needs a 64 KB buffer: when the first sector
  of a 64 KB block changes the whole block is erased, otherwise single sectors.

## [1.0.0] - 2026-12-04

First release of the boot menu for the TTGO VGA32, for the ESPectrum, CPCESP and MSPX emulators.

### Emulators and firmware images
- Images kept on the microSD card in `/.loader/firmwares/espectrum`, `cpcesp` and `mspx`, with
  subfolders; the official file names work as they are.
- Several versions of each emulator, sorted newest first, and release kinds read from the version
  text: stable, release candidate, prerelease, beta and alpha.
- Flashing from the card into the emulator slot, writing only the sectors that change; switching
  emulators takes about 8 to 15 seconds.
- Images that cannot run with the partition layout (ESPectrum 1.0 and earlier) are marked and not
  flashed.

### Settings of the emulators
- The settings (NVS) of each version are saved to `/.loader/settings/<emulator>/<version>` and
  restored when it runs again, including images an emulator updated itself.
- Every copy on the card is read back and checked; the previous copy is kept and used if the current
  one is damaged.
- The settings of the previous version of the same release line can be copied to a new one.
- Delete removes the saved settings of a version.

### Video
- The ten video modes of CPCESP 1.0, VGA at 60 and 50 Hz and CRT at 15 kHz, with its timings and its
  keys held at power on (1/2/3 + Q/W/E, 4+W).
- Automatic search of a mode the screen shows, on the first start or holding V at power on.
- The mode of the menu written into the settings of the emulator before it starts (CPCESP,
  ESPectrum 1.1 to 1.5, MSPX), so it starts with the same kind of signal.

### Menu
- Graphical menu at 320x240 with the artwork of the emulators, in English, Spanish, Portuguese,
  Italian and French.
- Version navigation (arrows, Page Up/Down, Home/End), filter by release kind, automatic boot of the
  loaded or a fixed version, help screen and restart with Ctrl+Alt+Delete or F12.
- Options screen: language, fingerprint check, video mode in the emulators and log file.
- `loader.ini` with every setting, updated from the menu.
- Optional SHA-256 check of the images against a database of 54 known firmwares.
- Thanks screen for Eremus, with 8-bit style effects.

### Tools
- `check_firmware.py`, `video_modes.py` and `make_db.py` to inspect the images and the database.
