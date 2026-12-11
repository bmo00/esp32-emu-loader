# ESP32 Emu Loader

[English](README.md) · **Español**

Menú de arranque para placas ESP32 con VGA y ranura de tarjeta SD (Lilygo TTGO VGA32, ESPectrum,
ESPectrum+, Olimex ESP32-SBC-FabGL, RobGo-RG+; ver [Placas](docs/es/controllers.md#placas)) que
ejecuta los emuladores ESPectrum (ZX Spectrum), CPCESP (Amstrad CPC) y MSPX (MSX).

> **Proyecto independiente.** ESP32 Emu Loader no es un producto oficial: el autor de ESPectrum,
> CPCESP y MSPX no lo hace ni le da soporte. Los problemas con el loader, por favor, en las
> [issues de este repositorio](https://github.com/bmo00/esp32-emu-loader/issues), no a los
> emuladores.

Las imágenes de los emuladores se guardan en la tarjeta SD. Al elegir una, se flashea en la
partición del emulador de la placa, se le devuelve la configuración que tenía la última vez y se
arranca. El botón de reset, o encender la placa, vuelve al menú. También se pueden enviar imágenes
nuevas por WiFi desde un navegador o descargarlas de GitHub, sin sacar la tarjeta. En el menú
funcionan teclados (PS/2, el del ZX Spectrum, Bluetooth), joysticks DB9 y mandos Bluetooth.

<img src="docs/images/menu.png" width="480" alt="Menú principal">

## Empezar
1. **Instala el loader** con el [instalador web](https://bmo00.github.io/esp32-emu-loader/) (Chrome,
   Edge u Opera en un ordenador, con un cable USB), después de hacer una copia de la placa; o con
   esptool: ver [Instalación](docs/es/installation.md).
2. **Pon una tarjeta SD** (FAT32), aunque esté vacía: el loader crea `loader.ini` y sus carpetas. Copia
   las imágenes de los emuladores en `/.loader/firmwares/espectrum`, `cpcesp` o `mspx`, o descárgalas por
   WiFi (W).
3. **Enciende la placa.** Prueba los modos de vídeo uno a uno: pulsa Enter cuando veas bien la
   imagen. Luego elige el idioma por su bandera, y un emulador, y pulsa Enter.

## Documentación
**Para usarlo**

| Página | Qué hay |
|---|---|
| [Instalación](docs/es/installation.md) | instalar, actualizar, volver atrás, los ficheros de una release |
| [Tarjeta SD](docs/es/sd-card.md) | qué va en la tarjeta, los tipos de imagen (`.bin`, `.zip`, `.upg`), qué puede arrancar, los ficheros que lee cada emulador |
| [Menú y modos de vídeo](docs/es/menu.md) | teclas, qué dice la pantalla, huellas, cómo se elige el modo de vídeo |
| [Teclados, mandos y placas](docs/es/controllers.md) | teclados PS/2 y ZX, joysticks DB9, mandos y teclados Bluetooth, las placas que reconoce |
| [Teclados de los emuladores](docs/es/keyboards.md) | qué hace cada tecla del PC en ESPectrum, CPCESP y MSPX |
| [Modo WiFi y página web](docs/es/wifi.md) | gestionar la tarjeta desde un navegador: imágenes, juegos, flashear, actualizaciones, versiones de GitHub |
| [Ajustes](docs/es/loader-ini.md) | todos los ajustes del loader: qué hacen, sus valores, dónde se cambian |
| [Emuladores extra](docs/es/extra-emulators.md) | otros emuladores para las mismas placas, con su línea para `loader.ini` y un logo |

**Para saber más**

| Página | Qué hay |
|---|---|
| [Configuración de los emuladores](docs/es/emulator-settings.md) | cómo se guarda la configuración de cada versión, y qué escribe en ella el loader |
| [Cómo funciona el loader](docs/es/technical.md) | mapa de la flash, flasheo, actualizaciones, huellas, emparejamientos Bluetooth, memoria, API web |
| [Compilar](docs/es/building.md) | compilar, parches, tests, releases, herramientas |
| [Cambios](CHANGELOG.md) | qué cambió en cada versión del loader (en inglés) |
| [Hoja de ruta](ROADMAP.md) | ideas para versiones posteriores (en inglés) |
| Historial de los emuladores: [ESPectrum](docs/changelogs/espectrum.md), [CPCESP](docs/changelogs/cpcesp.md), [MSPX](docs/changelogs/mspx.md) | las notas de cada versión que conoce el loader, de GitHub y Patreon (en inglés) |

## Limitaciones
- El programa de un emulador puede ocupar como mucho 1920 KB, y ESPectrum 1.0 rc1 y anteriores no
  pueden arrancar ([Qué puede arrancar](docs/es/sd-card.md#qué-puede-arrancar)).
- Los emuladores no pueden actualizarse desde sus propios menús: pon la imagen nueva en la tarjeta,
  desde la página web o desde GitHub.
- Actualizar el loader por WiFi hace que el emulador cargado se vuelva a flashear la próxima vez que
  se arranque.
- El WiFi solo funciona en redes de 2,4 GHz.
- El Bluetooth funciona en el menú, no en el modo WiFi (no hay memoria para los dos), y recuerda 4
  dispositivos; en los emuladores, solo en los que lo tienen (ESPectrum 1.5, MSPX 0.1).

## Licencias
Este proyecto tiene licencia GNU General Public License versión 3 ([`LICENSE`](LICENSE)).

Software incluido en el firmware:

| Componente | Uso | Licencia |
|---|---|---|
| [ESP-IDF](https://github.com/espressif/esp-idf) 4.4.8 | framework; `bootloader_components/main` se basa en su bootloader | Apache 2.0 |
| [FabGL](https://github.com/fdivitto/FabGL) (commit 484eeac) | salida VGA, fuentes, teclado PS/2; parcheado con `patches/fabgl-*.patch` | GPL v3 |
| [Arduino-ESP32](https://github.com/espressif/arduino-esp32) 2.0.17 | lo necesita FabGL | LGPL 2.1 |
| [Bluepad32](https://github.com/ricardoquesada/bluepad32) 4.2.0 | mandos y teclados Bluetooth; parcheado con `patches/bluepad32-*.patch` | Apache 2.0 |
| [BTstack](https://github.com/bluekitchen/btstack) 1.6.2 (el que trae Bluepad32 4.2.0) | host Bluetooth; parcheado con `patches/btstack-*.patch` | licencia de BlueKitchen: libre para uso personal y no comercial |
| mbedTLS, lwIP, FatFs, wpa_supplicant, mDNS, esp_http_server (en ESP-IDF) | TLS, pila de red, sistema de ficheros de la tarjeta, WiFi, nombre `.local`, servidor web | Apache 2.0, BSD 3-clause, FatFs (estilo BSD), BSD, Apache 2.0, Apache 2.0 |
| tinfl / miniz (en la ROM del ESP32; para los tests del PC, la copia del esptool de ESP-IDF) | inflado de las entradas zip | MIT |

BTstack solo se puede redistribuir para uso personal y sin fines comerciales (su
[licencia](https://github.com/bluekitchen/btstack/blob/master/LICENSE)); eso vale también para los
binarios de este proyecto, además de la GPL. ESPectrum lo distribuye igual.

Código escrito a partir de otros proyectos:

| Origen | Qué | Licencia |
|---|---|---|
| [ESPectrum](https://github.com/EremusOne/ZX-ESPectrum-IDF) | detección de placa, lectura del teclado del ZX Spectrum (registro de desplazamiento y MCP23017), ajuste del reloj de la tarjeta SD | GPL v3 |
| Imágenes de CPCESP, ESPectrum y MSPX | tablas de modos de vídeo, espacios y claves NVS (leídos de las imágenes oficiales, `tools/video_modes.py`) | datos de las imágenes; las imágenes no se incluyen |

Las herramientas usadas para compilar, probar y hacer las capturas, con sus licencias, están en
[docs/es/building.md](docs/es/building.md#herramientas).

Gráficos: los logos de ESPectrum y CPCESP los descarga de sus webs `tools/make_assets.js` al
compilar, y se usan con permiso de su autor; son suyos y en este repositorio solo aparecen en las
capturas de `docs/images`. El logo del loader, el nombre de MSPX y las banderas los dibuja el mismo
script. La base de huellas de firmware
(`tools/firmware.db`) guarda resúmenes SHA-256 de las imágenes de los emuladores, no las imágenes.

## Agradecimientos
A Eremus, autor de ESPectrum, CPCESP y MSPX: este loader solo existe gracias a su trabajo. Y a todos
los que han ayudado a hacerlos, los mecenas, donantes, beta testers y la comunidad RetroESPMachine.
La tecla C muestra una pequeña demo dedicada a ellos (`main/demo.cpp`).

Las imágenes de los emuladores no se incluyen.
