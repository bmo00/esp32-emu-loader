# Settings

[README](../../README.md) · [Installation](installation.md) · [SD card](sd-card.md) · [Menu](menu.md) · [Controllers](controllers.md) · [Keyboards](keyboards.md) · [WiFi and web page](wifi.md) · **Settings** · [Español](../es/loader-ini.md)

Every setting lives in `/loader.ini`, at the root of the card. The file is created on the first
start; the loader writes into it what is changed from the screens, and it can be edited on a
computer (comments are kept).

The column *Changed from* says where else a setting can be changed:
**O** the [options](menu.md#options) of the menu, **B** the [Bluetooth screen](controllers.md#bluetooth),
**web** the *Loader* tab of the [web page](wifi.md#loader), or a key. The others only in the file.

## Start-up
| Setting | In `loader.ini` | Values | Default | Changed from |
|---|---|---|---|---|
| Auto boot | `autoboot` | seconds before the loaded version starts; 0 waits for a key | 3 | O, web |
| Version started by auto boot | `default` | `espectrum`, `espectrum/1.4.11`, `cpcesp/CPCESP 0.84.1 alpha`...; empty: the loaded one | empty | |
| Language | `language` | `en`, `es`, `pt`, `it`, `fr`; asked on the [first start](menu.md#first-start) | `en` | O, web |
| Theme | `theme` | the colours of the screens: `grafito` (black and cyan), `noche` (dark blue and magenta), `grises` (only greys), `spectrum`, `amstrad`, `msx` | `grafito` | O, web |
| Screen saver | `screensaver` | minutes without a key before the logo moves over a black screen; 0 never | 5 | O, web |
| Versions shown | `filter` | `all`, `release`, `rc`, `prerelease`, `beta`, `alpha` | `all` | F |
| Verify firmwares | `verify` | 1 shows the [fingerprint mark](menu.md#fingerprints-and-origin) of each image | 1 | O, web |
| Write the log file | `log` | 1 writes `/loader.log` (the WiFi mode too) | 0 | O, web |
| Card speed | `sd_khz` | clock of the card in kHz, 400 to 40000 (19000 is what ESPectrum uses) | 19000 | |

## Video
| Setting | In `loader.ini` | Values | Default | Changed from |
|---|---|---|---|---|
| [Video mode](menu.md#video-modes) | `video` | `auto`, `vga384_60`, `vga400_60`, `vga720_60`, `vga384_50`, `vga400_50`, `vga720_50`, `crt384`, `crt384_2e`, `crt768`, `vga720x576_50`, or its number | `auto` | V |
| Seconds on each mode (video search) | `scan_seconds` | 2 to 10 | 3 | O, web |
| Picture position, horizontal / vertical (CRT) | `center_x`, `center_y` | -16 to 16 | 0 | O |
| Apply the video mode to the emulators | `video_sync` | 1 starts the emulator in the mode of the menu | 1 | O, web |
| Composite sync in the CRT modes | `csync` | 1 puts both sync pulses on the HSync pin (H xor V, active low) and holds the VSync pin at 1 in the CRT modes, as ESPectrum does, for SCART cables that take only HSync or mix them with an XNOR gate; with `video_sync`, ESPectrum 1.5 on and CPCESP 1.0 on get the same (their `csync`) | 0 | O, web |

## Controllers
| Setting | In `loader.ini` | Values | Default | Changed from |
|---|---|---|---|---|
| Turn on DB9 adapter or mouse in emulators | `joystick_sync` | 1 selects the [DB9 adapter](controllers.md#db9-joysticks) or the [PS/2 mouse](controllers.md#ps2-mouse) in the emulators that have it (ESPectrum, CPCESP 1.0.rc2 on, MSPX 0.1 on: the adapter only) when the loader found one, and turns the mouse of the emulator on | 1 | O, web |
| Turn off the reset button (once) | `reset_button_off` | 1: the next emulator booted that has a [hardware reset button setting](emulator-settings.md#what-the-loader-writes-before-booting) gets it off; then back to 0 by itself | 0 | O, web |
| Tell the emulators the board | `board_sync` | 1: the emulators get the board they run on and its PSRAM, as they find them at their first start ([`Board`](emulator-settings.md#what-the-loader-writes-before-booting)); some only look while they show their start message, others ask for it. 0 leaves it to them, and turns `start_msg_off` off | 1 | O, web |
| Emulators without their start message | `start_msg_off` | 1: ESPectrum 1.2 on, CPCESP and MSPX start without their start message (logo, Patreon link and a countdown of some seconds), as after seeing it once ([`StartMsg`](emulator-settings.md#what-the-loader-writes-before-booting)); only with `board_sync`; 0 leaves it as it is | 0 | O, web |
| Second PS/2 port | `ps2_port2` | `auto` listens on it where the board has it free; `off` leaves it alone | `auto` | |
| Bluetooth | `bluetooth` | 1 starts it in the menu | 1 | B, web |
| Share the pairings with the emulators | `bluetooth_share` | 1 shares the paired devices with the emulators that have Bluetooth; ESPectrum 1.5 on and MSPX 0.1 also get them in their slots (Joystick 1 and 2, keyboard) and their Bluetooth turned on (`BTMode`) when something is paired. Not on boards without PSRAM, where every emulator with Bluetooth needs it: there their Bluetooth is turned off | 1 | B, web |

## WiFi
| Setting | In `loader.ini` | Values | Default | Changed from |
|---|---|---|---|---|
| Network | `wifi_ssid`, `wifi_password` | the network to join; the value is everything after `=` | empty | N in the WiFi mode |
| Kind of network | `wifi_mode` | `station` joins `wifi_ssid`; `ap` creates the own network of the board | `station` | N in the WiFi mode |
| Password of the own network | `ap_password` | 8 to 63 characters; made up if empty | empty | |
| Name on the network | `hostname` | the page is at `http://<hostname>.local` | `esp32loader` | |
| Keyboard layout for typing | `keyboard` | `us`, `uk`, `es`, `it`, `fr`, `de`, `be`, `no`; empty: from the language | empty | F2 while typing |

## New versions
| Setting | In `loader.ini` | Values | Default | Changed from |
|---|---|---|---|---|
| Look for a new version of the loader when the WiFi mode starts | `loader_offer` | 1: once the network is joined, the repository of the loader alone (quick); a newer one is offered on the screen (ENTER installs it, ESC leaves it) and at the top of the web page. Without a network nothing is looked for | 1 | O, web |
| Update the list of known versions (fingerprints) with each search | `db_update` | 1: each search of versions gets the list of known images when a newer one is published with the web installer, kept as `/.loader/firmware.db` ([how](technical.md#the-list-on-the-card)); 0: only the list built into the loader | 1 | O, web |
| Look for new versions of the emulators too when the WiFi mode starts | `update_check` | 1: everything is looked for when the WiFi mode starts; 0: only when asked (U, or *Search* on the web page) | 0 | O, web |
| Include test versions | `update_channel` | `release`, or `prerelease` to be offered test versions too, of the loader and of the emulators (all the GitHub repositories) | `release` | O, web |
| Repository of the loader | `update_repo` | `owner/repo` on GitHub | `bmo00/emu-loader-esp32` | |
| Repositories of the emulators | `repo_espectrum`, `repo_cpcesp`, `repo_mspx` | `owner/repo`; empty: none | `EremusOne/ESPectrum`, `EremusOne/CPCESP_alpha`, empty | |
| Web installers of the emulators | `web_espectrum`, `web_cpcesp`, `web_mspx` | address of the `manifest.json` of the *Install* button of a web page; empty: none | `https://retroespmachine.com/firmware/espectrum/manifest.json`, `https://retroespmachine.com/firmware/cpcesp/manifest.json`, `https://zxespectrum.speccy.org/flash/mspx01.json` | |

A web installer (ESP Web Tools) flashes the board from the browser with the files its manifest
lists. The loader reads the version in it and offers its image for the ESP32 (the whole flash image
or the app), saved as `<emulator>.<version>.bin`. They give no SHA-256: the image is checked as
those uploaded by hand, and the fingerprint says whether it is an official one.

## Extra emulators
Any other folder in `/.loader/firmwares` is already an entry of the menu, with the name of the
folder. Up to 16 of them can be described in `loader.ini`, as `extra_emulator1` to
`extra_emulator16`:

    extra_emulator1=<folder> | <name> | <system> | <models> | <owner/repo> | <files> | <web installer>

| Field | What it is |
|---|---|
| `folder` | its folder in `/.loader/firmwares` (letters, digits, `-` and `_`); the only one required |
| `name`, `system` | shown on its card of the menu; the name instead of a logo |
| `models` | the computers it emulates, scrolled on its card when it is selected |
| `owner/repo` | the GitHub repository of its releases, for the [WiFi mode](wifi.md) (its last 5 releases) |
| `files` | the files of each release to offer, separated by commas, each `<file name>[:<suffix>]`. They are saved as `<name>.<tag>[.<suffix>].bin`, and the version is the tag. Empty: the `.bin` and `.zip` files whose name starts with the name or the folder of the emulator, with the version in the name |
| `web installer` | the address of the `manifest.json` of its web installer, as `web_espectrum` |

For example, an emulator that publishes `firmware.bin` and `firmware_lite.bin` in every release:

    extra_emulator1=myemu | MyEmu | ZX Spectrum | 48K · 128K | owner/myemu | firmware.bin, firmware_lite.bin:lite

Extra emulators only run: their settings are [saved and restored](emulator-settings.md) like those of
the others, but the loader writes none of them (video mode, DB9 adapter, reset button, Bluetooth).
Images that cannot run on the board are marked as with the others (partitions, PSRAM, size).

**Logo.** Without one, the card shows the name. One can be added from the [web page](wifi.md#emulators)
(*Change logo*, any image) or with `tools/make_logo.py <image.png> <folder> <card>`; it is saved as
`/.loader/logos/<folder>.img`.

[Extra emulators](extra-emulators.md) lists emulators for these boards with their line and a logo.

[`tools/loader.ini.example`](../../tools/loader.ini.example) is the file with every option and a comment
on each.
