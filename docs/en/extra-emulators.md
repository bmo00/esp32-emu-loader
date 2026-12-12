# Extra emulators

[README](../../README.md) · [Settings](loader-ini.md#extra-emulators) · [WiFi and web page](wifi.md#emulators) · **Extra emulators** · [Español](../es/extra-emulators.md)

Other emulators for the same boards can be added to the menu with a line in `loader.ini`
([how](loader-ini.md#extra-emulators)). These publish their images on GitHub, and their line below
lets the [WiFi mode](wifi.md#news) find and download their versions. ESPeccy has a logo of its own;
those of the others, which have none, were drawn for this page. Upload them from the
[web page](wifi.md#emulators).

<img src="../images/extras-1.png" width="300" alt="Menu with extra emulators"> <img src="../images/extras-2.png" width="300" alt="Menu with extra emulators"> <img src="../images/extras-3.png" width="300" alt="Menu with extra emulators">

> These emulators are projects of their own authors, not related to the loader: their features,
> files and problems are in their repositories. Their images pass `tools/check_firmware.py` (they
> fit the emulator slot and need no SPIFFS); they have not been tested on a board with the loader
> yet. They only run: the loader saves and restores their settings but writes none of them.

## Adding one
1. **The line**: copy it into `loader.ini`, as `extra_emulator1` to `extra_emulator16` (each number
   once). The next start creates its folder in `/.loader/firmwares`.
2. **The images**: in the WiFi mode, *News* → *Look for versions*, and download them (saved as
   `<name>.<version>.bin`). Or download the file of the release yourself and copy it into the
   folder named that way, for example `/.loader/firmwares/coco/CoCo.0.24.0.bin`.
3. **The logo**: in the WiFi mode, *Emulators* → the emulator → *Change logo*, and the image of
   this page. Or `tools/make_logo.py <logo.png> <folder> <card>`.

They need a PS/2 keyboard, and all but ESPeccy a board with PSRAM (ESP32-WROVER, such as the TTGO
VGA32 v1.4): ESPeccy also publishes a build without PSRAM (`.nopsram`). The files they read go on
the same card.

All the lines together:

```
extra_emulator1=especcy | ESPeccy | ZX Spectrum | 48K · 128K · +2A · Pentagon · TK90X · TK95 · ZX81 (ROM) | SplinterGU/ESPeccy | complete_firmware.bin, complete_firmware_nopsram.bin:nopsram
extra_emulator2=coco | CoCo | Tandy CoCo | CoCo 2 · CoCo 3 | reyco2000/TTGO-VGA32-COCO | firmware.bin
extra_emulator3=appleii | Apple II | Apple II | II · II+ · IIe | reyco2000/ESP32-TTGO-VGA_AppleII_Emulator | firmware.bin
extra_emulator4=pcxt | PC/XT | IBM PC/XT | CGA · Hercules · EGA | lgpf/xpc-esp32 | firmware.bin
extra_emulator5=macplus | Mac Plus | Macintosh | | reyco2000/TTGOVGA32intosh | firmware.bin
extra_emulator6=mc1000 | MC-1000 | CCE MC-1000 | | ESP-WORKS/TTGO-VGA32-MC-1000 | firmware.bin
```

## The emulators

### ESPeccy

<img src="https://raw.githubusercontent.com/SplinterGU/ESPeccy/master/logos/ESPeccy.png" width="224" alt="ESPeccy">

| | |
|---|---|
| System | ZX Spectrum (48K · 128K · +2A · Pentagon · TK90X · TK95 · ZX81 (ROM)) |
| Project | [SplinterGU/ESPeccy](https://github.com/SplinterGU/ESPeccy) |
| License | GPL-3.0 |
| What it reads | snapshots `.sna`, `.z80` and `.sp`, tapes `.tap` and `.tzx`, `.p` (ZX81), disks `.trd`, `.scl` and `.dsk` |
| Logo | [its own logo](https://github.com/SplinterGU/ESPeccy/blob/master/logos/ESPeccy.png), in its repository |
| Files | `complete_firmware.bin` and, without PSRAM, `complete_firmware_nopsram.bin`, saved as `ESPeccy.<tag>.bin` and `ESPeccy.<tag>.nopsram.bin` |

```
extra_emulator1=especcy | ESPeccy | ZX Spectrum | 48K · 128K · +2A · Pentagon · TK90X · TK95 · ZX81 (ROM) | SplinterGU/ESPeccy | complete_firmware.bin, complete_firmware_nopsram.bin:nopsram
```

### CoCo

<img src="../extra-emulators/logos/coco.png" width="224" alt="CoCo">

| | |
|---|---|
| System | Tandy CoCo (CoCo 2 · CoCo 3) |
| Project | [reyco2000/TTGO-VGA32-COCO](https://github.com/reyco2000/TTGO-VGA32-COCO) |
| License | GPL-3.0 |
| What it reads | cartridges `.ccc` and `.rom`, disks `.dsk` and `.vdk`, hard disks `.vhd` |
| Logo | [`coco.png`](../extra-emulators/logos/coco.png) |

```
extra_emulator2=coco | CoCo | Tandy CoCo | CoCo 2 · CoCo 3 | reyco2000/TTGO-VGA32-COCO | firmware.bin
```

### Apple II

<img src="../extra-emulators/logos/appleii.png" width="224" alt="Apple II">

| | |
|---|---|
| System | Apple II (II · II+ · IIe) |
| Project | [reyco2000/ESP32-TTGO-VGA_AppleII_Emulator](https://github.com/reyco2000/ESP32-TTGO-VGA_AppleII_Emulator) |
| License | not stated |
| What it reads | disks `.dsk`, `.do`, `.po` and `.nib`, hard disk |
| Logo | [`appleii.png`](../extra-emulators/logos/appleii.png) |

```
extra_emulator3=appleii | Apple II | Apple II | II · II+ · IIe | reyco2000/ESP32-TTGO-VGA_AppleII_Emulator | firmware.bin
```

### PC/XT

<img src="../extra-emulators/logos/pcxt.png" width="224" alt="PC/XT">

| | |
|---|---|
| System | IBM PC/XT (CGA · Hercules · EGA) |
| Project | [lgpf/xpc-esp32](https://github.com/lgpf/xpc-esp32) |
| License | GPL-3.0 |
| What it reads | MS-DOS; hard disks in `\HD`, floppies in `\DISK`; PS/2 mouse |
| Logo | [`pcxt.png`](../extra-emulators/logos/pcxt.png) |

```
extra_emulator4=pcxt | PC/XT | IBM PC/XT | CGA · Hercules · EGA | lgpf/xpc-esp32 | firmware.bin
```

### Mac Plus

<img src="../extra-emulators/logos/macplus.png" width="224" alt="Mac Plus">

| | |
|---|---|
| System | Macintosh |
| Project | [reyco2000/TTGOVGA32intosh](https://github.com/reyco2000/TTGOVGA32intosh) |
| License | MIT |
| What it reads | its ROM (`vMAC.ROM`) and system disk (`disk.img`) on the card, not included; PS/2 mouse |
| Logo | [`macplus.png`](../extra-emulators/logos/macplus.png) |

```
extra_emulator5=macplus | Mac Plus | Macintosh | | reyco2000/TTGOVGA32intosh | firmware.bin
```

### MC-1000

<img src="../extra-emulators/logos/mc1000.png" width="224" alt="MC-1000">

| | |
|---|---|
| System | CCE MC-1000 |
| Project | [ESP-WORKS/TTGO-VGA32-MC-1000](https://github.com/ESP-WORKS/TTGO-VGA32-MC-1000) |
| License | not stated |
| What it reads | tapes `.cas` in `/MC-1000/CAS` |
| Logo | [`mc1000.png`](../extra-emulators/logos/mc1000.png) |

```
extra_emulator6=mc1000 | MC-1000 | CCE MC-1000 | | ESP-WORKS/TTGO-VGA32-MC-1000 | firmware.bin
```

## Others
Any other emulator whose image fits (`tools/check_firmware.py` says OK) can be added the same way. Without a repository, leave that field empty and copy its images into its folder.
