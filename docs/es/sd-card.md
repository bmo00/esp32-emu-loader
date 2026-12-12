# Tarjeta SD

[README](../../README.es.md) · [Instalación](installation.md) · **Tarjeta SD** · [Menú](menu.md) · [Mandos](controllers.md) · [Teclados](keyboards.md) · [WiFi y página web](wifi.md) · [Ajustes](loader-ini.md) · [English](../en/sd-card.md)

La tarjeta guarda las imágenes de los emuladores, la configuración guardada de cada una y tus juegos.
Tiene que estar en FAT32 (una microSD sirve con un adaptador). Sin tarjeta el loader espera y
arranca en cuanto se inserta una.

<img src="../images/sd.png" width="480" alt="Inserta la tarjeta SD">

## Qué poner en ella
Basta una tarjeta vacía (FAT32): en el primer arranque el loader escribe `loader.ini` con todos los
ajustes y crea las carpetas. Las imágenes van en su carpeta, copiadas a mano o descargadas en el modo
WiFi (con la tarjeta sin ninguna, ofrece la última versión de cada emulador):

    /
    |-- loader.ini                  ajustes del loader, se crea en el primer arranque
    |-- (tus juegos y programas, en cualquier carpeta)
    `-- .loader/
        |-- firmwares/
        |   |-- espectrum/          imágenes de ESPectrum
        |   |-- cpcesp/             imágenes de CPCESP
        |   `-- mspx/               imágenes de MSPX
        `-- logos/                  opcional: logos del menú, <carpeta>.img (modo WiFi o tools/make_logo.py)

Todo se puede hacer también sin sacar la tarjeta, desde la [página web](wifi.md) de la placa.

## Imágenes de los emuladores
Cópialas en la carpeta de su emulador, tal como se descargan. Se admiten subcarpetas (por ejemplo
`Releases/` y `Prereleases/`, hasta tres niveles), y cualquier otra carpeta dentro de `firmwares` se
convierte en otra entrada del menú (ver [Emuladores extra](loader-ini.md#emuladores-extra)).

| Fichero | Qué es |
|---|---|
| `.bin` | la imagen de un emulador, tal como la publica su autor |
| `.zip` | una o varias imágenes comprimidas. Cada `.bin` o `.upg` de dentro es una versión; se descomprime mientras se flashea, no se escribe nada en la tarjeta |
| `.upg` | el fichero de actualización de ESPectrum (sus versiones de prueba privadas, y el `firmware.upg` de sus releases en GitHub; CPCESP y MSPX no publican). Lleva el mismo programa que el `.bin` de esa versión, así que el loader lo instala directamente, tenga la versión que tenga antes |

**Nombres.** La versión se lee del nombre, `<emulador><separador><versión>`, con `-`, `_`, `.` o un
espacio como separador y en mayúsculas o minúsculas. Los nombres oficiales funcionan tal cual:

    ESPectrum.1.5.rc2.1.bin    CPCESP 0.84.1 alpha.bin    CPCESP-1.0.bin    MSPX.0.27.683.alpha.bin

Los ficheros de actualización suelen llevar en el nombre el salto de versión que hacen, o ninguna
versión:

| Nombre | Versión mostrada |
|---|---|
| `firmware-1.4pr2-1.4pr3.upg` | 1.4pr3, con *(upg)* |
| `ESPectrum.1.4.15.upg` | 1.4.15 |
| `Patreon/1.5.pr3/firmware.upg` | 1.5.pr3, por su carpeta |

Cuando el loader conoce el fichero (ver [Huellas](menu.md#huellas-y-origen)) muestra su versión
real, diga lo que diga el nombre. Si no conoce un fichero de actualización, pregunta antes de
flashearlo. En un ordenador, `tools/check_firmware.py <ficheros>` dice qué es cada fichero.

**Orden.** Las versiones se ordenan por orden de publicación, de la más nueva a la más antigua, según la
fecha que conoce la lista de huellas; una sin fecha conserva su sitio por versión. Por versión, con el
mismo número: release,
release candidate (`rc`), prerelease (`pr`, `pre`), beta, alpha. Se selecciona la release
más nueva que puede arrancar, salvo que la última que arrancaste fuera otra. Una prerelease de una
release candidate (`1.0rc2.pr3`) es una prerelease y va antes de esa release candidate; un número
detrás es un arreglo suyo (`1.0rc2.pr3.1`).

## Qué puede arrancar
| Límite | Qué pasa |
|---|---|
| El programa de un emulador puede ocupar **1920 KB** | uno más grande no se flashea: *Firmware demasiado grande*, con los dos tamaños. El fichero puede ser mayor: las imágenes oficiales también llevan un bootloader que no se flashea (ESPectrum 1.5.pr4: un fichero de 2042 KB, un programa de 1786 KB) |
| `particiones antiguas` (en rojo, junto a la versión) | ESPectrum 1.0 rc1 y anteriores guardan sus ficheros en una partición SPIFFS que el loader no puede darles ([tablas](technical.md#tablas-de-particiones-de-las-imágenes-oficiales)): no se flashean. 1.0 rc2, rc3 y 1.0 sí arrancan |
| `necesita PSRAM` (en rojo) | la imagen se para sin PSRAM, o es CPCESP (todas sus versiones la necesitan), y la placa no la tiene: no se flashea |
| `sin teclado ZX` (en ámbar) | en una ESPectrum+, la imagen no lee su teclado: arranca, solo con teclado PS/2 |
| `no compatible` (en rojo) | dentro de un zip: una entrada cifrada, una compresión que no es deflate, o un fichero ZIP64 |

## Juegos y programas
Van en cualquier sitio de la tarjeta; cada emulador tiene su propio explorador de ficheros. Lo que
lee cada uno, sacado de los propios emuladores:

| Emulador | Snapshots | Cintas | Discos | Otros |
|---|---|---|---|---|
| ESPectrum 1.4 | `.sna` `.z80` `.sp`, `.p` (ZX81) | `.tap` `.tzx` | `.trd` `.scl` | `.rom`, `.esp` (su propio estado) |
| ESPectrum 1.5 | lo mismo | lo mismo | también `.dsk` | también `.hdf` `.img` (DivIDE, DivMMC; sus ROM en `/.espectrum/rom`), `.zip`, música AY `.pt3` `.psg` `.vgm` `.vgz` (su propio reproductor, que también graba `.vgm`) y trucos `.pok`. En sus versiones de prueba: `.dsk` y `.zip` desde la 1.5.rc4, discos duros desde la rc5, música y trucos desde la rc6 |
| CPCESP hasta la 0.90 | `.sna` | | `.dsk` | |
| CPCESP 1.0 | `.sna` | `.cdt` `.tzx` `.csw` | `.dsk` | `.zip` |
| MSPX | | | | cartuchos `.rom` (MegaROM, SCC); su BIOS de MSX en `/.mspx/rom/` ([qué fichero](emulator-settings.md#notas-por-emulador)) |

El [explorador](wifi.md#tarjeta-sd) de la página web muestra, junto a cada fichero, qué emuladores
lo leen.

## Qué escribe el loader
El loader escribe por su cuenta dentro de `/.loader`. No lo edites; si lo borras, solo se pierde lo
que dice la tabla:

| Ruta | Qué |
|---|---|
| `settings/<emulador>/<versión>/` | la [configuración guardada](emulator-settings.md) de cada versión |
| `cache/` | lo que el loader ha averiguado de cada imagen (huella, qué necesita); se rehace si falta |
| `screenshots/` | las capturas hechas con Impr Pant (`screen-0001.bmp`...) |
| `update.bin` | un loader nuevo esperando a instalarse |
| `update.tries` | cuántas veces se ha intentado: se abandona tras dos |
| `update.restore` | el emulador cargado cuando empezó la actualización, que se vuelve a grabar al acabar |
| `/loader.log` | mensajes, con *Escribir el fichero de log* activado (`/loader.old.log`: los anteriores) |
