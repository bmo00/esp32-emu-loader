# Teclados de los emuladores

[README](../../README.es.md) · [Instalación](installation.md) · [Tarjeta SD](sd-card.md) · [Menú](menu.md) · [Mandos](controllers.md) · **Teclados** · [WiFi y página web](wifi.md) · [Ajustes](loader-ini.md) · [English](../en/keyboards.md)

Qué hace cada tecla de un teclado PS/2 o USB español en ESPectrum, CPCESP y MSPX: las teclas del
ordenador original y las funciones de cada emulador. Arriba a la izquierda de cada tecla, lo que pone
en el teclado del PC.

| Color | Qué es |
|---|---|
| gris oscuro | una tecla del ordenador original |
| ámbar | una tecla especial del ordenador original (mayúsculas, control, borrar...) |
| azul | una función del emulador |
| verde | el joystick, o el teclado numérico del ordenador original |
| apagada | sin uso |

Lo marcado con \* falta comprobarlo en una placa.

## ESPectrum
ZX Spectrum 48K. Los teclados de los modelos de 128K y +2/+3 son el mismo con teclas de más (cursores,
EDIT, DELETE...), y ESPectrum las da con las mismas teclas del PC.

![Teclado de ESPectrum](../images/keyboard-espectrum-es.png)

Cada tecla del Spectrum, como en su teclado:

- **Encima**, en verde, lo que da en el modo extendido (Tab y luego la tecla); en los números, su color.
- **En blanco**, la palabra clave (`PLOT`, `LOAD`, `COPY`...); en los números, lo que dan con CAPS SHIFT
  (`EDIT`, `DELETE`, los cursores...).
- **En rojo a la derecha**, el símbolo con SYMBOL SHIFT (Ctrl).
- **Debajo**, en rojo, lo que da en el modo extendido con SYMBOL SHIFT.

Shift es CAPS SHIFT, Ctrl es SYMBOL SHIFT, Esc es BREAK, Retroceso es DELETE y las flechas son los
cursores (CAPS SHIFT con 5 a 8). Con Bloq Despl las flechas hacen de joystick.

El teclado numérico es el joystick (Kempston, Sinclair o cursores, según las opciones): 8, 4, 6 y 2
o 5, y dispara con Alt Gr; el segundo disparo es Win derecha o Menú. Fin también pausa.

| Teclas | Función |
|---|---|
| Ctrl + F1 | el mapa del teclado de la máquina |
| Ctrl + F2 | turbo |
| Ctrl + F3 | el segundo dispositivo PS/2 |
| Ctrl + F4 | los DPI del ratón |
| Ctrl + F5 a F8 | centrar la imagen (CRT) |
| Ctrl + F9 | POKE |
| Ctrl + F10 | NMI |
| Ctrl + F11 | reset a TR-DOS |
| Shift + F1 | información del hardware |
| Shift + F2 | entrada de audio |
| Shift + F3 | expulsar el disco |
| Shift + F4 | bloques de la cinta |
| Shift + F5 | expulsar la cinta |
| Shift + F6 | grabar la música del AY |

## CPCESP
Amstrad CPC (464, 664 y 6128).

![Teclado de CPCESP](../images/keyboard-cpcesp-es.png)

Las teclas van **por posición**, como en un teclado del CPC: arriba en gris, lo que dan con SHIFT. Por
ejemplo, Ñ es `:` y con SHIFT `*`. Fin o la tecla Menú son COPY, Supr es CLR y Retroceso es DEL. El
teclado numérico da las teclas de función del CPC (`f0` a `f9`, `f.` y `ENTER`). Con Bloq Despl las
flechas hacen de joystick.

| Teclas | Función |
|---|---|
| Ctrl + F1 | ayuda |
| Ctrl + F2 | turbo |
| Ctrl + F4 | dar la vuelta al disco |
| Ctrl + F5 | bloques de la cinta |
| Ctrl + F7 / F8 | centrar la imagen en vertical (CRT) |
| Shift + F1 | información del hardware |
| Shift + F2 | entrada de audio |
| Shift + F4 | expulsar el disco |
| Shift + F5 | expulsar la cinta |
| Shift + F7 / F8 | centrar la imagen en horizontal (CRT) |

Al encender, manteniendo dos teclas: 1, 2 o 3 con Q (VGA a 60 Hz), W (VGA a 50 Hz) o E (CRT de 15 kHz)
eligen el modo de vídeo, 4 + W es 576p y 0 + Z borra sus ajustes.

## MSPX
MSX1. MSPX no tiene distribuciones de teclado: las teclas van **por posición**, como en un teclado de
Estados Unidos, y arriba en gris está lo que dan con SHIFT. Por ejemplo, Ñ es `;` y ´ es `'`; Ç es la
tecla muerta de los acentos.

![Teclado de MSPX](../images/keyboard-mspx-es.png)

Alt es GRAPH, Alt Gr es CODE, el Ctrl de la derecha es SELECT y Fin es STOP. F1 a F5 son las teclas de
función del MSX. Con Bloq Num el teclado numérico es el del MSX; sin él, es el joystick 1 (8, 4, 6 y 2
o 5, y dispara con espacio o M). No lee el teclado ZX Spectrum de las placas ESPectrum.

| Teclas | Función |
|---|---|
| Ctrl + F6 a F8 | centrar la imagen (CRT) |
| Ctrl + F9 | POKE |
| Ctrl + F10 | NMI |
| Ctrl + F11 | quitar el cartucho y reiniciar |
| Shift + F8 | información del hardware |
