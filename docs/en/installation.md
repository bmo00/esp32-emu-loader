# Installation

[README](../../README.md) · **Installation** · [SD card](sd-card.md) · [Menu](menu.md) · [Controllers](controllers.md) · [Keyboards](keyboards.md) · [WiFi and web page](wifi.md) · [Settings](loader-ini.md) · [Español](../es/installation.md)

You need the board, a USB cable and an SD card formatted as FAT32.

> **Take the microSD card out of the board before connecting it to the computer**, whatever the way of
> installing. On the TTGO VGA32 and similar boards the card holds GPIO12, a pin the chip reads when it
> starts: with the card in, the flash gets the wrong voltage, and backing up, installing or restoring
> can fail, or say it went well without writing anything. Put it back once the board is installed.

## Web installer
The easiest way: open the **[web installer](https://bmo00.github.io/esp32-emu-loader/)** with Chrome, Edge or Opera on a computer
(Firefox, Safari and phones cannot reach the USB port).

<img src="../images/installer.png" width="640" alt="Web installer">

1. Choose the version (the latest one by default).
2. Tick *I have taken the microSD card out of the board*, **Connect**, and choose the port of the board. If it is not in the list, install the driver of
   its USB chip: [CH340](https://www.wch-ic.com/downloads/CH341SER_ZIP.html) (TTGO VGA32 and most boards) or [CP210x](https://www.silabs.com/developers/usb-to-uart-bridge-vcp-drivers).
3. **Back up** (recommended): the whole flash is downloaded as a file, about 2 minutes.
4. **Install**: the flash is erased and the loader written, about a minute; the board restarts.
5. Prepare the card (step 3 below) and switch the board on.

*Restore a backup* writes a backup back, to return to what the board had.

## With esptool
[esptool](https://github.com/espressif/esptool) on a computer, and the files of the
[releases](https://github.com/bmo00/esp32-emu-loader/releases); `<version>` is the number of the
release.

1. **Back up the board**, to be able to go back:

       esptool.py --chip esp32 read_flash 0 0x400000 backup.bin

2. **Flash the loader**. This erases the whole flash:

       esptool.py --chip esp32 erase_flash
       esptool.py --chip esp32 --baud 460800 write_flash 0x0 loader-full-<version>.bin

3. **Put an SD card**, even an empty one: the loader makes `loader.ini` and its folders. Copy the
   emulator images into their folders, or get them in the WiFi mode (see [SD card](sd-card.md)).
4. **Start the board** with the card in. The first time it shows the video modes one after another:
   press Enter when you see the picture well (see [Video modes](menu.md#video-modes)). Then it asks
   for the language ([First start](menu.md#first-start)).

To go back to what the board had: `esptool.py --chip esp32 write_flash 0x0 backup.bin`, or
*Restore a backup* in the web installer.

## Updating
The version running is at the foot of the menu, on the right.

| How | |
|---|---|
| Without a cable | from the web page of the board or from GitHub: see [Updates of the loader](wifi.md#loader). Settings and card stay as they are |
| Over USB | the [web installer](https://bmo00.github.io/esp32-emu-loader/) (it erases the whole flash, the Bluetooth pairings too; take the card out of the board first), or `esptool.py --chip esp32 --baud 460800 write_flash 0x220000 loader-<version>.bin` |

## Files of a release
| File | Address | Use |
|---|---|---|
| `loader-full-<version>.bin` | `0x0` | first installation, after `erase_flash` |
| `loader-<version>.bin` | `0x220000` | updates, over WiFi or USB |
| `bootloader.bin` | `0x1000` | only when a release says it changes the bootloader |
| `loader.ini.example` | | the settings file with every option explained |

How the flash is divided: [Flash layout](technical.md#flash-layout).
