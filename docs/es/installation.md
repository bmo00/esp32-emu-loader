# Instalación

[README](../../README.es.md) · **Instalación** · [Tarjeta SD](sd-card.md) · [Menú](menu.md) · [Mandos](controllers.md) · [Teclados](keyboards.md) · [WiFi y página web](wifi.md) · [Ajustes](loader-ini.md) · [English](../en/installation.md)

Hace falta la placa, un cable USB y una tarjeta SD en FAT32.

> **Saca la tarjeta microSD de la placa antes de conectarla al ordenador**, instales como instales. En
> la TTGO VGA32 y placas parecidas la tarjeta sujeta el GPIO12, un pin que el chip lee al arrancar: con
> la tarjeta puesta la flash recibe otra tensión, y hacer la copia, instalar o restaurar puede fallar,
> o decir que ha ido bien sin escribir nada. Vuelve a ponerla cuando la placa esté instalada.

## Instalador web
La forma más fácil: abre el **[instalador web](https://bmo00.github.io/emu-loader-esp32/)** con
Chrome, Edge u Opera en un ordenador (Firefox, Safari y los móviles no pueden usar el puerto USB).

<img src="../images/installer.png" width="640" alt="Instalador web">

1. Elige la versión (por defecto la última).
2. Marca *He sacado la tarjeta microSD de la placa*, pulsa **Conectar** y elige el puerto de la placa. Si no aparece, instala el driver de su chip
   USB: [CH340](https://www.wch-ic.com/downloads/CH341SER_ZIP.html) (TTGO VGA32 y la mayoría) o [CP210x](https://www.silabs.com/developers/usb-to-uart-bridge-vcp-drivers).
3. Pulsa **Hacer copia** (recomendado): se descarga toda la flash como fichero, en unos 2 minutos.
4. Pulsa **Instalar**: se borra la flash y se escribe el loader, en un minuto más o menos; la placa
   se reinicia sola.
5. Prepara la tarjeta (paso 3 de *Con esptool*) y enciende la placa.

**Restaurar una copia...** escribe en la placa una copia hecha antes, para volver a lo que tenía.

## Con esptool
[esptool](https://github.com/espressif/esptool) en un ordenador, y los ficheros de las
[releases](https://github.com/bmo00/emu-loader-esp32/releases); `<versión>` es el número de la
release.

1. **Haz una copia de la placa**, para poder volver atrás:

       esptool.py --chip esp32 read_flash 0 0x400000 backup.bin

2. **Flashea el loader**. Esto borra toda la flash:

       esptool.py --chip esp32 erase_flash
       esptool.py --chip esp32 --baud 460800 write_flash 0x0 loader-full-<versión>.bin

3. **Pon una tarjeta SD**, aunque esté vacía: el loader crea `loader.ini` y sus carpetas. Copia las
   imágenes de los emuladores en sus carpetas, o descárgalas en el modo WiFi (ver
   [Tarjeta SD](sd-card.md)).
4. **Enciende la placa** con la tarjeta puesta. La primera vez muestra los modos de vídeo uno tras
   otro: pulsa Enter cuando veas bien la imagen (ver [Modos de vídeo](menu.md#modos-de-vídeo)).
   Después pregunta el idioma ([Primer arranque](menu.md#primer-arranque)).

Para volver a lo que tenía la placa: `esptool.py --chip esp32 write_flash 0x0 backup.bin`, o
**Restaurar una copia...** en el instalador web.

## Actualizar
La versión en uso está en el pie del menú, a la derecha.

| Cómo | |
|---|---|
| Sin cable | desde la página web de la placa o desde GitHub: ver [Actualizaciones del loader](wifi.md#loader). La configuración guardada y la tarjeta no cambian |
| Por USB | el [instalador web](https://bmo00.github.io/emu-loader-esp32/) (borra toda la flash, también los emparejamientos Bluetooth; saca antes la tarjeta de la placa), o `esptool.py --chip esp32 --baud 460800 write_flash 0x220000 loader-<versión>.bin` |

## Ficheros de una release
| Fichero | Dirección | Uso |
|---|---|---|
| `loader-full-<versión>.bin` | `0x0` | primera instalación, después de `erase_flash` |
| `loader-<versión>.bin` | `0x220000` | actualizaciones, por WiFi o por USB |
| `bootloader.bin` | `0x1000` | solo cuando una release diga que cambia el bootloader |
| `loader.ini.example` | | el fichero de ajustes del loader con todas las opciones explicadas (en inglés) |

Cómo se reparte la flash: [Mapa de la flash](technical.md#mapa-de-la-flash).
