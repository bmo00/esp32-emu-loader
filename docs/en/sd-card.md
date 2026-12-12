# SD card

[README](../../README.md) · [Installation](installation.md) · **SD card** · [Menu](menu.md) · [Controllers](controllers.md) · [Keyboards](keyboards.md) · [WiFi and web page](wifi.md) · [Settings](loader-ini.md) · [Español](../es/sd-card.md)

The card holds the emulator images, the settings saved for each one, and your games. It must be
FAT32 (a microSD works through an adapter). Without a card the loader waits and starts as soon as one
is inserted.

<img src="../images/sd.png" width="480" alt="Insert the SD card">

## What you put on it
An empty card (FAT32) is enough: on its first start the loader writes `loader.ini` with every setting
and makes the folders. The images go in their folder, copied by hand or downloaded in the WiFi mode
(on a card without any, it offers the latest version of each emulator):

    /
    |-- loader.ini                  settings, created on the first start
    |-- (your games and programs, in any folders)
    `-- .loader/
        |-- firmwares/
        |   |-- espectrum/          ESPectrum images
        |   |-- cpcesp/             CPCESP images
        |   `-- mspx/               MSPX images
        `-- logos/                  optional: logos of the menu, <folder>.img (WiFi mode or tools/make_logo.py)

Everything can also be done without taking the card out, from the
[web page](wifi.md) of the board.

## Emulator images
Copy them into the folder of their emulator, as they are downloaded. Subfolders are fine (for
example `Releases/` and `Prereleases/`, up to three levels), and any other folder inside
`firmwares` becomes another entry of the menu (see [Extra emulators](loader-ini.md#extra-emulators)).

| File | What it is |
|---|---|
| `.bin` | the image of an emulator, as its author publishes it |
| `.zip` | one or several images compressed. Each `.bin` or `.upg` inside is a version; it is decompressed while it is flashed, nothing is written to the card |
| `.upg` | the update file of ESPectrum (its private test versions, and `firmware.upg` of its releases on GitHub; CPCESP and MSPX publish none). It holds the same program as the `.bin` of that version, so the loader installs it directly, whatever version was there before |

**Names.** The version is read from the name, `<emulator><separator><version>`, with `-`, `_`, `.` or
a space as separator and any capitals. The official names work as they are:

    ESPectrum.1.5.rc2.1.bin    CPCESP 0.84.1 alpha.bin    CPCESP-1.0.bin    MSPX.0.27.683.alpha.bin

Update files are often named after the jump they make, or not at all:

| Name | Version shown |
|---|---|
| `firmware-1.4pr2-1.4pr3.upg` | 1.4pr3, shown as *(upg)* |
| `ESPectrum.1.4.15.upg` | 1.4.15 |
| `Patreon/1.5.pr3/firmware.upg` | 1.5.pr3, from its folder |

When the loader knows the file (see [Fingerprints](menu.md#fingerprints-and-origin)) it shows its
real version whatever the name says. An update file it does not know asks before it is flashed.
On a computer, `tools/check_firmware.py <files>` tells what each file is.

**Order.** Versions are sorted in the order they were published, newest first, by the date the
fingerprint list knows; one without a date keeps its place by version. By version, with the same
number: release, release candidate (`rc`),
prerelease (`pr`, `pre`), beta, alpha. A prerelease of a release candidate (`1.0rc2.pr3`) is a
prerelease, and goes before that release candidate; a number after it is a fix of it (`1.0rc2.pr3.1`).
The newest release that can run is the one selected, unless you booted another one last.

## What can run
| Limit | What happens |
|---|---|
| The program of an emulator can take **1920 KB** | a bigger one is not flashed: *Firmware too big for the slot*, with both sizes. The file can be bigger than that: official images also carry a bootloader that is not flashed (ESPectrum 1.5.pr4: a file of 2042 KB, a program of 1786 KB) |
| `old partitions` (red, next to the version) | ESPectrum 1.0 rc1 and earlier keep their files in a SPIFFS partition the loader cannot give them ([layouts](technical.md#layouts-of-the-official-images)): not flashed. 1.0 rc2, rc3 and 1.0 can run |
| `needs PSRAM` (red) | the image stops without PSRAM, or it is CPCESP (every version needs it), and the board has none: not flashed |
| `no ZX keyboard` (amber) | on an ESPectrum+, the image does not read its keyboard: it boots, with a PS/2 keyboard only |
| `not compatible` (red) | inside a zip: an encrypted entry, a compression other than deflate, or a ZIP64 file |

## Games and programs
They go anywhere on the card; each emulator has its own file browser. What each one reads, taken
from the emulators themselves:

| Emulator | Snapshots | Tapes | Disks | Other |
|---|---|---|---|---|
| ESPectrum 1.4 | `.sna` `.z80` `.sp`, `.p` (ZX81) | `.tap` `.tzx` | `.trd` `.scl` | `.rom`, `.esp` (its own state) |
| ESPectrum 1.5 | the same | the same | also `.dsk` | also `.hdf` `.img` (DivIDE, DivMMC; their ROMs in `/.espectrum/rom`), `.zip`, AY music `.pt3` `.psg` `.vgm` `.vgz` (its own player, which also records `.vgm`) and cheats `.pok`. In its test versions: `.dsk` and `.zip` from 1.5.rc4, hard disks from 1.5.rc5, music and cheats from 1.5.rc6 |
| CPCESP up to 0.90 | `.sna` | | `.dsk` | |
| CPCESP 1.0 | `.sna` | `.cdt` `.tzx` `.csw` | `.dsk` | `.zip` |
| MSPX | | | | cartridges `.rom` (MegaROM, SCC); its MSX BIOS in `/.mspx/rom/` ([which file](emulator-settings.md#notes-per-emulator)) |

The [explorer](wifi.md#sd-card) of the web page shows, next to each file, which emulators read it.

## What the loader writes
Inside `/.loader`, by itself. Do not edit it; deleting it only loses what it says:

| Path | What |
|---|---|
| `settings/<emulator>/<version>/` | the [settings saved](emulator-settings.md) for each version |
| `cache/` | what the loader learned of each image (fingerprint, what it needs); made again when missing |
| `screenshots/` | `screen-0001.bmp`... taken with Print Screen |
| `update.bin` | a new loader waiting to be installed |
| `update.tries` | how many times it was tried: given up after two |
| `update.restore` | the emulator loaded when the update started, flashed again after it |
| `/loader.log` | messages, with *Write the log file* on (`/loader.old.log`: the previous ones) |
