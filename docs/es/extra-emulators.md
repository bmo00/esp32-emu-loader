# Emuladores extra

[README](../../README.es.md) · [Ajustes](loader-ini.md#emuladores-extra) · [WiFi y página web](wifi.md#emuladores) · **Emuladores extra** · [English](../en/extra-emulators.md)

Se pueden añadir al menú otros emuladores para las mismas placas con una línea en `loader.ini`
([cómo](loader-ini.md#emuladores-extra)). Estos publican sus imágenes en GitHub, y su línea de abajo
permite al [modo WiFi](wifi.md#novedades) encontrar y descargar sus versiones. ESPeccy tiene logo
propio; los de los demás, que no tienen, se han dibujado para esta página. Súbelos desde la
[página web](wifi.md#emuladores).

<img src="../images/extras-1.png" width="300" alt="Menú con emuladores extra"> <img src="../images/extras-2.png" width="300" alt="Menú con emuladores extra"> <img src="../images/extras-3.png" width="300" alt="Menú con emuladores extra">

> Estos emuladores son proyectos de sus autores, sin relación con el loader: sus funciones, ficheros
> y problemas están en sus repositorios. Sus imágenes pasan `tools/check_firmware.py` (caben en la
> partición del emulador y no necesitan SPIFFS); aún no se han probado en una placa con el loader.
> Solo se ejecutan: el loader guarda y restaura su configuración, pero no escribe nada en ella.

## Añadir uno
1. **La línea**: cópiala en `loader.ini`, como `extra_emulator1` a `extra_emulator16` (cada número
   una vez). El siguiente arranque crea su carpeta en `/.loader/firmwares`.
2. **Las imágenes**: en el modo WiFi, *Novedades* → *Buscar versiones*, y descárgalas (se guardan
   como `<nombre>.<versión>.bin`). O descarga tú el fichero de la release y cópialo en la carpeta
   con ese nombre, por ejemplo `/.loader/firmwares/coco/CoCo.0.24.0.bin`.
3. **El logo**: en el modo WiFi, *Emuladores* → el emulador → *Cambiar logo*, y la imagen de esta
   página. O `tools/make_logo.py <logo.png> <carpeta> <tarjeta>`.

Necesitan un teclado PS/2, y todos menos ESPeccy una placa con PSRAM (ESP32-WROVER, como la TTGO
VGA32 v1.4): ESPeccy publica también una versión sin PSRAM (`.nopsram`). Los ficheros que leen van
en la misma tarjeta.

Todas las líneas juntas:

```
extra_emulator1=especcy | ESPeccy | ZX Spectrum | 48K · 128K · +2A · Pentagon · TK90X · TK95 · ZX81 (ROM) | SplinterGU/ESPeccy | complete_firmware.bin, complete_firmware_nopsram.bin:nopsram
extra_emulator2=coco | CoCo | Tandy CoCo | CoCo 2 · CoCo 3 | reyco2000/TTGO-VGA32-COCO | firmware.bin
extra_emulator3=appleii | Apple II | Apple II | II · II+ · IIe | reyco2000/ESP32-TTGO-VGA_AppleII_Emulator | firmware.bin
extra_emulator4=pcxt | PC/XT | IBM PC/XT | CGA · Hercules · EGA | lgpf/xpc-esp32 | firmware.bin
extra_emulator5=macplus | Mac Plus | Macintosh | | reyco2000/TTGOVGA32intosh | firmware.bin
extra_emulator6=mc1000 | MC-1000 | CCE MC-1000 | | ESP-WORKS/TTGO-VGA32-MC-1000 | firmware.bin
```

## Los emuladores

### ESPeccy

<img src="https://raw.githubusercontent.com/SplinterGU/ESPeccy/master/logos/ESPeccy.png" width="224" alt="ESPeccy">

| | |
|---|---|
| Sistema | ZX Spectrum (48K · 128K · +2A · Pentagon · TK90X · TK95 · ZX81 (ROM)) |
| Proyecto | [SplinterGU/ESPeccy](https://github.com/SplinterGU/ESPeccy) |
| Licencia | GPL-3.0 |
| Qué lee | snapshots `.sna`, `.z80` y `.sp`, cintas `.tap` y `.tzx`, `.p` (ZX81), discos `.trd`, `.scl` y `.dsk` |
| Logo | [su propio logo](https://github.com/SplinterGU/ESPeccy/blob/master/logos/ESPeccy.png), en su repositorio |
| Ficheros | `complete_firmware.bin` y, sin PSRAM, `complete_firmware_nopsram.bin`, guardados como `ESPeccy.<etiqueta>.bin` y `ESPeccy.<etiqueta>.nopsram.bin` |

```
extra_emulator1=especcy | ESPeccy | ZX Spectrum | 48K · 128K · +2A · Pentagon · TK90X · TK95 · ZX81 (ROM) | SplinterGU/ESPeccy | complete_firmware.bin, complete_firmware_nopsram.bin:nopsram
```

### CoCo

<img src="../extra-emulators/logos/coco.png" width="224" alt="CoCo">

| | |
|---|---|
| Sistema | Tandy CoCo (CoCo 2 · CoCo 3) |
| Proyecto | [reyco2000/TTGO-VGA32-COCO](https://github.com/reyco2000/TTGO-VGA32-COCO) |
| Licencia | GPL-3.0 |
| Qué lee | cartuchos `.ccc` y `.rom`, discos `.dsk` y `.vdk`, discos duros `.vhd` |
| Logo | [`coco.png`](../extra-emulators/logos/coco.png) |

```
extra_emulator2=coco | CoCo | Tandy CoCo | CoCo 2 · CoCo 3 | reyco2000/TTGO-VGA32-COCO | firmware.bin
```

### Apple II

<img src="../extra-emulators/logos/appleii.png" width="224" alt="Apple II">

| | |
|---|---|
| Sistema | Apple II (II · II+ · IIe) |
| Proyecto | [reyco2000/ESP32-TTGO-VGA_AppleII_Emulator](https://github.com/reyco2000/ESP32-TTGO-VGA_AppleII_Emulator) |
| Licencia | sin indicar |
| Qué lee | discos `.dsk`, `.do`, `.po` y `.nib`, disco duro |
| Logo | [`appleii.png`](../extra-emulators/logos/appleii.png) |

```
extra_emulator3=appleii | Apple II | Apple II | II · II+ · IIe | reyco2000/ESP32-TTGO-VGA_AppleII_Emulator | firmware.bin
```

### PC/XT

<img src="../extra-emulators/logos/pcxt.png" width="224" alt="PC/XT">

| | |
|---|---|
| Sistema | IBM PC/XT (CGA · Hercules · EGA) |
| Proyecto | [lgpf/xpc-esp32](https://github.com/lgpf/xpc-esp32) |
| Licencia | GPL-3.0 |
| Qué lee | MS-DOS; discos duros en `\HD`, disquetes en `\DISK`; ratón PS/2 |
| Logo | [`pcxt.png`](../extra-emulators/logos/pcxt.png) |

```
extra_emulator4=pcxt | PC/XT | IBM PC/XT | CGA · Hercules · EGA | lgpf/xpc-esp32 | firmware.bin
```

### Mac Plus

<img src="../extra-emulators/logos/macplus.png" width="224" alt="Mac Plus">

| | |
|---|---|
| Sistema | Macintosh |
| Proyecto | [reyco2000/TTGOVGA32intosh](https://github.com/reyco2000/TTGOVGA32intosh) |
| Licencia | MIT |
| Qué lee | su ROM (`vMAC.ROM`) y disco de sistema (`disk.img`) en la tarjeta, no incluidos; ratón PS/2 |
| Logo | [`macplus.png`](../extra-emulators/logos/macplus.png) |

```
extra_emulator5=macplus | Mac Plus | Macintosh | | reyco2000/TTGOVGA32intosh | firmware.bin
```

### MC-1000

<img src="../extra-emulators/logos/mc1000.png" width="224" alt="MC-1000">

| | |
|---|---|
| Sistema | CCE MC-1000 |
| Proyecto | [ESP-WORKS/TTGO-VGA32-MC-1000](https://github.com/ESP-WORKS/TTGO-VGA32-MC-1000) |
| Licencia | sin indicar |
| Qué lee | cintas `.cas` en `/MC-1000/CAS` |
| Logo | [`mc1000.png`](../extra-emulators/logos/mc1000.png) |

```
extra_emulator6=mc1000 | MC-1000 | CCE MC-1000 | | ESP-WORKS/TTGO-VGA32-MC-1000 | firmware.bin
```

## Otros
Cualquier otro emulador cuya imagen quepa (`tools/check_firmware.py` dice OK) se añade igual. Sin repositorio, deja ese campo vacío y copia sus imágenes en su carpeta.
