# Changelog

## [Unreleased]

### Added

- **Emulator keyboards** in the docs: what each key of a Spanish PC keyboard does in ESPectrum,
  CPCESP and MSPX, drawn key by key.

## [1.1.4] - 2026-12-11

### Added

- **A keyboard on the screen** for the name and the password of a network in the WiFi mode: a board
  with a joystick or pad alone can join a network now. Its ESC key leaves without changing anything.
- **The last fault, on the web page**: when a fault restarts the loader, the page says so and shows
  where it was under *Loader → Diagnosis*, ready for a report, with the debug files of that version.

### Changed

- **The buttons of the pads, by screen**: in the menu A boots, B video mode, Y Bluetooth, Z filter (X
  on a Bluetooth pad), START options and MODE WiFi; in the WiFi mode A looks for versions, B goes back
  and MODE chooses the network; C (CAPTURE) takes a screenshot everywhere. X of a DB9 joystick no
  longer boots.
- **Every screen names the keys of the device used last** (keyboard, DB9 joystick or Bluetooth pad),
  and changes them when another one is used.
- The help has the screenshot, and the keys of the ZX keyboard when it is the one in use.
- The Bluetooth screen speaks of devices: keyboards are paired there too.

### Fixed

- The MODE button of a joystick wrote a W in the name or the password of a network.
- Versions already on the card showed as untested in the WiFi mode when their name on GitHub was not
  the one of the list of known versions. The screen of versions is now *Available versions*.
- The message of a filter with no versions was cut: it goes over two lines.

## [1.1.3] - 2026-12-11

### Added

- **The list of known versions updates itself**: each search of versions of the WiFi mode gets the
  newer list of fingerprints published with the web installer, so the versions published after the
  loader are known, with what each one needs. The web page can also send one, and it can be turned off
  (`db_update`) or set back to the list of the loader.

### Changed

- **MSPX and the ZX keyboard**: MSPX does not read the keyboard of ESPectrum and ESPectrum+ boards, and
  the loader warns of it there unless a PS/2 or Bluetooth keyboard is ready for it. Its menu (F5) is
  in the docs.

## [1.1.2] - 2026-12-11

Boards without PSRAM, tested on one: everything works there now, and the loader knows which emulators
cannot.

### Changed

- **Which emulators need PSRAM**: ESPectrum 1.5 (from pr4), MSPX and CPCESP 0.90 on are marked so, and
  boards without it are offered ESPectrum 1.4.15. Bluetooth is not shared with the emulators there.
- **Start message off** for CPCESP and MSPX too, not only ESPectrum.
- The board shows as ESPectrum (No PSRAM) where it has none.

### Fixed

- Without PSRAM, the options were not saved with Bluetooth on, and the WiFi mode restarted or could
  not download while looking for versions or showing the settings of an emulator (Show NVS).
- ESPectrum 1.5 prereleases still showed their start message with the option on.
- The search of video modes can be answered with any button of a joystick.
- A screenshot taken just before the WiFi mode could stop the loader.

## [1.1.1] - 2026-12-11

### Changed

- **Web page and web installer, one look**: smaller buttons, and an installer with a language menu,
  links to the USB drivers and clearer texts.
- Each release brings `SHA256SUMS` and `debug-<version>.zip`, to decode a fault recorded in
  `loader.log`.

### Fixed

- The WiFi mode lost the connection every few minutes on some networks, which could cut a transfer.

## [1.1.0] - 2026-12-11

Less memory, more boards: Bluetooth in the menu without PSRAM, the WiFi mode working on those boards,
and the loader knowing what each emulator image needs before it is downloaded or booted.

### Added

- **Bluetooth in the menu on boards without PSRAM**: pads and keyboards as on the others. With it on,
  an image inside a `.zip` is flashed after a short restart of the menu, as unzipping needs the
  memory Bluetooth took.
- **What each known image needs** (PSRAM, the ESPectrum+ keyboard, Bluetooth, the DB9 adapter, the
  reset button) and its partition layout are in the fingerprint list, read from the images by
  `tools/make_db.py needs`: the loader no longer opens a known image to find them out.
- **The versions found on GitHub and in the web installers say whether they suit the board**, on the
  screen and on the web page: in amber those the fingerprint list does not know (untested), in red
  those that need PSRAM the board has not, do not read the ESPectrum+ keyboard or have the old
  partitions. They can still be downloaded, after a question that says why; a card without emulators
  is only offered versions that suit the board. The web page also says that an image needs PSRAM
  before it is sent to a board without it.
- _Scan on boot_ is turned on in the emulators that have it (ESPectrum 1.5 pr4 to rc5, MSPX) when
  they get a pad from the loader: without it the pad did not connect when they started.
- A fault of the loader (a crash, a watchdog) restarts the loader, not the emulator loaded, and the
  place of the fault goes to the log.
- [Roadmap](ROADMAP.md): ideas for later versions.

### Fixed

- **ESPectrum+**: with Bluetooth pads in use the menu restarted by itself now and then (interrupt
  watchdog). The keyboard chip is read on its I2C bus pin by pin now, not by the I2C driver, whose
  interrupt handler could run without end after a transfer that ran out of time.
- **Boards without PSRAM** could not join a WiFi network with a password (the WPA handshake timed
  out): the WiFi was started without its queue of packets to send.
