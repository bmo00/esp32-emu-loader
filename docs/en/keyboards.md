# Emulator keyboards

[README](../../README.md) · [Installation](installation.md) · [SD card](sd-card.md) · [Menu](menu.md) · [Controllers](controllers.md) · **Keyboards** · [WiFi and web page](wifi.md) · [Settings](loader-ini.md) · [Español](../es/keyboards.md)

What each key of a Spanish PS/2 or USB keyboard does in ESPectrum, CPCESP and MSPX: the keys of the
original computer and the functions of each emulator. At the top left of each key, what the PC
keyboard has printed on it.

| Colour | What it is |
|---|---|
| dark grey | a key of the original computer |
| amber | a special key of the original computer (shift, control, delete...) |
| blue | a function of the emulator |
| green | the joystick, or the numeric keypad of the original computer |
| dimmed | not used |

What is marked with \* is still to be checked on a board.

## ESPectrum
ZX Spectrum 48K. The keyboards of the 128K and +2/+3 models are the same one with more keys (cursors,
EDIT, DELETE...), and ESPectrum gives them with the same PC keys.

![ESPectrum keyboard](../images/keyboard-espectrum-en.png)

Each Spectrum key, as on its keyboard:

- **Above**, in green, what it gives in extended mode (Tab, then the key); on the digits, their colour.
- **In white**, the keyword (`PLOT`, `LOAD`, `COPY`...); on the digits, what they give with CAPS SHIFT
  (`EDIT`, `DELETE`, the cursors...).
- **In red on the right**, the symbol with SYMBOL SHIFT (Ctrl).
- **Below**, in red, what it gives in extended mode with SYMBOL SHIFT.

Shift is CAPS SHIFT, Ctrl is SYMBOL SHIFT, Esc is BREAK, Backspace is DELETE and the arrows are the
cursors (CAPS SHIFT with 5 to 8). With Scroll Lock the arrows are a joystick.

The numeric keypad is the joystick (Kempston, Sinclair or cursors, by the options): 8, 4, 6 and 2 or
5, firing with Alt Gr; the second fire is the right Win or Menu key. End pauses too.

| Keys | Function |
|---|---|
| Ctrl + F1 | the keyboard map of the machine |
| Ctrl + F2 | turbo |
| Ctrl + F3 | the second PS/2 device |
| Ctrl + F4 | mouse DPI |
| Ctrl + F5 to F8 | centre the picture (CRT) |
| Ctrl + F9 | POKE |
| Ctrl + F10 | NMI |
| Ctrl + F11 | reset to TR-DOS |
| Shift + F1 | hardware info |
| Shift + F2 | audio input |
| Shift + F3 | eject the disk |
| Shift + F4 | tape blocks |
| Shift + F5 | eject the tape |
| Shift + F6 | record the AY music |

## CPCESP
Amstrad CPC (464, 664 and 6128).

![CPCESP keyboard](../images/keyboard-cpcesp-en.png)

The keys go **by place**, as on a CPC keyboard: above in grey, what they give with SHIFT. For
example, Ñ is `:` and with SHIFT `*`. End or the Menu key are COPY, Delete is CLR and Backspace is
DEL. The numeric keypad gives the function keys of the CPC (`f0` to `f9`, `f.` and `ENTER`). With
Scroll Lock the arrows are a joystick.

| Keys | Function |
|---|---|
| Ctrl + F1 | help |
| Ctrl + F2 | turbo |
| Ctrl + F4 | turn the disk over |
| Ctrl + F5 | tape blocks |
| Ctrl + F7 / F8 | centre the picture vertically (CRT) |
| Shift + F1 | hardware info |
| Shift + F2 | audio input |
| Shift + F4 | eject the disk |
| Shift + F5 | eject the tape |
| Shift + F7 / F8 | centre the picture horizontally (CRT) |

At power on, holding two keys: 1, 2 or 3 with Q (VGA at 60 Hz), W (VGA at 50 Hz) or E (15 kHz CRT)
choose the video mode, 4 + W is 576p and 0 + Z erases its settings.

## MSPX
MSX1. MSPX has no keyboard layouts: the keys go **by place**, as on a United States keyboard, and above
in grey is what they give with SHIFT. For example, Ñ is `;` and ´ is `'`; Ç is the dead key of the
accents.

![MSPX keyboard](../images/keyboard-mspx-en.png)

Alt is GRAPH, Alt Gr is CODE, the right Ctrl is SELECT and End is STOP. F1 to F5 are the function keys
of the MSX. With Num Lock the numeric keypad is the one of the MSX; without it, it is joystick 1 (8, 4,
6 and 2 or 5, firing with space or M). It does not read the ZX Spectrum keyboard of ESPectrum boards.

| Keys | Function |
|---|---|
| Ctrl + F6 to F8 | centre the picture (CRT) |
| Ctrl + F9 | POKE |
| Ctrl + F10 | NMI |
| Ctrl + F11 | remove the cartridge and reset |
| Shift + F8 | hardware info |
