# How the loader works

[README](../../README.md) · [Emulator settings](emulator-settings.md) · [Building](building.md) · [Español](../es/technical.md)

What is behind the screens, for whoever wants to know or to change the loader. Using it is explained
in the other pages.

- [Overview](#overview)
- [Flash layout](#flash-layout)
- [Menu and WiFi mode](#menu-and-wifi-mode)
- [Flashing an emulator](#flashing-an-emulator)
- [Loader updates](#loader-updates)
- [Fingerprints](#fingerprints)
- [Bluetooth pairings](#bluetooth-pairings)
- [Memory](#memory)
- [Web API](#web-api)

## Overview

```mermaid
flowchart TB
  web["Web page<br/>phone or computer"]
  gh["GitHub and the web installers<br/>of the emulators"]
  subgraph flash["Flash of the board (4 MB)"]
    boot["bootloader"]
    ldr["loader<br/>menu and WiFi mode"]
    esp0["esp0<br/>the emulator loaded"]
    nvs["nvs<br/>its settings"]
  end
  subgraph card["SD card"]
    fw["/.loader/firmwares<br/>images of each emulator"]
    st["/.loader/settings<br/>NVS of each version"]
    ini["loader.ini"]
  end
  boot --> ldr
  boot --> esp0
  ldr -- "flashes the version chosen" --> esp0
  ldr -- "saves and restores settings" --> nvs
  nvs <--> st
  fw --> ldr
  ini --> ldr
  web <-- "WiFi: files, settings, boot" --> ldr
  gh -- "new versions over HTTPS" --> ldr
```

The loader lives in its own partition and never runs at the same time as an emulator: it flashes the
version chosen into `esp0`, with the settings that version had (kept on the card, one copy per
version), and restarts into it. Power on, the reset button or the loader's own restart bring the
menu back.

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
              | loader         | 1856 KB | the menu and the WiFi mode (factory partition)
    0x3F0000  +----------------+---------+
              | ldrstate       |   16 KB | what is loaded in esp0
    0x3F4000  +----------------+---------+
              | ldrnvs         |   48 KB | what the loader keeps in the flash: Bluetooth pairings
    0x400000  +----------------+---------+

`nvs`, `otadata` and `esp0` are where the official emulator images expect them, so their programs
run unchanged; that is also why an emulator has 1920 KB and no more. The official images have a
second slot (`esp1`) where the emulators update themselves: here that room is the loader, so they
cannot. The table is `partitions.csv`.

Which program the bootloader starts:

```mermaid
flowchart TD
  start(["Start of the chip"]) --> v{"Flash at 1.8 V and a 3.3 V part?"}
  v -- yes --> fix["Set 3.3 V (RTC registers)"] --> m
  v -- no --> m{"Mark in RTC memory"}
  m -- "the loader asked for the menu, or it was running" --> L["loader partition"]
  m -- "new loader being installed" --> c{"More than 3 starts?"}
  c -- yes --> L
  c -- no --> E["esp0: the new loader, step 2"]
  m -- none --> p{"Power on or reset button?"}
  p -- yes --> L
  p -- "no: a restart of the emulator" --> O["otadata: the emulator in esp0"]
```

The loader keeps its mark while the menu or the WiFi mode run, so a fault there (a crash, a watchdog)
starts the loader again, which writes in its log why it started and where the fault was
(`main/fault.c`); it clears the mark before it starts an emulator.

### Layouts of the official images
Each official image carries its own partition table at 0x8000; the loader only flashes its program
(from 0x40000), into `esp0`, and keeps its own table. Read from every image of the
[fingerprint list](#fingerprints) (`tools/check_firmware.py` says which one a file has):

| Layout | Images | Partitions (offset, size) |
|---|---|---|
| A | ESPectrum 1.0 beta 1 to 1.0 rc3 | `nvs` 0x9000 20 KB · `otadata` 0xE000 8 KB · `48k` (app) 0x10000 768 KB · `spiffs` 0xD0000 3264 KB |
| B | ESPectrum 1.0 | `otadata` 0xE000 8 KB · `48k` (app) 0x10000 768 KB · `128k` (app) 0xD0000 768 KB · `nvs` 0x190000 48 KB · `spiffs` 0x19C000 2448 KB |
| C | ESPectrum 1.1, 1.2; CPCESP 0.84, 0.84.1, 0.85.pr1 | `nvs` 0x9000 212 KB · `otadata` 0x3E000 8 KB · `esp0` to `esp3` (apps) 0x40000, 0x130000, 0x220000, 0x310000, 960 KB each |
| D | ESPectrum 1.3, 1.3.2 | `nvs` 0x9000 212 KB · `otadata` 0x3E000 8 KB · `esp0` to `esp2` (apps) 0x40000, 0x180000, 0x2C0000, 1280 KB each |
| E | ESPectrum 1.4.11 on; CPCESP 0.85, 0.85.pr2 on; MSPX | `nvs` 0x9000 212 KB · `otadata` 0x3E000 8 KB · `esp0`, `esp1` (apps) 0x40000, 0x220000, 1920 KB each |

C, D and E keep `nvs` and `otadata` where the loader has them and start their first program at
0x40000, so any of their programs fits in `esp0` (1920 KB); they only differ in how many slots
they had for updating themselves.

A and B have a `spiffs` partition of 2.4 to 3.2 MB, which has no room next to the loader, and their
`nvs` elsewhere (20 KB at 0x9000, or 48 KB at 0x190000). What counts is whether the program uses
them, which the loader reads in the image with its fingerprint (the text `spiffs partition could not
be found` of ESP-IDF):

| Images | Program | In the loader |
|---|---|---|
| ESPectrum 1.0 beta 1 to beta 5.3, 1.0 rc1 and rc1.1 (also those for Villena's board) | mounts SPIFFS as internal storage (`/data/boot.cfg`); the `.bin` of 4 MB carries it | *old partitions*: not flashed |
| ESPectrum 1.0 rc2, rc3 and 1.0 | keeps the partition in its table but reads the SD card; finds `nvs` by its name | flashed into `esp0` like the others |

Until an image of A or B has been read it is shown as *old partitions*. The test versions of
ESPectrum not on GitHub are not in this table (the loader reads the table of each image anyway).

## Menu and WiFi mode
They are one program (`main/` and `main/net/`). W restarts it with a mark in RTC memory that selects
the WiFi mode, so WiFi, the web server and HTTPS start with all the memory; leaving it, or any
reset, comes back to the menu. Only one of the two runs at a time.

## Flashing an emulator

```mermaid
sequenceDiagram
  participant M as Menu
  participant C as SD card
  participant F as Flash
  M->>F: read the NVS of the emulator loaded
  M->>C: save it (settings/<version>/nvs.bin, checked, previous copy kept)
  C->>M: image of the new version (.bin, .upg or inside a .zip)
  M->>F: write esp0, only the sectors that change, and verify
  C->>M: NVS saved for that version (or empty)
  M->>F: restore the NVS, then the settings of the loader (video, DB9, Bluetooth, NVS editor)
  M->>F: state: what is loaded, and otadata to esp0
  M->>M: restart of the CPU, into the emulator
```
1. The NVS partition of the emulator loaded is saved to the card (read back and compared, size and
   CRC32; the previous copy is kept as `nvs.bin.prev`; a copy that did not change is not written
   again). If the emulator changed its own program, that is saved too (`app.bin`) and used instead of
   the file on the card until that file changes.
2. The image is read once, from start to end (decompressed on the way if it is inside a zip, with
   the inflate code of miniz compiled into the loader: the copy in the ROM of the ESP32 reads wrong
   data from buffers in PSRAM on chips of revision 1), and only the flash sectors that differ are
   written.
3. The NVS of the new version is restored, the [settings the loader writes](emulator-settings.md)
   are added, and the emulator is started with a restart of the CPU, after stopping the PS/2
   coprocessor of the loader and giving its pins back (the emulator finds the keyboard as after power
   on). Not with a reset of the whole chip, which reads the strapping pins again: with the SD card in,
   GPIO12 can be high then, the flash and the PSRAM get 1.8 V instead of 3.3 V, and the PSRAM is not
   found (`VDDSDIO is not 3.3V` on the serial port).

The reset button resets the whole chip, so the same can happen there. When the loader starts without
PSRAM and with the flash at 1.8 V, and the flash is a 3.3 V part (an ESP32-PICO-D4, or a JEDEC id with
0x40 as its second byte, `c84016`), it sets 3.3 V in the RTC registers and restarts: the PSRAM is found,
and the emulators started afterwards keep the 3.3 V too (a restart of the CPU keeps those registers).
Nothing is written to the eFuses, and other flash chips are left as they are. The bootloader of the
installer does the same before starting anything, so an emulator restarted by its own reset (ESPectrum's
F12, which resets the whole chip) gets 3.3 V too; the loader's own check covers boards installed with an
earlier bootloader, which a loader update does not replace.

An update file (`.upg`) is the program alone, the same bytes as its `.bin` from 0x40000 (checked
with the `firmware.upg` of every ESPectrum release on GitHub): it is flashed the same way.

Flashing asked from the web page (`/.loader/boot.request`) is done by the menu at its next start,
with its questions answered: settings of the last version copied when there are none; damaged
settings or a damaged saved program stop it, which the screen and the log say.

## Loader updates

```mermaid
sequenceDiagram
  participant W as WiFi mode (old loader)
  participant C as SD card
  participant B as Bootloader
  participant N as New loader in esp0
  W->>C: update.bin (from the web page or GitHub), checked
  W->>C: settings of the emulator loaded, and its name (update.restore)
  W->>B: new loader written to esp0, restart with the mark "update"
  B->>N: start esp0 (the starts are counted)
  N->>N: step 2, before reading the card: copy itself to the loader partition, verify
  N->>B: restart into the WiFi mode
  B->>W: the new loader, from its own partition
  W->>C: read update.restore
  W->>W: flash the emulator noted down again, with its settings
```
A running program cannot write over itself, so a new loader (`/.loader/update.bin`, saved by the
web page or the GitHub download, or copied by hand) goes through the emulator slot:

1. The WiFi mode (the menu, on boards without PSRAM or with an `update.bin` copied by hand) saves the
   settings of the emulator loaded, notes which one it was (`/.loader/update.restore`), writes the
   new loader into `esp0` and starts it from there.
2. The new loader copies itself to the `loader` partition, verifies it and restarts. It comes back to
   the WiFi mode when the update came from there (marker `/.loader/network.start`), which first
   flashes again the emulator noted down, with its settings (the menu does it without PSRAM).

If the power fails during step 2, the bootloader finds that `loader` does not hold a complete
program and starts the copy in `esp0`, which does step 2 again. Only images of this project
(`emu-loader-esp32` in their description) are accepted.

A new version that never comes to step 2 (it does not start on that board) does not leave a loop:
the version before counts the tries in `/.loader/update.tries` and, after two, deletes `update.bin`
and says so. A bootloader installed from 1.0.0 on (it is only written by a USB install) also goes
back to the `loader` partition after three starts of `esp0` that did not get to install it.

## Fingerprints
The SHA-256 of each image is computed, with the SHA accelerator of the ESP32, while the menu waits
for keys (the selected version first), kept in `/.loader/cache/fingerprints.cache` and looked up in a list built into the loader,
[`tools/firmware.db`](../../tools/firmware.db). An image received over WiFi is done at once.

| Column | Meaning |
|---|---|
| `sha256`, `emulator`, `version` | the file and what it is. A `.bin` and its `.upg` have a line each |
| `source` | `official`: a confirmed copy (green ✓). `known`: added, not confirmed (amber ✓) |
| `origin` | where it is published: `github`, `patreon`, `web` (the web pages of the emulators) or `private` |
| `stage` | how the loader classes it: `alpha`, `beta`, `prerelease`, `rc` or `release` (empty: read from the name). The menu shows it and the filter F uses it, whatever the file name says |
| `date` | when it was published, `yyyymmdd` (empty if not known): the menu shows it after the version, `(dd-mm-yyyy)` |
| `needs` | what the image needs or has: `psram`, `zxplus` (it reads the ESPectrum+ keyboard), `bluetooth`, `btslots`, `btscanboot`, `spiffs`, `db9`, `rstbutton`, joined by `+`, or `none`. Empty: not read |
| `layout` | `ok`, or `spiffs` when its partition table has a SPIFFS partition. Empty: not read |

`needs` and `layout` are read in the images by `tools/make_db.py needs <folders>`, the way the loader
does it. For an image the list knows, the loader takes them from the list: it knows what the image
needs, and whether it can be flashed, without opening the file again (a zip has to be unzipped for
that). An image the list does not know, or a line without them, is read by the loader as below.

It holds 151 fingerprints: 91 versions of ESPectrum, 20 of CPCESP and 3 of MSPX, every whole image
with the `.upg` of its app when ESPectrum publishes one (1.2 on), and the date each one was published.
The update files of the Patreon posts (`firmware.upg`) are there by their fingerprint, whatever their
name.

| Images | Origin |
|---|---|
| the releases of ESPectrum and CPCESP on GitHub | `github` |
| ESPectrum 1.5, CPCESP 1.0, MSPX 0.1 alpha | `web` |
| the test versions and the versions for patrons of ESPectrum (1.0rc2.pr1 to 1.4.pr6.12, 1.0.4 to 1.4.14), CPCESP 0.84, 0.90.pr3, pr4, pr8, pr9 and 1.0.rc1 to rc3, MSPX 0.27.683 and 0.27.683.1 | `patreon` |
| the test versions of ESPectrum 1.5 and those of CPCESP without a Patreon post (0.85.pr1 to 0.90.pr2, 0.90.pr5) | `private` |

The notes of each of these versions: [ESPectrum](../changelogs/espectrum.md), [CPCESP](../changelogs/cpcesp.md),
[MSPX](../changelogs/mspx.md).

`tools/make_db.py add <folders>` adds more, as `known`, with the `.upg` of every `.bin` of ESPectrum
1.2 or later and what each one needs; then `tools/make_db.py` and a new build.

### The list on the card
The first line of the list says its format and revision (`# emu-loader-esp32 firmware.db format 1
revision 2026121101`; date and number). `make_db.py add` and `needs` raise the revision when they change
the list, `make_db.py revision` after an edit by hand, and CI fails if the list changed and its revision
did not. The loader has the one of its build, and:

- The web installer publishes the list of `main` (`firmware.db`) and `firmware.json`, which says its
  format, revision, lines, size and SHA-256 (`tools/pages_site.py`; Pages runs when the list changes,
  without a release of the loader).
- Each search of versions of the WiFi mode (with `db_update=1`, the default) asks for `firmware.json`
  first, at the web installer of `update_repo`. When its revision is newer than the one in use, it gets
  `firmware.db`, checks its size, SHA-256, format and every line, and keeps it as
  `/.loader/firmware.db`; then it looks for the versions with it. The step is *Fingerprints* on the
  screen and on the page. A list that cannot be used leaves the one before, and the log says why.
- The page can send one (*Loader → Update → List of known versions*), checked the same way. It says
  the revision in use and whether it is the one of the card.
- The menu and the WiFi mode use the list of the card only while its revision is newer than the one
  built in: a new loader brings its own. They keep only its lines that the built-in list does not have
  or has otherwise (a few KB), so a version published after the loader is known, and a line corrected
  (what an image needs) is too.

The same read looks in the image for texts that tell what it needs or has, cached too:

| Text in the image | Tells |
|---|---|
| `Failed to init external RAM!` | it stops without PSRAM (CPCESP always needs it, as its author says, without the text: known by the emulator) |
| `MCP23017` | it reads the keyboard of the ESPectrum+ |
| `Bluepad32` | it has Bluetooth: the pairings are shared with it |
| `btGP1MAC` | it binds pads to slots as ESPectrum 1.5 does |
| `spiffs partition could not be found` | it mounts a SPIFFS partition: *old partitions* ([layouts](#layouts-of-the-official-images)) |
| `Kbd / DB9 adapter` | it has the DB9 adapter as second PS/2 device |
| `rst_button` | it has the hardware reset button setting |
| `btScanBoot` | only connects its pads at start-up with its *Scan on boot* on (ESPectrum 1.5 pr4 to rc5, MSPX): the loader turns it on when it gives it a pad |

The partition table of an image (old layouts with SPIFFS) is read when its version is first shown.

## Bluetooth pairings
The loader keeps them in its own partition, `ldrnvs`, apart from the settings of the emulators:
BTstack its keys (namespace `BTstack`), Bluepad32 its properties (`bp32`) and the loader its list of
devices (`loader`).

ESPectrum 1.5 runs the same Bluepad32 (4.2.0) and BTstack (1.6.2), and MSPX 0.1 the same code with
the same slots, so their records are the same (link keys of 32 bytes, LE entries of 60 bytes), and
the board has one Bluetooth address, so the key of a device serves both sides. That is what sharing uses (`main/btshare.cpp`), with every image that has
Bluetooth (table above); an image not read yet is treated as before the texts were looked for:
ESPectrum gets them, others not.

- **When such an emulator is booted**, the records in the namespace `BTstack` of its `nvs` become
  those of the loader. Where it has slots (`btGP1MAC`, `btGP2MAC`, `btKbdMAC`, `btMouseMAC`, addresses
  as `00:1A:2B:3C:4D:5E`), the joystick slots take the pads by pairing order (as the loader numbers
  them), the keyboard slot a keyboard, the mouse slot a mouse (its `Mouse` u8 turned on), and those of
  devices no longer paired are freed; Wii pads, which pair with a PIN and leave no key, take their
  slot all the same. Its Bluetooth (`BTMode`, u8 in its namespace) is turned on when it was off and
  something is paired. Its BLE identity keys (`SMIR`, `SMER`) are kept; the loader only writes its
  own where there are none.
- **When the loader starts after it ran**, its records become those of the emulator: the 4 newest
  devices, with its BLE identity keys, plus the devices without a key: those in its slots, and those
  of the list of the loader that had none either (one with a key that is gone was forgotten there).
  Only when the version in the flash is the one that got them
  (`btshared` in the namespace `loader`); booting an image without Bluetooth clears that mark.

A start with Bluetooth that ends in a crash (panic, watchdog, brownout) leaves it off for the next
one, so a fault in it cannot keep the menu from starting.

## Memory
One binary runs on every board, built with PSRAM support (used when there is one, with the fix for
ESP32 chips before revision 3) and with the Bluetooth controller.

| Who | What happens to the memory |
|---|---|
| Boards with PSRAM | allocations of 4 KB or more go there by themselves (TLS buffers, the zip window, the buffers of transfers, of BTstack and Bluepad32), and those of WiFi and lwIP when they can |
| Where Bluetooth does not start (turned off, WiFi mode) | the 56 KB kept for its controller and the static memory of its libraries, BTstack and Bluepad32 go back to the heap |
| The menu, which never starts WiFi | the static memory of the WiFi code (lwIP, the WiFi driver, mDNS, WPA, the dummy certificate of TLS, 15 KB) goes to the heap (`main/linker.lf`, `main/netmem.cpp`) |

Static RAM left in the menu: about 38 KB with Bluetooth, 25 KB without (`tools/check_sizes.py`
reports it for every build). The 64 colour frame buffer takes 77 KB (320x240) in the VGA modes and
78 KB (324x240) in the CRT modes: `center_x` / `center_y` move the view port of FabGL over the
384x288 points of the signal (`patches/fabgl-viewport-position.patch`), not the layout inside a
bigger buffer.

HTTPS needs about 60 KB of internal RAM without PSRAM (the 16 KB input buffer of TLS, the handshake,
a 10 KB stack), next to the frame buffer. To leave it, the WiFi mode keeps its buffers small (4
static TX buffers, and without PSRAM a TX queue of 4, 6 dynamic RX buffers and no A-MPDU) and
reserves them only while they are used, draws the artwork straight from flash, keeps the TLS
buffers for the whole connection (so a long download does not fragment the memory; all the memory of
TLS is PSRAM where there is one, and without it the 17 KB input buffer is kept in one piece from the
start of the WiFi mode), frees the certificates of the server once checked and only builds the TLS features GitHub needs; the web page
is stored compressed.

Measured on an ESPectrum+ in a CRT mode (internal RAM free; `logMemory()` writes it in the log with
the stack left of every task, and `tools/build_nopsram.sh` builds the loader with the PSRAM chip not
found, to measure on a board that has it):

| | With PSRAM | Without PSRAM |
|---|---|---|
| WiFi mode, waiting | 103 KB | 51 KB, and 17 KB kept for TLS |
| Lowest while looking for versions (HTTPS) | 78 to 84 KB | 6 to 13 KB |
| Menu, Bluetooth off | | 121 KB |
| Menu, Bluetooth on | | 47 KB (the controller keeps 56 KB of its own and takes 45 KB more when it starts) |

## Web API
What the page asks the board. Errors answer with JSON, `{"error": "<code>"}`.

**The board**

| Request | Use |
|---|---|
| `GET /api/info` | version, board, PSRAM, network (name and signal, or the own network), emulator loaded, screenshots, language, free space, emulators |
| `GET /api/settings`, `POST /api/settings?<key>=<value>...` | the settings the page changes; answers with all of them |
| `GET /api/nvs[?from=flash\|<id>[&prev=1]]` | the settings of the emulators: where they can be read (the NVS partition of the version loaded, and the copy saved for each version), or the settings of one of them by namespace and key (blobs: size and start of their SHA-256 only) |
| `GET /api/log`, `POST /api/log` | `/loader.old.log` and `/loader.log`; POST deletes them |
| `GET /api/fault`, `POST /api/fault?op=clear` | the last fault of the loader (`/.loader/fault.txt`: version, the first 8 bytes of the SHA-256 of its ELF, menu or WiFi mode, reset reason, the addresses, how many since it was deleted), or `null`; POST deletes it |
| `GET /api/known`, `POST /api/known[?op=builtin]` | the list of known images in use (revision, lines, whether it is the one of the card); POST with a `firmware.db` as body uses it if it is good and newer, `op=builtin` goes back to the list of the loader |
| `GET /api/shots[?name=<file>]`, `POST /api/shots?name=<file>` | screenshots: the list, one of them (BMP); POST deletes it |
| `POST /api/system?mtime=<seconds>` | the body is `loader-<version>.bin`; the board restarts to install it |

**Emulator images** (paths relative to `/.loader/firmwares`)

| Request | Use |
|---|---|
| `GET /api/list?emu=<emulator>` | the files of an emulator and the entries of each zip, with what the menu knows of each image: `v` version, `stage`, `check`, `origin`, `upg`, `loaded`, `psram` |
| `GET /api/db` | the fingerprint list, `[sha256, emulator, version, official, origin, stage]`, so the page recognises a file before sending it |
| `POST /api/upload?path=<path>&mtime=<seconds>&crc=<crc32>[&replace=1]` | the body is the file; checked, and its fingerprint recorded |
| `GET /api/download?path=<path>[&entry=<name>]` | the file, or an entry of a zip |
| `POST /api/rename?path=<path>[&entry=<name>]&to=<path>` | rename or move a file, or rename an entry of a zip |
| `POST /api/delete?path=<path>[&entry=<name>]` | delete a file, or an entry of a zip |
| `POST /api/boot?path=<path>[&entry=<name>]&then=boot\|flash` | flash a version at the next start of the menu, then start it (`boot`) or come back to the WiFi mode (`flash`); answers with its `id` and `version` |

**The whole card** (paths from its root; nothing inside `/.loader` is changed: `readonly`)

| Request | Use |
|---|---|
| `GET /api/sd?op=list&dir=<dir>` | what a folder holds (`name`, `dir`, `size`, `time`), folders first |
| `GET /api/sd?op=get&path=<path>` | a file |
| `POST /api/sd?op=upload&path=<path>&mtime=<seconds>&crc=<crc32>[&replace=1]` | the body is the file, of any kind |
| `POST /api/sd?op=mkdir\|delete\|rename&path=<path>[&to=<path>]` | a new folder; deleting a file or a folder with everything inside; renaming or moving |

**GitHub**

| Request | Use |
|---|---|
| `GET /api/github/scan[?start=1\|peek=1]` | looks for versions (`peek`: the last result, without searching), with its steps while it runs |
| `POST /api/github/get?id=<n>` | gets version `n` of the last search: saves an emulator image, or a new loader to be installed after a restart |
| `GET /api/github/test?repo=<owner/repo>[&asset=<text>][&save=1]` | HTTPS test, for development: lists the releases, downloads a file checking its SHA-256 and answers with times, speed and the lowest free memory |
