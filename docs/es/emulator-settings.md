# Configuración de los emuladores

[README](../../README.es.md) · [Tarjeta SD](sd-card.md) · [Menú](menu.md) · [Ajustes](loader-ini.md) · [Cómo funciona el loader](technical.md) · [English](../en/emulator-settings.md)

Cada emulador guarda su propia configuración (modelo, vídeo, joysticks...) en la placa. El loader la
cuida para que cada versión vuelva a encontrar la suya, y puede escribir algunas opciones por ti.

## Guardada para cada versión
- Se **guarda** en la tarjeta antes de flashear otra versión, en
  `/.loader/settings/<emulador>/<versión>/`, y se **restaura** cuando se vuelve a arrancar esa
  versión.
- A **una versión nueva** se le ofrece la configuración de la última versión usada del mismo
  emulador, cuando las dos comparten sus dos primeros números y la última es más antigua (de 1.5.rc5
  a 1.5.rc6, no al revés): un emulador lee la configuración de las versiones anteriores, no la de
  una posterior.
- **Supr** en el menú (*Borrar configuración*) borra la configuración guardada de la versión
  seleccionada.
- Cada copia se vuelve a leer y se comprueba antes de sustituir a la anterior, que se conserva. Si
  una copia está dañada se usa la anterior; si ninguna está bien, el loader pregunta antes de
  arrancar con la configuración vacía.

