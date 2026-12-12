# Keyboards, controllers and boards

[README](../../README.md) · [Installation](installation.md) · [SD card](sd-card.md) · [Menu](menu.md) · **Controllers** · [Keyboards](keyboards.md) · [WiFi and web page](wifi.md) · [Settings](loader-ini.md) · [Español](../es/controllers.md)

| What | Where it works | Needs |
|---|---|---|
| PS/2 keyboard | menu and WiFi mode | the first PS/2 port. On ESPectrum boards, the USB-A socket: it carries PS/2, not USB, so it takes a PS/2 keyboard with an adapter or a USB keyboard that also speaks PS/2. Plain USB keyboards need a USB to PS/2 adapter such as [USB2PS2](#usb-keyboards) |
| ZX Spectrum keyboard | menu and WiFi mode | an ESPectrum or ESPectrum+ board |
| DB9 joysticks | menu and WiFi mode | a [DB9 adapter](#db9-joysticks) (DB9 to PS/2): ESPjoy, PowaJoy |
| Bluetooth pads and keyboard | menu, and the emulators that have Bluetooth (ESPectrum 1.5, MSPX 0.1) | nothing: any board, with or without PSRAM |

The foot of the menu shows a mark for each keyboard, mouse and joystick found, and the Bluetooth mark.
Each kind of keyboard has its own: PS/2 (cyan frame), the membrane of the ZX Spectrum (grey, with the
rainbow) and Bluetooth (blue frame, while one is connected). A PS/2 mouse is a cyan mouse. A joystick
on a DB9 adapter shows as a stick (Atari type) until a button only a Mega Drive pad has (A, START,
MODE, X, Y, Z) arrives, then as a Mega Drive pad; a Bluetooth pad as a blue pad. In the Bluetooth
screen a Bluetooth mouse is a blue mouse.

Devices can be plugged in and out with the menu or the WiFi mode on: a mouse shows up when it is
plugged in and goes within a few seconds when it is pulled out (the loader asks it every second or
two), as a keyboard that was there at power on; a keyboard plugged in later shows with its first key
and stays; a Bluetooth pad goes when it disconnects. A DB9 adapter is
never asked anything (it cannot answer, and could not send its buttons meanwhile): its joystick shows
with its first button, stays when it is pulled out, and goes when a keyboard or a mouse takes its port.

## Buttons of joysticks and pads
What a button does depends on the screen: the menu and the screen of the WiFi mode have their own, and
every other screen (options, questions, lists, the keyboard of the screen) takes A as yes and B as back.

| DB9 joystick (Mega Drive) | Bluetooth pad | Menu | WiFi mode | Other screens |
|---|---|---|---|---|
| directions | D-pad or left stick | arrows | | arrows |
| A (fire) | A (the lower button) | boot | versions (update) | Enter: choose, yes |
| B | B (the right one) | video mode | back to the menu | ESC: back, no |
| START | START | options | | options |
| MODE | SELECT | WiFi mode | networks | |
| Y | Y | Bluetooth | | (Bluetooth pad: ESC) |
| Z | X | filter | | (Bluetooth pad: Enter) |
| C | CAPTURE | screenshot | screenshot | screenshot |

X of a DB9 joystick does nothing: on a pad of 6 buttons it sits over A, and started emulators by
mistake. Some pads repeat a button on another (the L of an 8BitDo M30 is its Z).

A joystick of Atari type has two fire buttons at most (the adapter sends them as B and C), so it has
its own buttons, named 1 and 2: fire 2 held is a shift. A DB9 joystick is taken for one until a button
only a Mega Drive pad has arrives (A, START, MODE, X, Y, Z: the adapter does not say which kind it is).

| Atari joystick | Menu | WiFi mode | Other screens |
|---|---|---|---|
| fire 1 | boot | versions (update) | Enter: choose, yes |
| fire 2 (alone) | options | back to the menu | ESC: back, no |
| fire 2 + up | WiFi mode | networks | |
| fire 2 + down | video mode | | |
| fire 2 + left | filter | | |
| fire 2 + right | Bluetooth | | |
| fire 2 + fire 1 | screenshot | screenshot | screenshot |

While a joystick or pad is the last thing used, the texts of the screens name its buttons (A, B,
START, MODE; SELECT and X on a Bluetooth pad) instead of the keys, the foot of the menu shows those of
the menu, and the help (F1) has a section with the buttons of each kind of pad. In the WiFi mode, the name and
the password of a network are written with them on a keyboard on the screen ([WiFi](wifi.md#network)).

## ZX Spectrum keyboard
The membrane of ESPectrum and ESPectrum+ boards. It works at the same time as a PS/2 keyboard on
their USB-A socket, and the screens name its keys (BREAK, EDIT, EXT):

| Keys | Does |
|---|---|
| CAPS SHIFT + 5 6 7 8 | arrows (repeated while held) |
| ENTER, SPACE | Enter, space |
| CAPS SHIFT + SPACE (BREAK) | back, cancel |
| CAPS SHIFT + 0 (DELETE) | delete a character; in the menu, delete the saved settings |
| CAPS SHIFT + 1 (EDIT) | help |
| CAPS SHIFT + SYMBOL SHIFT (EXTEND MODE) | show or hide a password |
| letters and digits, CAPS SHIFT for capitals | the same |
| SYMBOL SHIFT + key | the red symbol of the 48K (`! @ # $ % & ' ( ) _ < > ; " = + - ^ : ? / * , .`) |

MSPX does not read the ZX Spectrum keyboard, on ESPectrum nor ESPectrum+ boards: use a PS/2 keyboard
or a Bluetooth one shared with it (the menu warns when there is none).

What each PC key does in each emulator: [Emulator keyboards](keyboards.md).

## USB keyboards
The board only speaks PS/2. A USB keyboard that does not also speak PS/2 works through a USB to PS/2
adapter such as [USB2PS2](https://github.com/destroyer-dcf/usb2ps2) by Destroyer, made for ESPectrum:
USB keyboard and mouse (revision 1.2: also cassette buttons).

## DB9 joysticks
DB9 joysticks (Atari, Mega Drive with 3 or 6 buttons) go through a DB9 adapter, which turns them
into PS/2 codes: two joysticks at a time. Any adapter that sends the joystick codes of ESPectrum
works (the emulators call it *Kbd / DB9 adapter*):

| Adapter | Made by | |
|---|---|---|
| [ESPjoy](https://antoniovillena.es/store/product/espjoy/) | board by Antonio Villena; firmware [DB9_2_Keyboard](https://github.com/dacarsoft/DB9_2_Keyboard) by David Carrión | two joysticks; its firmware also sends USB keyboard codes when plugged into a computer |
| [PowaJoy](https://github.com/hash6iron/DB9_2_Keyboard_ESPectrum) | Antonio Tamairón, to build with an Arduino Pro Mini or Nano; firmware forked from DB9_2_Keyboard | PS/2 only; adds a reset button (F11 in ESPectrum) |

| Board | Where the adapter goes |
|---|---|
| Lilygo TTGO VGA32 and other boards with two PS/2 ports | the second port (the mouse one); the keyboard stays on the first. Or the first port alone |
| ESPectrum, ESPectrum+ | the PS/2 port (USB-A socket); the ZX keyboard is the keyboard |

The adapter is found when its first button is pressed (it does not answer as a keyboard does).

With *Turn on DB9 adapter or mouse in emulators*, booting an emulator after the loader found the
adapter also selects it there (its *second PS/2 device*), if nothing or a mouse was selected:
ESPectrum, CPCESP from 1.0.rc2 and MSPX from 0.1, which have that setting (the loader finds it in
the image).

## PS/2 mouse
A PS/2 mouse goes where the emulators read their second PS/2 device: the second port on the TTGO
VGA32 and similar boards, the PS/2 port (USB-A) on ESPectrum and ESPectrum+, where the keyboard is
then the ZX one. The loader tells it from a keyboard at start-up and, with the same option, selects
it in the emulator it boots (*second PS/2 device*: mouse) and turns its mouse on: ESPectrum from 1.4
prerelease 2 (Kempston mouse) and CPCESP from 1.0.rc2 (AMX mouse; SYMBiFACE II is chosen in its
options). MSPX has no mouse. A port holds one device: the DB9 adapter or the mouse. A mouse and
joysticks together: a Bluetooth mouse with ESPectrum 1.5, or Bluetooth pads.

## Bluetooth
Two pads (Xbox, DualShock, DualSense, Switch, Wii and Wii U, 8BitDo and the others
[Bluepad32](https://github.com/ricardoquesada/bluepad32) supports, classic Bluetooth and BLE) and a
keyboard. **B** in the menu, or *Bluetooth devices* in the options, opens their
screen:

<img src="../images/bluetooth.png" width="480" alt="Bluetooth screen">

**To pair a device**: choose *Pair a new device* and put the pad or keyboard in pairing mode. For
60 seconds the first one found is accepted and remembered; you can go back to the menu meanwhile.
The pad shows its number on its lights and buzzes briefly.

| Row | Enter |
|---|---|
| Bluetooth | on or off; the menu restarts to apply it |
| Share the pairings with the emulators | on or off (below) |
| Pair a new device | starts or stops the pairing |
| each device paired (up to 4), with its state and battery | forget it (asks first) |

- A paired device connects by itself when it is switched on. Any other one is ignored outside the
  pairing.
- Pads are numbered by pairing order, whatever the order they are switched on in: the first one
  paired is pad 1 and the second pad 2 (a third one takes the number that is free).
- The mark at the foot of the menu: grey, Bluetooth on; cyan with a number, devices connected;
  amber, pairing.
- When an emulator is started the devices are let go, so the emulator can use them.
- A mouse is paired here only for the emulators (ESPectrum 1.5 reads it): it is listed *for the
  emulators* and never stays connected to the loader.

**Shared with the emulators.** ESPectrum 1.5, MSPX 0.1 and any other emulator with the same
Bluetooth software get the devices paired in the loader when they are booted, and the loader takes
the ones paired in them when it comes back: pair once, use on both sides. A device forgotten on one
side is forgotten on the other. The pads go into the joystick slots of the emulator by pairing
order (pad 1 Joystick 1, pad 2 Joystick 2), a mouse into its mouse slot (ESPectrum 1.5, with its
mouse turned on), and its Bluetooth is turned on when something is paired,
with its *Scan on boot* where it has one (ESPectrum 1.5 pr4 to rc5, MSPX), when it gets a pad.
How it is done: [Bluetooth pairings](technical.md#bluetooth-pairings).

**Without PSRAM** (some ESPectrum boards) Bluetooth works the same in the menu, with less memory to
spare: an image inside a `.zip` is flashed after a short restart of the menu, without Bluetooth, as
unzipping needs the memory it took. Whether a pad then works in the emulator is up to the emulator.
If a start with Bluetooth ever ends in a crash, the next one leaves it off, and says so.

## Boards
The loader finds out which board it runs on at start-up, in this order, and shows its name at the
foot of the menu and on the web page:

| Board | How it is recognised |
|---|---|
| ESPectrum+ | its keyboard chip (MCP23017) answers on the I2C bus |
| RobGo-RG+ | the card answers on the Olimex pins and the board sends a clock on GPIO 2 |
| Olimex ESP32-SBC-FabGL | the card answers on its pins (MISO on GPIO 35) |
| ESPectrum (Antonio Villena), with or without PSRAM | a ZX Spectrum keyboard is connected |
| Lilygo TTGO VGA32 | the card answers on its pins (MISO on GPIO 2) |

The RobGo-RG (without +) is not told apart from the others. The values read are in the log (`board`
line).

**Pins.** First PS/2 port: GPIO 33 (clock) and 32 (data). Second PS/2 port: GPIO 26 and 27, only
where they are free: not on ESPectrum (ZX keyboard) or ESPectrum+ (MCP23017). `ps2_port2=off` in
`loader.ini` leaves the second port alone.