- **Boards without PSRAM** could not look for versions on GitHub in the CRT modes: no memory left for
  HTTPS.
- **Boards without PSRAM** could not open an image inside a `.zip` ("Firmware file not found"):
  unzipping asked for 47 KB in one piece, more than the largest free block next to the picture.
- A question asked before booting (copy the settings, damaged settings) could not be answered with
  a Bluetooth pad: Bluetooth was stopped before asking, not after.
- The settings of a later version were offered to an older one (ESPectrum 1.5 pr1 with those of
  1.5 rc5 started without a picture): only those of an older version are offered now.
- A version booted from the web page lost the joystick slots of its Bluetooth pads: the list of pads
  was only read when Bluetooth started.
- An image that could not be read for lack of memory was shown as not reading the ESPectrum+
  keyboard; it is now left as not looked at yet.
- The memory of TLS was not PSRAM where there is one: the functions for it were never set in mbedTLS.
- The menu was drawn again at every key, also those that do nothing (the screen blinked), and
  "Starting Bluetooth" was written over the menu, not on the start-up screen.

### Changed

- **Less internal RAM in the WiFi mode**: 45 KB more free with PSRAM (58 to 103 KB) and about 20 KB
  more without it; while looking for versions the lowest goes from 31 to 78 KB with PSRAM.
- The frame buffer of the CRT modes is 18 KB smaller: the picture is centred by moving it in the
  signal, not inside a bigger buffer.
- The WiFi keeps 4 static TX buffers instead of 16, with the same transfer speed.
- The lists of images of the web page come three to six times faster (3.5 s to 0.5-1 s each): the
  caches of fingerprints and partitions were compared with every version at each of their lines.
- The version already loaded starts without opening its file.
- The start-up screen stays until Bluetooth is on, and a row of more than three emulators stops at
  its first and last card instead of going round.
- The log has the internal memory, the PSRAM and the stack left of every task at the main moments,
  and why the loader started (reset reason).

## [1.0.0] - 2026-12-10

First release of ESP32 Emu Loader: a boot menu for ESP32 boards with VGA and an SD card slot. It is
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
  DB9 adapter, the Bluetooth pairings and the hardware reset button turned off once (for boards that
  restart again and again).
- ESPectrum before 1.4.11 in a CRT mode: a reminder to press 3+Q as it starts, as it may read keys
  of a ZX keyboard that is not there and go back to VGA.

**Menu**

- 320x240 menu in English, Spanish, Portuguese, Italian and French; the language is chosen by its
  flag on the first start.
- A card for each emulator with images on the card; with none, the menu says where to copy them
  and the WiFi mode still works.
- The version box: where it is published, version and date; its kind, whether it is loaded and its
  fingerprint.
- Ten video modes (VGA 60 and 50 Hz, CRT 15 kHz), automatic search and keys held at power on;
  composite sync for SCART in the CRT modes.
- Board detection: Lilygo TTGO VGA32, ESPectrum, ESPectrum+, Olimex ESP32-SBC-FabGL, RobGo-RG+.
- Auto boot, help, options by section, screen saver, screenshots and a thanks screen.
- A start-up screen that says what it is doing.
- X: a diagnosis panel with the internal memory, the PSRAM, the load of each core and the tasks
  shortest of stack; also in the WiFi mode and on the web page.
- Logos of the emulators on the card (`/.loader/logos`), from any image on the web page or with
  `tools/make_logo.py`; they also replace the logos built in.
- Every setting in `loader.ini`, by section, with its default and meaning; the loader writes it, with its
  folders, on an empty card.

**Controllers**

- PS/2 keyboard and the ZX Spectrum membrane.
- Bluetooth pads and keyboards on boards with PSRAM: pairing, battery, rumble, and pairings shared
  with the emulators that have Bluetooth (ESPectrum 1.5, MSPX 0.1), with their Bluetooth turned on;
  Wii and Wii U pads too.
- Pads numbered by pairing order, whatever order they are switched on in; the joystick slots of the
  emulators follow it.
- DB9 joysticks through a DB9 adapter.
- A mark at the foot of the menu for each keyboard and joystick found.

**WiFi mode and web page**

- A web page for phones and computers at `http://esp32loader.local`, on a network or on the own
  network of the board.
- Emulator images: upload (recognised before they are sent), download, rename, move, delete and zip
  contents; boot or flash a version from the page.
- New versions of the loader and the emulators found on GitHub and in the web installers of the
  emulators (ESPectrum 1.5, CPCESP 1.0), downloaded over HTTPS and checked.
- A newer loader looked for when the WiFi mode starts (quick) and offered on the screen and at the
  top of the page.
- A card without emulators: the latest versions of ESPectrum and CPCESP offered when the WiFi mode
  starts, on the screen and on the page.
- Loader updates from the page or from GitHub, safe against power cuts and against a new version
  that does not start; the emulator loaded is put back afterwards.
- NVS editor: the settings each emulator keeps, shown, compared, and changed in place (at once in the
  emulator loaded, with undo; in the copy of another version, when it is next loaded).
- Explorer of the whole SD card, with the emulators that read each file.
- Settings by section, the log, live diagnosis and screenshots that open enlarged.
- Size and speed of each transfer on the screen of the board.

**Reliability**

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
- Version histories of the emulators in `docs/changelogs/`.
