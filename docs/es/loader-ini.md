# Ajustes

[README](../../README.es.md) · [Instalación](installation.md) · [Tarjeta SD](sd-card.md) · [Menú](menu.md) · [Mandos](controllers.md) · [Teclados](keyboards.md) · [WiFi y página web](wifi.md) · **Ajustes** · [English](../en/loader-ini.md)

Todos los ajustes están en `/loader.ini`, en la raíz de la tarjeta. El fichero se crea en el primer
arranque; el loader escribe en él lo que se cambia desde las pantallas, y se puede editar en un
ordenador (los comentarios se conservan).

La columna *Se cambia desde* dice dónde más se puede cambiar cada ajuste: **O** las
[opciones](menu.md#opciones) del menú, **B** la [pantalla de Bluetooth](controllers.md#bluetooth),
**web** la pestaña *Loader* de la [página web](wifi.md#loader), o una tecla. Los demás, solo en el
fichero.

## Arranque
| Ajuste | En `loader.ini` | Valores | Por defecto | Se cambia desde |
|---|---|---|---|---|
| Arranque automático | `autoboot` | segundos antes de arrancar la versión cargada; 0 espera una tecla | 3 | O, web |
| Versión del arranque automático | `default` | `espectrum`, `espectrum/1.4.11`, `cpcesp/CPCESP 0.84.1 alpha`...; vacío: la cargada | vacío | |
| Idioma | `language` | `en`, `es`, `pt`, `it`, `fr`; se pregunta en el [primer arranque](menu.md#primer-arranque) | `en` | O, web |
| Tema | `theme` | los colores de las pantallas: `grafito` (negro y cian), `noche` (azul oscuro y magenta), `grises` (solo grises), `spectrum`, `amstrad`, `msx` | `grafito` | O, web |
| Salvapantallas | `screensaver` | minutos sin tocar una tecla antes de que el logo se mueva sobre fondo negro; 0 nunca | 5 | O, web |
| Versiones mostradas | `filter` | `all`, `release`, `rc`, `prerelease`, `beta`, `alpha` | `all` | F |
| Verificar firmwares | `verify` | 1 muestra la [marca de huella](menu.md#huellas-y-origen) de cada imagen | 1 | O, web |
| Escribir el fichero de log | `log` | 1 escribe `/loader.log` (también el modo WiFi) | 0 | O, web |
| Velocidad de la tarjeta | `sd_khz` | reloj de la tarjeta en kHz, de 400 a 40000 (19000 es lo que usa ESPectrum) | 19000 | |

## Vídeo
| Ajuste | En `loader.ini` | Valores | Por defecto | Se cambia desde |
|---|---|---|---|---|
| [Modo de vídeo](menu.md#modos-de-vídeo) | `video` | `auto`, `vga384_60`, `vga400_60`, `vga720_60`, `vga384_50`, `vga400_50`, `vga720_50`, `crt384`, `crt384_2e`, `crt768`, `vga720x576_50`, o su número | `auto` | V |
| Segundos por modo (búsqueda de vídeo) | `scan_seconds` | de 2 a 10 | 3 | O, web |
| Imagen, posición horizontal / vertical (CRT) | `center_x`, `center_y` | de -16 a 16 | 0 | O |
| Aplicar el modo de vídeo a los emuladores | `video_sync` | 1 arranca el emulador en el modo del menú | 1 | O, web |
| Sincronismo compuesto en los modos CRT | `csync` | 1 pone los dos pulsos de sincronismo en la patilla de HSync (H xor V, activo a nivel bajo) y deja fija a 1 la de VSync en los modos CRT, como ESPectrum, para los cables de euroconector que solo usan HSync o los mezclan con una puerta XNOR; con `video_sync`, ESPectrum desde la 1.5 y CPCESP desde la 1.0 reciben lo mismo (su `csync`) | 0 | O, web |

## Mandos
| Ajuste | En `loader.ini` | Valores | Por defecto | Se cambia desde |
|---|---|---|---|---|
| Activar adaptador DB9 o ratón en emuladores | `joystick_sync` | 1 selecciona el [adaptador DB9](controllers.md#joysticks-db9) o el [ratón PS/2](controllers.md#ratón-ps2) en los emuladores que lo tienen (ESPectrum, CPCESP desde la 1.0.rc2, MSPX desde la 0.1: solo el adaptador) cuando el loader ha encontrado uno, y activa el ratón del emulador | 1 | O, web |
| Desactivar el botón de reset (una vez) | `reset_button_off` | 1: el siguiente emulador que se arranque y tenga [opción de botón de reset por hardware](emulator-settings.md#qué-escribe-el-loader-antes-de-arrancar) lo deja desactivado; luego vuelve solo a 0 | 0 | O, web |
| Indicar la placa a los emuladores | `board_sync` | 1: los emuladores reciben la placa en la que van y su PSRAM, como las averiguan en su primer arranque ([`Board`](emulator-settings.md#qué-escribe-el-loader-antes-de-arrancar)); algunos solo miran mientras muestran su mensaje de inicio y otros la preguntan. 0 se lo deja a ellos, y desactiva `start_msg_off` | 1 | O, web |
| Emuladores sin mensaje de inicio | `start_msg_off` | 1: ESPectrum desde la 1.2, CPCESP y MSPX arrancan sin su mensaje de inicio (logo, enlace a Patreon y una cuenta atrás de unos segundos), como después de verlo una vez ([`StartMsg`](emulator-settings.md#qué-escribe-el-loader-antes-de-arrancar)); solo con `board_sync`; 0 lo deja como esté | 0 | O, web |
| Segundo puerto PS/2 | `ps2_port2` | `auto` lo escucha donde la placa lo tiene libre; `off` lo deja en paz | `auto` | |
| Bluetooth | `bluetooth` | 1 lo enciende en el menú | 1 | B, web |
| Compartir emparejamientos con emuladores | `bluetooth_share` | 1 comparte los dispositivos emparejados con los emuladores que tienen Bluetooth; ESPectrum desde la 1.5 y MSPX 0.1 además los reciben en sus huecos (Joystick 1 y 2, teclado) y con su Bluetooth activado (`BTMode`) si hay algo emparejado. No en placas sin PSRAM, donde todos los emuladores con Bluetooth la necesitan: allí se les apaga el Bluetooth | 1 | B, web |

## WiFi
| Ajuste | En `loader.ini` | Valores | Por defecto | Se cambia desde |
|---|---|---|---|---|
| Red | `wifi_ssid`, `wifi_password` | la red a la que conectarse; el valor es todo lo que hay después de `=` | vacío | N en el modo WiFi |
| Tipo de red | `wifi_mode` | `station` se conecta a `wifi_ssid`; `ap` crea la red propia de la placa | `station` | N en el modo WiFi |
| Contraseña de la red propia | `ap_password` | de 8 a 63 caracteres; si está vacía se inventa una | vacío | |
| Nombre en la red | `hostname` | la página está en `http://<hostname>.local` | `esp32loader` | |
| Distribución del teclado al escribir | `keyboard` | `us`, `uk`, `es`, `it`, `fr`, `de`, `be`, `no`; vacío: según el idioma | vacío | F2 al escribir |

## Versiones nuevas
| Ajuste | En `loader.ini` | Valores | Por defecto | Se cambia desde |
|---|---|---|---|---|
| Buscar una versión nueva del loader al entrar en el modo WiFi | `loader_offer` | 1: al unirse a la red, solo el repositorio del loader (rápido); si hay una más nueva se ofrece en la pantalla (ENTER la instala, ESC la deja) y arriba en la web. Sin red no se busca nada | 1 | O, web |
| Actualizar la lista de versiones conocidas (huellas) con cada búsqueda | `db_update` | 1: cada búsqueda de versiones descarga la lista de imágenes conocidas cuando se publica una más nueva con el instalador web, guardada como `/.loader/firmware.db` ([cómo](technical.md#la-lista-en-la-tarjeta)); 0: solo la lista que lleva el loader | 1 | O, web |
| Buscar también versiones nuevas de los emuladores al entrar en el modo WiFi | `update_check` | 1: se busca todo al arrancar el modo WiFi; 0: solo cuando se pide (U, o *Buscar* en la web) | 0 | O, web |
| Incluir versiones de prueba | `update_channel` | `release`, o `prerelease` para que también se ofrezcan las versiones de prueba, del loader y de los emuladores (todos los repositorios de GitHub) | `release` | O, web |
| Repositorio del loader | `update_repo` | `propietario/repo` en GitHub | `bmo00/emu-loader-esp32` | |
| Repositorios de los emuladores | `repo_espectrum`, `repo_cpcesp`, `repo_mspx` | `propietario/repo`; vacío: ninguno | `EremusOne/ESPectrum`, `EremusOne/CPCESP_alpha`, vacío | |
| Instaladores web de los emuladores | `web_espectrum`, `web_cpcesp`, `web_mspx` | dirección del `manifest.json` del botón *Instalar* de una página web; vacío: ninguno | `https://retroespmachine.com/firmware/espectrum/manifest.json`, `https://retroespmachine.com/firmware/cpcesp/manifest.json`, `https://zxespectrum.speccy.org/flash/mspx01.json` | |

Un instalador web (ESP Web Tools) graba la placa desde el navegador con los ficheros que indica su
manifiesto. El loader lee en él la versión y ofrece su imagen para ESP32 (la imagen completa de la
flash o la aplicación), guardada como `<emulador>.<versión>.bin`. No dan SHA-256: la imagen se
comprueba como las que se suben a mano, y la huella dice si es oficial.

## Emuladores extra
Cualquier otra carpeta de `/.loader/firmwares` ya es una entrada del menú, con el nombre de la
carpeta. Se pueden describir hasta 16 en `loader.ini`, como `extra_emulator1` a
`extra_emulator16`:

    extra_emulator1=<carpeta> | <nombre> | <sistema> | <modelos> | <propietario/repo> | <ficheros> | <instalador web>

| Campo | Qué es |
|---|---|
| `carpeta` | su carpeta en `/.loader/firmwares` (letras, números, `-` y `_`); el único obligatorio |
| `nombre`, `sistema` | se muestran en su tarjeta del menú; el nombre en lugar de un logo |
| `modelos` | los ordenadores que emula, que se desplazan en su tarjeta cuando está elegido |
| `propietario/repo` | el repositorio de GitHub de sus releases, para el [modo WiFi](wifi.md) (sus 5 últimas releases) |
| `ficheros` | los ficheros de cada release que se ofrecen, separados por comas, cada uno `<nombre del fichero>[:<sufijo>]`. Se guardan como `<nombre>.<etiqueta>[.<sufijo>].bin`, y la versión es la etiqueta. Vacío: los `.bin` y `.zip` cuyo nombre empieza por el nombre o la carpeta del emulador, con la versión en el nombre |
| `instalador web` | la dirección del `manifest.json` de su instalador web, como `web_espectrum` |

Por ejemplo, un emulador que publica `firmware.bin` y `firmware_lite.bin` en cada release:

    extra_emulator1=miemu | MiEmu | ZX Spectrum | 48K · 128K | propietario/miemu | firmware.bin, firmware_lite.bin:lite

Los emuladores extra solo se ejecutan: su configuración se [guarda y se restaura](emulator-settings.md)
como la de los demás, pero el loader no escribe nada en ella (modo de vídeo, adaptador DB9, botón de
reset, Bluetooth). Las imágenes que no pueden funcionar en la placa se marcan igual que las demás
(particiones, PSRAM, tamaño).

**Logo.** Sin logo, la tarjeta muestra el nombre. Se puede añadir desde la [página web](wifi.md#emuladores)
(*Cambiar logo*, cualquier imagen) o con `tools/make_logo.py <imagen.png> <carpeta> <tarjeta>`; se guarda
como `/.loader/logos/<carpeta>.img`.

[Emuladores extra](extra-emulators.md) recoge emuladores para estas placas con su línea y un logo.

[`tools/loader.ini.example`](../../tools/loader.ini.example) es el fichero con todas las opciones y un
comentario en cada una (en inglés).