## Qué escribe el loader antes de arrancar
| Opción | Emuladores | Qué se escribe |
|---|---|---|
| *Aplicar el modo de vídeo a los emuladores* | todos | el modo de vídeo del menú (`videomode`; tabla más abajo) |
| *Aplicar el modo de vídeo a los emuladores*, con el menú en un modo CRT | ESPectrum desde la 1.5, CPCESP desde la 1.0 | `csync` = el *sincronismo compuesto* del menú (`csync` en `loader.ini`), para que den la misma señal |
| `board_sync` (O, web, `loader.ini`) | ESPectrum desde la 1.4.pr6, CPCESP desde la 1.0.rc1, MSPX | lo que averiguan en su primer arranque tras flashearlos: ESPectrum hasta la 1.5.rc5 y MSPX solo con su mensaje de inicio activado (sin él, una ESPectrum arrancaba como una TTGO VGA32 sin PSRAM, con la imagen desincronizada); ESPectrum desde la 1.5.rc6 y CPCESP preguntan la placa. `psram_size` = la PSRAM en KB (ESPectrum desde la 1.4.pr6.11, MSPX), y `Board` = la placa que ha encontrado el loader (0 TTGO VGA32, 1 Olimex, 2 ESPectrum sin PSRAM, 3 con PSRAM, 4 ESPectrum+ si la imagen lee su teclado; en las ESPectrum siempre, en las demás solo si falta o vale 255, así que ya no la preguntan). Con la placa, lo que el emulador pone para ella: `PS2Dev2` 1 en las ESPectrum; en la ESPectrum+ `rst_button` 34 (CPCESP 0), `AudioInGPIO` 36 y `ayConfig` 1 (ESPectrum 1.5, CPCESP). Los que preguntan también los ponen a 0 en las demás placas |
| *Activar adaptador DB9 o ratón en emuladores* | ESPectrum, CPCESP desde la 1.0.rc2, MSPX desde la 0.1 (los que tienen el texto *Kbd / DB9 adapter* en su imagen) | su *Segundo disp. PS/2* (`PS2Dev2`) pasa a *Teclado / Adapt. DB9* (1) o a *Ratón* (2), según el loader haya encontrado un adaptador o un ratón donde lo lee el emulador, si estaba en *Ninguno* o en el otro; los demás valores se respetan. Con un ratón, también el ratón del emulador si estaba desactivado: `Mouse` 1 (Kempston) en ESPectrum desde la 1.4.pr2, `mouse` 1 (AMX) en CPCESP. MSPX no tiene ratón |
| *Desactivar el botón de reset (una vez)* | ESPectrum desde la 1.4.11, CPCESP desde la 1.0.rc1, MSPX (los que tienen la opción `rst_button` en su imagen) | `rst_button` = 0 (sin botón) en el siguiente que se arranque; luego la opción se desactiva sola. Para una placa que se reinicia una y otra vez: un botón puesto en un pin sin nada conectado (GPI34, 36 y 39 no tienen pull-up) se lee como pulsado, y una pulsación larga reinicia el ESP32 |
| `start_msg_off` (web, `loader.ini`) | ESPectrum desde la 1.2, CPCESP, MSPX | `StartMsg` desactivado, como lo guarda el emulador tras mostrar su mensaje de inicio una vez, en el tipo que usa: `false` (de la 1.2 a la 1.5.pr3, en `storage` hasta la 1.4) o 0 (1.5). Si el emulador ya lo escribió, se respeta su tipo y se quitan las otras copias; CPCESP y MSPX, solo entonces |
| *Compartir emparejamientos con emuladores* | los que tienen Bluetooth (ESPectrum 1.5, MSPX 0.1) | los [emparejamientos Bluetooth](technical.md#emparejamientos-bluetooth); en ESPectrum y MSPX también sus posiciones de mando y teclado, y en ESPectrum 1.5 la de ratón (`btMouseMAC`, con `Mouse` 1) |

Las opciones se explican en [Ajustes](loader-ini.md).

## Referencia
### Dónde guarda su configuración cada emulador
La configuración está en la partición NVS de la flash, en un espacio del emulador:

| Emulador | Versiones | Espacio |
|---|---|---|
| ESPectrum | de la 1.1 a la 1.4.x | `storage` |
| ESPectrum | 1.5 | `espectrum` |
| CPCESP | de la 0.84.1 a la 0.90.pr4 | `storage` |
| CPCESP | 0.90.pr5 y posteriores | `cpcesp` |
| MSPX | todas | `espectrum` |

### Modo de vídeo escrito para cada modo del menú
`videomode` es un entero de 8 bits sin signo:

| Modo del menú | CPCESP desde la 1.0.rc2 | CPCESP de la 0.84.1 a la 1.0.rc1 | CPCESP de la 0.90.pr4 a la pr8 | ESPectrum, MSPX |
|---|---|---|---|---|
| 0 VGA 384x288 60Hz | 0 | 0 | 0 | 0 |
| 1 VGA 400x300 60Hz | 1 | 1 | 1 | 0 |
| 2 VGA 720x288 60Hz | 2 | 2 | 0 | 0 |
| 3 VGA 384x288 50Hz | 3 | 3 | 3 | 1 |
| 4 VGA 400x300 50Hz | 4 | 4 | 4 | 1 |
| 5 VGA 720x288 50Hz | 5 | 5 | 3 | 1 |
| 6 CRT 384x288 50Hz | 6 | 6 | sin cambiar | 2 |
| 7 CRT 384x288 50Hz | 7 | 7 | sin cambiar | 2 |
| 8 CRT 768x288 50Hz | 8 | 8 | sin cambiar | 2 |
| 9 VGA 720x576 50Hz | 9 | 5 | 3 | 1 |

En ESPectrum y MSPX significa: 0 VGA a 60 Hz, 1 VGA a la frecuencia de la máquina emulada (50 Hz, o
60 Hz en las máquinas NTSC), 2 CRT a 15 kHz. Su resolución es otra opción suya (`asp169` en
ESPectrum: 320x240 4:3 o 360x200 16:9), que el loader no cambia. CPCESP 0.84 tiene otra tabla de
modos y no se toca. CPCESP de la 0.90.pr4 a la pr8 solo muestra 384x288 y 400x300 en VGA, como
dicen sus notas: los modos anchos pasan a 384x288 y los CRT no se cambian.

### Notas por emulador
- **ESPectrum antes de la 1.4.11** puede arrancar en VGA aunque tenga el modo CRT: al arrancar puede
  encontrar un teclado ZX de membrana que no existe (GPIO 34, 35 y 39 leen en alto, como puede
  dejarlos una entrada de audio; la 1.4.11 los lee varias veces) y leer en él 1+Q, que guarda VGA
  encima del modo CRT. Pulsa 3+Q en el teclado PS/2 varias veces mientras arranca: se impone a eso.
  El menú lo avisa antes de arrancar una de estas versiones en CRT.
- **CPCESP** toma una configuración sin la clave `arch` (el modelo de CPC) como un primer arranque e
  ignora el resto, el modo de vídeo incluido. Por eso, cuando falta `arch`, el loader también la
  escribe: el modelo usado por última vez en cualquier versión de CPCESP, o `6128`. CPCESP 1.0
  también guarda una versión de la configuración en `version` (1000099).
- **ESPectrum 1.5** empieza con la configuración limpia: no se le ofrece la de las versiones 1.4.
- **MSPX** usa la C-BIOS 0.29 de su imagen salvo que haya una BIOS de MSX (BIOS + BASIC, 32 KB) en
  `/.mspx/rom/`: `msx1p.rom` (PAL) o `msx1n.rom` (NTSC) desde la 0.1, con una ROM de extensión
  opcional de 16 KB, `msx1p_extra.rom` o `msx1n_extra.rom`; `msx.rom` en la 0.27.683.

### Teclas pulsadas al encender, en los emuladores
Eligen el modo de vídeo del propio emulador, cuando no da imagen:

| Emulador | Número | Letra |
|---|---|---|
| CPCESP | resolución: 1 384x288, 2 400x300, 3 720/768 de ancho (4+W: 720x576) | Q VGA 60 Hz, W VGA 50 Hz, E CRT |
| ESPectrum | 1 VGA 60 Hz, 2 VGA 50 Hz, 3 CRT | Q 4:3, W 16:9 |
| MSPX | 1 VGA 60 Hz, 2 VGA 50 Hz (60 Hz en NTSC; desde la 0.27.683.1), 3 CRT (desde la 0.1); 320x240 | Q |

ESPectrum y MSPX 0.1 también borran toda su configuración con 0+Z.
