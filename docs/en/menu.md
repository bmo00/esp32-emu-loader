# Menu and video modes

[README](../../README.md) · [Installation](installation.md) · [SD card](sd-card.md) · **Menu** · [Controllers](controllers.md) · [Keyboards](keyboards.md) · [WiFi and web page](wifi.md) · [Settings](loader-ini.md) · [Español](../es/menu.md)

<img src="../images/menu.png" width="480" alt="Main menu">

Choose an emulator with Left and Right, a version with Up and Down, and press Enter. The loader
saves the settings of the emulator that was running, flashes the one chosen, gives it back the
settings it had and starts it. The reset button, or switching the board on, comes back here.

There is a card for each emulator with at least one image on the card, so the menu shows one, two
or three of them (more scroll, with arrows at the sides, and stop at the first and the last one). With no images at all, the place of the
cards says where to copy them and there is no version box; W still opens the
[WiFi mode](wifi.md) to upload them.

<img src="../images/menu-empty.png" width="320" alt="Menu without emulator images">

Under the system of the selected emulator, the computers it emulates scroll from right to left
(ESPectrum: 48K, 128K, +2, +2A, +3, Pentagon, TK90X, TK95 and ZX81 with its ROM; CPCESP: CPC 464,
664 and 6128; MSPX: MSX1 PAL and NTSC).

When an emulator is already loaded it starts by itself after a few seconds (*Auto boot*) unless a
key is pressed; the countdown shows at the top.

