# Roadmap

Ideas for later versions, in no fixed order after the first one. Nothing here is promised: it is what
looks worth doing. What changed in each version is in the [changelog](CHANGELOG.md).

## 1. Presets for each emulator

Named copies of the settings of an emulator, kept at hand: "48K on a CRT", "128K with DivMMC",
"Pentagon"... Today each version keeps one set of settings (its NVS partition, saved to the card when
another version is flashed); a preset is one more of those sets, chosen when the emulator is booted.

- **Where they live.** `/.loader/settings/<emulator>/presets/<name>/nvs.bin`, next to the settings
  of each version, with the same checks (two copies, read back after writing).
- **Made on the web page.** From the settings the emulator has now ("save as a preset"), or from a
  copy changed in the NVS explorer. Renamed, duplicated and deleted there too.
- **Used in the menu.** A key on the selected version opens the list of presets of its emulator;
  Enter boots with the one chosen. One of them can be the default of the emulator, and the auto boot
  uses it.
- **What the emulator changes while it runs** goes back to the settings of its version, as today, not
  into the preset: a preset stays as it was made until it is saved again.
- **Which versions take them.** Those of the same release line (1.5.x), as the settings offered to a
  new version: an emulator reads the settings of the versions before it, not those of a later one.
- **What the loader writes before booting** (video mode, DB9 adapter, Bluetooth pads) is written
  over the preset as over any other settings.

## 2. Fingerprint list updated over WiFi

The list of known images, with what each one needs, is built into the loader: a version published
after the loader is "untested" until a new loader comes out. The list could be a file of the release
that the WiFi mode downloads on its own, checked and kept on the card, used with the one built in.

## 3. Backup and restore of the settings

`loader.ini`, the settings of every version and the presets, in one `.zip` made and taken back on
the web page: to move to another card, or to go back after trying things.

## 4. A video mode for each emulator

The emulators start in the video mode of the menu (_Apply the video mode to the emulators_). An
emulator could have its own: one on the VGA monitor at 60 Hz, another in a CRT mode.

## 5. Quick keys, favourites and hidden versions

A key that boots a version marked as a favourite without going through the cards, and a way to hide
the versions that are kept on the card but not used, so the lists stay short.

## 6. The notes of each version, on the screen and on the web page

The histories of the emulators are in the repository ([ESPectrum](docs/changelogs/espectrum.md),
[CPCESP](docs/changelogs/cpcesp.md), [MSPX](docs/changelogs/mspx.md)). What a version brought could
be read next to it, in the menu and before downloading it.

## 7. The last fault, on the web page

When a fault restarts the loader, the place where it happened goes to the log as a row of addresses.
The page could show it and say what it needs to be reported, instead of leaving it in the log.

## 8. Games from the web page

Tapes, disks, cartridges and ROMs sent from the page to the folder each emulator reads, dropping them
on the page: the SD card explorer already says which emulator reads each file.

## 9. Buttons of the pads, as the user wants them

The buttons of joysticks and pads are fixed in the menu (A boots, B goes back, START opens the
options). A screen to change them.

## 10. Commands over the serial port

The loader driven from a computer through its USB port: listing and booting versions, reading the
log and the settings, for tests without anybody at the board.

## 11. The speaker of the ESPectrum+ silent in the loader

The speaker of the ESPectrum+ plays the interference of the radio (Bluetooth, WiFi) while the loader
runs, which makes no sound of its own. Holding the audio pin low made no difference: it needs to be
known how its amplifier is connected.
