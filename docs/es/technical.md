# Cómo funciona el loader

[README](../../README.es.md) · [Configuración de los emuladores](emulator-settings.md) · [Compilar](building.md) · [English](../en/technical.md)

Lo que hay detrás de las pantallas, para quien quiera saberlo o cambiar el loader. Cómo se usa está
explicado en las otras páginas.

- [Visión general](#visión-general)
- [Mapa de la flash](#mapa-de-la-flash)
- [Menú y modo WiFi](#menú-y-modo-wifi)
- [Flashear un emulador](#flashear-un-emulador)
- [Actualizaciones del loader](#actualizaciones-del-loader)
- [Huellas](#huellas)
- [Emparejamientos Bluetooth](#emparejamientos-bluetooth)
- [Memoria](#memoria)
- [API web](#api-web)

## Visión general

```mermaid
flowchart TB
  web["Página web<br/>móvil u ordenador"]
  gh["GitHub y los instaladores web<br/>de los emuladores"]
  subgraph flash["Flash de la placa (4 MB)"]
    boot["bootloader"]
    ldr["loader<br/>menú y modo WiFi"]
    esp0["esp0<br/>el emulador cargado"]
    nvs["nvs<br/>su configuración"]
  end
  subgraph card["Tarjeta SD"]
    fw["/.loader/firmwares<br/>imágenes de cada emulador"]
    st["/.loader/settings<br/>NVS de cada versión"]
    ini["loader.ini"]
  end
  boot --> ldr
  boot --> esp0
  ldr -- "flashea la versión elegida" --> esp0
  ldr -- "guarda y restaura la configuración" --> nvs
  nvs <--> st
  fw --> ldr
  ini --> ldr
  web <-- "WiFi: ficheros, ajustes, arranque" --> ldr
  gh -- "versiones nuevas por HTTPS" --> ldr
```

El loader vive en su propia partición y nunca funciona a la vez que un emulador: flashea la versión
elegida en `esp0`, con la configuración que tenía esa versión (guardada en la tarjeta, una copia por
versión), y se reinicia en ella. Encender, el botón de reset o el reinicio del propio loader vuelven
al menú.

## Mapa de la flash

    dirección  partición        tamaño    contenido
    0x000000  +----------------+---------+
              | (reservado)    |    4 KB |
    0x001000  +----------------+---------+
              | bootloader     |   28 KB | abre el menú al encender, con el botón de reset o al reiniciar el loader
    0x008000  +----------------+---------+
              | tabla de part. |    4 KB |
    0x009000  +----------------+---------+
              | nvs            |  212 KB | configuración del emulador cargado
    0x03E000  +----------------+---------+
              | otadata        |    8 KB | programa que arranca tras otros reinicios
    0x040000  +----------------+---------+
              | esp0           | 1920 KB | partición del emulador
    0x220000  +----------------+---------+
              | loader         | 1856 KB | el menú y el modo WiFi (partición factory)
    0x3F0000  +----------------+---------+
              | ldrstate       |   16 KB | qué hay cargado en esp0
    0x3F4000  +----------------+---------+
              | ldrnvs         |   48 KB | lo que el loader guarda en la flash: emparejamientos Bluetooth
    0x400000  +----------------+---------+

`nvs`, `otadata` y `esp0` están donde los esperan las imágenes oficiales de los emuladores, así que
sus programas funcionan sin cambios; por eso también un emulador tiene 1920 KB y no más. Las imágenes
oficiales tienen una segunda partición (`esp1`) donde los emuladores se actualizan solos: aquí ese sitio es
el loader, así que no pueden. La tabla es `partitions.csv`.

Qué programa arranca el bootloader:

```mermaid
flowchart TD
  start(["Arranque del chip"]) --> v{"¿Flash a 1,8 V y es de 3,3 V?"}
  v -- sí --> fix["Pone 3,3 V (registros del RTC)"] --> m
  v -- no --> m{"Marca en la memoria del RTC"}
  m -- "el loader pidió el menú, o estaba en marcha" --> L["partición loader"]
  m -- "instalando un loader nuevo" --> c{"¿Más de 3 arranques?"}
  c -- sí --> L
  c -- no --> E["esp0: el loader nuevo, paso 2"]
  m -- ninguna --> p{"¿Encendido o botón de reset?"}
  p -- sí --> L
  p -- "no: reinicio del emulador" --> O["otadata: el emulador de esp0"]
```

El loader mantiene su marca mientras el menú o el modo WiFi están en marcha, así que un fallo ahí
(un cuelgue, un watchdog) vuelve a arrancar el loader, que escribe en su log por qué arrancó y dónde
fue el fallo (`main/fault.c`); la borra antes de arrancar un emulador.

### Tablas de particiones de las imágenes oficiales
Cada imagen oficial lleva su propia tabla de particiones en 0x8000; el loader solo flashea su
programa (desde 0x40000) en `esp0`, y mantiene su propia tabla. Leídas de todas las imágenes de la
[lista de huellas](#huellas) (`tools/check_firmware.py` dice cuál tiene un fichero):

| Tabla | Imágenes | Particiones (dirección, tamaño) |
|---|---|---|
| A | ESPectrum 1.0 beta 1 a 1.0 rc3 | `nvs` 0x9000 20 KB · `otadata` 0xE000 8 KB · `48k` (programa) 0x10000 768 KB · `spiffs` 0xD0000 3264 KB |
| B | ESPectrum 1.0 | `otadata` 0xE000 8 KB · `48k` (programa) 0x10000 768 KB · `128k` (programa) 0xD0000 768 KB · `nvs` 0x190000 48 KB · `spiffs` 0x19C000 2448 KB |
| C | ESPectrum 1.1, 1.2; CPCESP 0.84, 0.84.1, 0.85.pr1 | `nvs` 0x9000 212 KB · `otadata` 0x3E000 8 KB · `esp0` a `esp3` (programas) 0x40000, 0x130000, 0x220000, 0x310000, 960 KB cada uno |
| D | ESPectrum 1.3, 1.3.2 | `nvs` 0x9000 212 KB · `otadata` 0x3E000 8 KB · `esp0` a `esp2` (programas) 0x40000, 0x180000, 0x2C0000, 1280 KB cada uno |
| E | ESPectrum desde la 1.4.11; CPCESP 0.85, desde la 0.85.pr2; MSPX | `nvs` 0x9000 212 KB · `otadata` 0x3E000 8 KB · `esp0`, `esp1` (programas) 0x40000, 0x220000, 1920 KB cada uno |

C, D y E tienen `nvs` y `otadata` donde los tiene el loader y empiezan su primer programa en
0x40000, así que cualquiera de sus programas cabe en `esp0` (1920 KB); solo cambia cuántas
particiones tenían para actualizarse solas.

A y B tienen una partición `spiffs` de 2,4 a 3,2 MB, que no cabe junto al loader, y su `nvs` en otro
sitio (20 KB en 0x9000, o 48 KB en 0x190000). Lo que cuenta es si el programa las usa, cosa que el
loader lee en la imagen con su huella (el texto `spiffs partition could not be found` de ESP-IDF):

| Imágenes | Programa | En el loader |
|---|---|---|
| ESPectrum 1.0 beta 1 a beta 5.3, 1.0 rc1 y rc1.1 (también las de la placa de Villena) | monta SPIFFS como almacenamiento interno (`/data/boot.cfg`); el `.bin` de 4 MB lo lleva | *particiones antiguas*: no se flashea |
| ESPectrum 1.0 rc2, rc3 y 1.0 | tiene la partición en su tabla pero lee la tarjeta SD; busca `nvs` por su nombre | se flashea en `esp0` como las demás |

Hasta que se lee una imagen de A o B se muestra como *particiones antiguas*. Las versiones de prueba
de ESPectrum que no están en GitHub no están en esta tabla (el loader lee la tabla de cada imagen de
todos modos).

## Menú y modo WiFi
Son un solo programa (`main/` y `main/net/`). W lo reinicia con una marca en la memoria RTC que elige
el modo WiFi, así que el WiFi, el servidor web y HTTPS arrancan con toda la memoria; al salir, o con
cualquier reinicio, vuelve al menú. Solo funciona uno de los dos a la vez.

## Flashear un emulador

```mermaid
sequenceDiagram
  participant M as Menú
  participant C as Tarjeta SD
  participant F as Flash
  M->>F: lee el NVS del emulador cargado
  M->>C: lo guarda (settings/<versión>/nvs.bin, comprobado, con copia anterior)
  C->>M: imagen de la versión nueva (.bin, .upg o dentro de un .zip)
  M->>F: escribe esp0, solo los sectores que cambian, y lo verifica
  C->>M: NVS guardado de esa versión (o vacío)
  M->>F: restaura el NVS y luego los ajustes del loader (vídeo, DB9, Bluetooth, editor NVS)
  M->>F: estado: qué está cargado, y otadata a esp0
  M->>M: reinicio de la CPU, al emulador
```
1. La partición NVS del emulador cargado se guarda en la tarjeta (se vuelve a leer y se compara,
   tamaño y CRC32; la copia anterior se conserva como `nvs.bin.prev`; una copia que no ha cambiado
   no se vuelve a escribir). Si el emulador cambió su propio programa, también se guarda
   (`app.bin`) y se usa en lugar del fichero de la tarjeta hasta que ese fichero cambie.
2. La imagen se lee una vez, de principio a fin (descomprimiéndola por el camino si está en un zip,
   con el código de inflado de la ROM del ESP32), y solo se escriben los sectores de la flash que
   cambian.
3. Se restaura el NVS de la nueva versión, se añaden los
   [opciones que escribe el loader](emulator-settings.md), y el emulador se arranca con un reinicio
   de la CPU, después de parar el coprocesador del PS/2 del loader y soltar sus pines (el emulador
   encuentra el teclado como recién encendido). No con un reinicio de todo el chip, que vuelve a leer
   los pines de arranque: con la tarjeta SD puesta el GPIO12 puede estar en alto, la flash y la PSRAM
   reciben 1,8 V en vez de 3,3 V y la PSRAM no se encuentra (`VDDSDIO is not 3.3V` por el puerto serie).

El botón de reset reinicia todo el chip, así que ahí puede pasar lo mismo. Cuando el loader arranca sin
PSRAM y con la flash a 1,8 V, y la flash es de 3,3 V (un ESP32-PICO-D4, o un id JEDEC con 0x40 de
segundo byte, `c84016`), pone 3,3 V en los registros del RTC y se reinicia: la PSRAM aparece, y los
emuladores que se arrancan después siguen con los 3,3 V (un reinicio de la CPU conserva esos
registros). No se escribe nada en los eFuses, y otras flash se dejan como están. El bootloader del instalador
hace lo mismo antes de arrancar nada, así que un emulador reiniciado con su propio reset (el F12 de
ESPectrum, que reinicia todo el chip) también tiene los 3,3 V; la comprobación del loader cubre las
placas instaladas con un bootloader anterior, que una actualización del loader no cambia.

Un fichero de actualización (`.upg`) es el programa solo, los mismos bytes que su `.bin` desde
0x40000 (comprobado con el `firmware.upg` de cada release de ESPectrum en GitHub): se flashea igual.

Un flasheo pedido desde la página web (`/.loader/boot.request`) lo hace el menú en su siguiente
arranque, con sus preguntas contestadas: se copia la configuración de la última versión cuando no hay;
una configuración dañada o un programa guardado dañado lo paran, y lo dicen la pantalla y el log.

## Actualizaciones del loader

```mermaid
sequenceDiagram
  participant W as Modo WiFi (loader viejo)
  participant C as Tarjeta SD
  participant B as Bootloader
  participant N as Loader nuevo en esp0
  W->>C: update.bin (de la web o de GitHub), comprobado
  W->>C: configuración del emulador cargado, y su nombre (update.restore)
  W->>B: loader nuevo escrito en esp0, reinicio con la marca "actualización"
  B->>N: arranca esp0 (se cuentan los arranques)
  N->>N: paso 2, antes de leer la tarjeta: se copia a la partición loader y lo verifica
  N->>B: reinicio al modo WiFi
  B->>W: el loader nuevo, desde su partición
  W->>C: lee update.restore
  W->>W: vuelve a flashear el emulador apuntado, con su configuración
```
Un programa en marcha no puede escribirse encima, así que un loader nuevo (`/.loader/update.bin`,
guardado por la página web o la descarga de GitHub, o copiado a mano) pasa por la partición del
emulador:

1. El modo WiFi (el menú, en placas sin PSRAM o con un `update.bin` copiado a mano) guarda la
   configuración del emulador cargado, apunta cuál era (`/.loader/update.restore`), escribe el loader
   nuevo en `esp0` y lo arranca desde ahí.
2. El loader nuevo se copia a la partición `loader`, se comprueba y se reinicia. Vuelve al modo WiFi
   si la actualización vino de ahí (marca `/.loader/network.start`), que antes vuelve a grabar el
   emulador apuntado, con su configuración (sin PSRAM lo hace el menú).

Si se va la corriente durante el paso 2, el bootloader ve que `loader` no tiene un programa completo
y arranca la copia de `esp0`, que vuelve a hacer el paso 2. Solo se aceptan imágenes de este proyecto
(`emu-loader-esp32` en su descripción).

Una versión nueva que nunca llega al paso 2 (no arranca en esa placa) no deja un bucle: la versión
anterior cuenta los intentos en `/.loader/update.tries` y, tras dos, borra `update.bin` y lo dice. Un
bootloader instalado desde la 1.0.0 (solo lo escribe una instalación por USB) también vuelve a la
partición `loader` tras tres arranques de `esp0` que no han llegado a instalarla.

## Huellas
El SHA-256 de cada imagen se calcula, con el acelerador SHA del ESP32, mientras el menú espera teclas
(primero la versión seleccionada), se guarda en `/.loader/cache/fingerprints.cache` y se busca en una
lista que lleva el loader, [`tools/firmware.db`](../../tools/firmware.db). Una imagen
recibida por WiFi se calcula enseguida.

| Columna | Significado |
|---|---|
| `sha256`, `emulator`, `version` | el fichero y qué es. Un `.bin` y su `.upg` tienen una línea cada uno |
| `source` | `official`: una copia confirmada (✓ verde). `known`: añadida, sin confirmar (✓ ámbar) |
| `origin` | dónde se publica: `github`, `patreon`, `web` (las webs de los emuladores) o `private` |
| `stage` | cómo la clasifica el loader: `alpha`, `beta`, `prerelease`, `rc` o `release` (vacío: se lee del nombre). El menú lo muestra y el filtro F lo usa, diga lo que diga el nombre del fichero |
| `date` | cuándo se publicó, `yyyymmdd` (vacío si no se sabe): el menú la muestra tras la versión, `(dd-mm-aaaa)` |
| `needs` | qué necesita o tiene la imagen: `psram`, `zxplus` (lee el teclado de la ESPectrum+), `bluetooth`, `btslots`, `btscanboot`, `spiffs`, `db9`, `rstbutton`, unidos con `+`, o `none`. Vacío: sin leer |
| `layout` | `ok`, o `spiffs` si su tabla de particiones tiene una partición SPIFFS. Vacío: sin leer |

`needs` y `layout` los lee de las imágenes `tools/make_db.py needs <carpetas>`, igual que lo hace el
loader. De una imagen que la lista conoce, el loader los toma de la lista: sabe qué necesita la
imagen, y si se puede flashear, sin volver a abrir el fichero (un zip hay que descomprimirlo para
eso). Una imagen que la lista no conoce, o una línea sin esos datos, la lee el loader como se explica
abajo.

Tiene 151 huellas: 91 versiones de ESPectrum, 20 de CPCESP y 3 de MSPX, cada imagen completa con el
`.upg` de su aplicación cuando ESPectrum lo publica (desde la 1.2), y la fecha en que se publicó cada
una. Los ficheros de actualización de los posts de Patreon (`firmware.upg`) se reconocen por su huella,
se llamen como se llamen.

| Imágenes | Origen |
|---|---|
| las releases de ESPectrum y CPCESP en GitHub | `github` |
| ESPectrum 1.5, CPCESP 1.0, MSPX 0.1 alpha | `web` |
| las versiones de prueba y para mecenas de ESPectrum (de la 1.0rc2.pr1 a la 1.4.pr6.12, de la 1.0.4 a la 1.4.14), CPCESP 0.84, 0.90.pr3, pr4, pr8, pr9 y de la 1.0.rc1 a la rc3, MSPX 0.27.683 y 0.27.683.1 | `patreon` |
| las versiones de prueba de ESPectrum 1.5 y las de CPCESP sin post en Patreon (de la 0.85.pr1 a la 0.90.pr2, 0.90.pr5) | `private` |

Las notas de cada una de estas versiones (en inglés): [ESPectrum](../changelogs/espectrum.md),
[CPCESP](../changelogs/cpcesp.md), [MSPX](../changelogs/mspx.md).

`tools/make_db.py add <carpetas>` añade más, como `known`, con el `.upg` de cada `.bin` de ESPectrum
desde la 1.2 y lo que necesita cada una; después `tools/make_db.py` y compilar de nuevo.

### La lista en la tarjeta
La primera línea de la lista dice su formato y su revisión (`# emu-loader-esp32 firmware.db format 1
revision 2026121101`; fecha y número). `make_db.py add` y `needs` suben la revisión cuando cambian la
lista, `make_db.py revision` tras editarla a mano, y el CI falla si la lista cambió y la revisión no. El
loader lleva la de su compilación, y además:

- El instalador web publica la lista de `main` (`firmware.db`) y `firmware.json`, que dice su formato,
  revisión, líneas, tamaño y SHA-256 (`tools/pages_site.py`; Pages se ejecuta cuando cambia la lista,
  sin release del loader).
- Cada búsqueda de versiones del modo WiFi (con `db_update=1`, por defecto) pide primero
  `firmware.json` al instalador web de `update_repo`. Si su revisión es más nueva que la que se usa,
  descarga `firmware.db`, comprueba su tamaño, su SHA-256, su formato y cada línea, y la guarda como
  `/.loader/firmware.db`; después busca las versiones con ella. El paso se llama *Huellas* en la
  pantalla y en la página. Una lista que no sirve deja la anterior, y el log dice por qué.
- La página puede enviar una (*Loader → Actualizar → Lista de versiones conocidas*), comprobada igual.
  Dice la revisión en uso y si es la de la tarjeta.
- El menú y el modo WiFi usan la lista de la tarjeta solo mientras su revisión sea más nueva que la que
  lleva el loader: un loader nuevo trae la suya. Guardan solo sus líneas que la lista interna no tiene o
  tiene de otra forma (pocos KB), así que se conoce una versión publicada después del loader, y también
  una línea corregida (lo que necesita una imagen).

La misma lectura busca en la imagen textos que dicen qué necesita o qué tiene, también guardados:

| Texto en la imagen | Dice |
|---|---|
| `Failed to init external RAM!` | se para sin PSRAM (CPCESP siempre la necesita, como dice su autor, sin el texto: se sabe por el emulador) |
| `MCP23017` | lee el teclado de la ESPectrum+ |
| `Bluepad32` | tiene Bluetooth: se comparten con él los emparejamientos |
| `btGP1MAC` | asigna los mandos a posiciones como ESPectrum 1.5 |
| `spiffs partition could not be found` | monta una partición SPIFFS: *particiones antiguas* ([tablas](#tablas-de-particiones-de-las-imágenes-oficiales)) |
| `Kbd / DB9 adapter` | tiene el adaptador DB9 como segundo dispositivo PS/2 |
| `rst_button` | tiene la opción del botón de reset por hardware |
| `btScanBoot` | solo conecta sus mandos al arrancar con su «Escanear en inicio» activado (ESPectrum 1.5 pr4 a rc5, MSPX): el loader lo activa cuando le pasa un mando |

La tabla de particiones de una imagen (las antiguas con SPIFFS) se lee la primera vez que se muestra
su versión.

## Emparejamientos Bluetooth
El loader los guarda en su propia partición, `ldrnvs`, aparte de la configuración de los emuladores:
BTstack sus claves (espacio `BTstack`), Bluepad32 sus propiedades (`bp32`) y el loader su lista de
dispositivos (`loader`).

ESPectrum 1.5 usa el mismo Bluepad32 (4.2.0) y BTstack (1.6.2), y MSPX 0.1 el mismo código con los
mismas posiciones, así que sus registros son iguales (claves de enlace de 32 bytes, entradas LE de 60
bytes), y la placa tiene una sola dirección Bluetooth, así que la clave de un dispositivo sirve en
los dos lados. Eso es lo que usa el compartir (`main/btshare.cpp`), con cada imagen que tiene
Bluetooth (tabla de arriba); una imagen aún sin leer se trata como antes de buscar los textos:
ESPectrum los recibe, las demás no.

- **Al arrancar uno de esos emuladores**, los registros del espacio `BTstack` de su `nvs` pasan a ser
  los del loader. Donde tiene posiciones (`btGP1MAC`, `btGP2MAC`, `btKbdMAC`, `btMouseMAC`,
  direcciones como `00:1A:2B:3C:4D:5E`), las de joystick se quedan con los mandos por orden de
  emparejamiento (como los numera el loader), la de teclado con un teclado, la de ratón con un ratón
  (con su `Mouse`, u8, activado), y se liberan las de dispositivos que ya no
  están emparejados; los mandos Wii, que se emparejan con PIN y no dejan clave, ocupan su posición
  igualmente. Su Bluetooth (`BTMode`, u8 en su espacio) se enciende si estaba apagado y hay algo
  emparejado. Sus claves de identidad BLE (`SMIR`, `SMER`) se conservan; el loader solo escribe las
  suyas donde no hay.
- **Cuando el loader arranca después de él**, sus registros pasan a ser los del emulador: los 4
  dispositivos más nuevos, con sus claves de identidad BLE, más los dispositivos sin clave: los de sus
  posiciones y los de la lista del loader que tampoco la tenían (uno con clave que ya no está se
  olvidó allí). Solo cuando la versión que hay en la
  flash es la que los recibió (`btshared` en el espacio `loader`); arrancar una imagen sin Bluetooth
  borra esa marca.

Un arranque con Bluetooth que acaba en un fallo (panic, watchdog, brownout) lo deja apagado en el
siguiente, para que un fallo suyo no impida arrancar el menú.

## Memoria
Un solo binario funciona en todas las placas, compilado con soporte de PSRAM (usada cuando la hay,
con el arreglo para los ESP32 anteriores a la revisión 3) y con el controlador Bluetooth.

| Quién | Qué pasa con la memoria |
|---|---|
| Placas con PSRAM | las reservas de 4 KB o más van ahí solas (buffers de TLS, la ventana del zip, los buffers de las transferencias, de BTstack y de Bluepad32), y las de WiFi y lwIP cuando pueden |
| Donde el Bluetooth no arranca (apagado, modo WiFi) | los 56 KB reservados para su controlador y la memoria estática de sus bibliotecas, BTstack y Bluepad32, vuelven al heap |
| El menú, que nunca arranca el WiFi | la memoria estática del código de WiFi (lwIP, el driver de WiFi, mDNS, WPA, el certificado ficticio de TLS, 15 KB) va al heap (`main/linker.lf`, `main/netmem.cpp`) |

RAM estática libre en el menú: unos 38 KB con Bluetooth, 25 KB sin él (`tools/check_sizes.py` lo
dice en cada compilación). El framebuffer de 64 colores ocupa 77 KB (320x240) en los modos VGA y
78 KB (324x240) en los modos CRT: `center_x` / `center_y` mueven el área de imagen de FabGL sobre
los 384x288 puntos de la señal (`patches/fabgl-viewport-position.patch`), no el dibujo dentro de un
buffer más grande.

HTTPS necesita unos 60 KB de RAM interna sin PSRAM (el buffer de entrada de TLS de 16 KB, el
intercambio de claves, una pila de 10 KB), junto al framebuffer. Para dejarlos libres, el modo WiFi
tiene buffers pequeños (4 buffers de envío estáticos, y sin PSRAM una cola de envío de 4, 6 buffers
de recepción dinámicos y sin A-MPDU) y los reserva solo mientras se usan, dibuja los gráficos
directamente desde la flash, mantiene los buffers de TLS toda la conexión (para que una descarga
larga no fragmente la memoria; toda la memoria de TLS es PSRAM donde la hay, y sin ella el buffer de
entrada de 17 KB se guarda de una pieza desde el arranque del modo WiFi), libera los certificados del servidor nada más comprobarlos y solo
compila las funciones de TLS que necesita GitHub; la página web se guarda comprimida.

Medido en una ESPectrum+ en un modo CRT (RAM interna libre; `logMemory()` lo escribe en el log con
la pila libre de cada tarea, y `tools/build_nopsram.sh` compila el loader con el chip de PSRAM no
encontrado, para medir en una placa que la tiene):

| | Con PSRAM | Sin PSRAM |
|---|---|---|
| Modo WiFi, en espera | 103 KB | 51 KB, y 17 KB guardados para TLS |
| Mínimo al buscar versiones (HTTPS) | 78 a 84 KB | 6 a 13 KB |
| Menú, Bluetooth apagado | | 121 KB |
| Menú, Bluetooth encendido | | 47 KB (el controlador tiene 56 KB propios y ocupa 45 KB más al arrancar) |

## API web
Lo que la página le pide a la placa. Los errores responden con JSON, `{"error": "<código>"}`.

**La placa**

| Petición | Uso |
|---|---|
| `GET /api/info` | versión, placa, PSRAM, red (nombre y señal, o la red propia), emulador cargado, capturas, idioma, espacio libre, emuladores |
| `GET /api/settings`, `POST /api/settings?<clave>=<valor>...` | los ajustes que cambia la página; responde con todos |
| `GET /api/nvs[?from=flash\|<id>[&prev=1]]` | la configuración de los emuladores: de dónde se puede leer (la partición NVS de la versión cargada y la copia guardada de cada versión), o los ajustes de una de ellas por espacio y clave (de los blobs, solo el tamaño y el principio de su SHA-256) |
| `GET /api/log`, `POST /api/log` | `/loader.old.log` y `/loader.log`; POST los borra |
| `GET /api/fault`, `POST /api/fault?op=clear` | el último fallo del loader (`/.loader/fault.txt`: versión, los 8 primeros bytes del SHA-256 de su ELF, menú o modo WiFi, motivo del reinicio, las direcciones, cuántos desde que se borró), o `null`; POST lo borra |
| `GET /api/known`, `POST /api/known[?op=builtin]` | la lista de imágenes conocidas en uso (revisión, líneas, si es la de la tarjeta); POST con un `firmware.db` como cuerpo la usa si es buena y más nueva, `op=builtin` vuelve a la lista del loader |
| `GET /api/shots[?name=<fichero>]`, `POST /api/shots?name=<fichero>` | capturas: la lista, una de ellas (BMP); POST la borra |
| `POST /api/system?mtime=<segundos>` | el cuerpo es `loader-<versión>.bin`; la placa se reinicia para instalarlo |

**Imágenes de los emuladores** (rutas relativas a `/.loader/firmwares`)

| Petición | Uso |
|---|---|
| `GET /api/list?emu=<emulador>` | los ficheros de un emulador y las entradas de cada zip, con lo que sabe el menú de cada imagen: `v` versión, `stage`, `check`, `origin`, `upg`, `loaded`, `psram` |
| `GET /api/db` | la lista de huellas, `[sha256, emulador, versión, oficial, origen, stage]`, para que la página reconozca un fichero antes de enviarlo |
| `POST /api/upload?path=<ruta>&mtime=<segundos>&crc=<crc32>[&replace=1]` | el cuerpo es el fichero; se comprueba y se apunta su huella |
| `GET /api/download?path=<ruta>[&entry=<nombre>]` | el fichero, o una entrada de un zip |
| `POST /api/rename?path=<ruta>[&entry=<nombre>]&to=<ruta>` | renombrar o mover un fichero, o renombrar una entrada de un zip |
| `POST /api/delete?path=<ruta>[&entry=<nombre>]` | borrar un fichero, o una entrada de un zip |
| `POST /api/boot?path=<ruta>[&entry=<nombre>]&then=boot\|flash` | flashear una versión en el siguiente arranque del menú, y luego arrancarla (`boot`) o volver al modo WiFi (`flash`); responde con su `id` y su `version` |

**Toda la tarjeta** (rutas desde su raíz; no se cambia nada dentro de `/.loader`: `readonly`)

| Petición | Uso |
|---|---|
| `GET /api/sd?op=list&dir=<carpeta>` | lo que tiene una carpeta (`name`, `dir`, `size`, `time`), primero las carpetas |
| `GET /api/sd?op=get&path=<ruta>` | un fichero |
| `POST /api/sd?op=upload&path=<ruta>&mtime=<segundos>&crc=<crc32>[&replace=1]` | el cuerpo es el fichero, de cualquier tipo |
| `POST /api/sd?op=mkdir\|delete\|rename&path=<ruta>[&to=<ruta>]` | una carpeta nueva; borrar un fichero o una carpeta con todo lo que tiene; renombrar o mover |

**GitHub**

| Petición | Uso |
|---|---|
| `GET /api/github/scan[?start=1\|peek=1]` | busca versiones (`peek`: el último resultado, sin buscar), con sus pasos mientras busca |
| `POST /api/github/get?id=<n>` | se trae la versión `n` de la última búsqueda: guarda una imagen de emulador, o un loader nuevo que se instala tras un reinicio |
| `GET /api/github/test?repo=<propietario/repo>[&asset=<texto>][&save=1]` | prueba de HTTPS, para desarrollo: lista las releases, descarga un fichero comprobando su SHA-256 y responde con tiempos, velocidad y la memoria libre mínima |