## Keys
| Key | Action |
|---|---|
| Left / Right | emulator |
| Up / Down | version (Page Up / Page Down: 10 at a time; Home / End: newest / oldest) |
| Enter | boot the version |
| digit held + letter | boot the version with the [boot keys of the emulator](#boot-keys-of-the-emulators) |
| Delete | *Reset settings*: delete the saved settings of the version (asks first) |
| F | show only one kind of version: release, release candidate, prerelease, beta, alpha |
| V | [video modes](#video-modes) |
| O | [options](#options) |
| W | [WiFi mode and web page](wifi.md) |
| B | [Bluetooth](controllers.md#bluetooth) |
| C | thanks screen |
| X | diagnosis panel: internal memory (free/largest block, lowest), PSRAM, load of each core and the two tasks with the least stack left, in amber or red when short; also in the WiFi mode and on the web page |
| F1 | help, with these keys |
| Print Screen | screenshot to `/.loader/screenshots/` (any screen; the top left corner flashes) |
| Ctrl+Alt+Delete, F12 | restart the loader |

Joysticks, pads and the ZX Spectrum keyboard have their own keys: see
[Controllers](controllers.md).

## What the screen says
**The version box**, under the emulators, has on its first line, centred, a mark of where the version
is published (GitHub, Patreon, web, private) and the version, with the date it was published when the
fingerprint list knows it: `1.4.11 (11-08-2025)`. On the second line, its position on the left, and
centred under the first line its kind (release, release candidate, prerelease, beta, alpha) followed by:

| Text | Meaning |
|---|---|
| `11/31` | position among the versions shown; `4/9 (31)` when the filter hides some |
| `(upg)` (cyan) | an [update file](sd-card.md#emulator-images), the app alone: its version is the one of its fingerprint |
| `loaded` (green) | the version now in the board: it boots at once, without flashing |
| red or amber text | it cannot run, or only in part: see [What can run](sd-card.md#what-can-run) |
| two marks at the end | where it comes from and its fingerprint (below) |

**The foot**, under the coloured stripe: the board and the video mode on the left; on the right, the
keyboards (ZX membrane, PS/2, Bluetooth) and joysticks found with the Bluetooth mark, and under them the
version of the loader.

### Fingerprints and origin
The loader recognises the known images by their contents (SHA-256), while the menu waits. A known
image is shown with its real version, whatever its file name, and with a mark of where it is
published:

| Mark | Published on |
|---|---|
| white git branch | GitHub |
| coral P | Patreon |
| amber globe | the web pages of the emulators |
| green envelope | private |

With the option *Verify firmwares* a second mark says how sure the loader is:

| Mark | Meaning |
|---|---|
| green ✓ | verified: the same file as the official one |
| amber ✓ | known, not confirmed yet |
| red ✗ | not in the list, or different from the version its name says (asks before booting) |
| grey ··· | not looked at yet |

What the list holds and how to add to it: [Fingerprints](technical.md#fingerprints).

## First start
On a card without `loader.ini`, after the video mode, the loader asks for the language: the flags of
the five, the one chosen big and its texts in that language. Arrows choose and Enter accepts; after
10 seconds without a key the one chosen stays (Spanish to begin with). It is saved in `loader.ini`
and can be changed later in the options or on the web page.

<img src="../images/first-language.png" width="480" alt="Language of the first start">

## Options
<img src="../images/options.png" width="480" alt="Options screen">

O opens them, by section (General, Video, Emulators, Bluetooth, Updates) in a list that scrolls: arrows
and Space change a value, ESC saves and goes back. Every option, with its
values, is in [Settings](loader-ini.md).

## Video modes
The picture is chosen in one of three ways:

1. **By itself, the first time** (and whenever `video=auto`): the modes are shown one after another,
   a few seconds each, the most compatible ones first. Press Enter when you see it well.
2. **V in the menu**: a list of modes. The one chosen is tried, and kept only if Enter is pressed
   within 10 seconds, so a mode the screen cannot show goes away by itself.
3. **Keys held while switching on**, when nothing can be seen: a digit and a letter of the table. V
   alone starts the search of point 1.

<img src="../images/video-modes.png" width="480" alt="List of video modes">

| # | Keys | Mode | Horizontal | Vertical |
|---|---|---|---|---|
| 0 | 1+Q | VGA 384x288 60Hz | 35.4 kHz | 59.1 Hz |
| 1 | 2+Q | VGA 400x300 60Hz | 37.9 kHz | 60.3 Hz |
| 2 | 3+Q | VGA 720x288 60Hz | 35.8 kHz | 60.0 Hz |
| 3 | 1+W | VGA 384x288 50Hz | 31.3 kHz | 50.1 Hz |
| 4 | 2+W | VGA 400x300 50Hz | 31.3 kHz | 50.1 Hz |
| 5 | 3+W | VGA 720x288 50Hz | 31.3 kHz | 50.1 Hz |
| 6 | 1+E | CRT 384x288 50Hz | 15.6 kHz | 50.1 Hz |
| 7 | 2+E | CRT 384x288 50Hz (same as 6) | 15.6 kHz | 50.1 Hz |
| 8 | 3+E | CRT 768x288 50Hz | 15.6 kHz | 50.1 Hz |
| 9 | 4+W | VGA 720x576 50Hz | 31.3 kHz | 50.1 Hz |

They are the modes of CPCESP 1.0, with the same numbers, keys and timing. In the CRT modes (TV sets
at 15 kHz) the picture moves with *Picture position, horizontal (CRT)* and *vertical* in the options.
With *Apply the video mode to the emulators* the emulator starts in the same mode: see
[Emulator settings](emulator-settings.md#what-the-loader-writes-before-booting).

### Boot keys of the emulators
The emulators read their own keys held at power on only for a few milliseconds after starting: when
they start from the loader, the keys held since before are not seen. Instead, in the menu, press the
digit and the letter together (the digit first: W alone opens the WiFi mode): the selected version
boots at once, and the loader writes in its settings what those keys mean to it, as the emulator
would.

| Emulator | Keys |
|---|---|
| ESPectrum, MSPX | 1 VGA 60 Hz, 2 VGA 50 Hz, 3 CRT 15 kHz; with 1 or 2, Q is 4:3 (320x240) and W 16:9 (360x200) |
| CPCESP | the same as the loader (table above) |

They win over *Apply the video mode to the emulators* for that boot only: the next boot from the
menu writes the mode of the menu again if that option is on. With a digit held, W boots and does not
open the WiFi mode. 0+Z of ESPectrum (erase its settings) is not passed on: use Delete in the menu.
