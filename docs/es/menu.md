# Menú y modos de vídeo

[README](../../README.es.md) · [Instalación](installation.md) · [Tarjeta SD](sd-card.md) · **Menú** · [Mandos](controllers.md) · [Teclados](keyboards.md) · [WiFi y página web](wifi.md) · [Ajustes](loader-ini.md) · [English](../en/menu.md)

<img src="../images/menu.png" width="480" alt="Menú principal">

Elige un emulador con las flechas izquierda y derecha, una versión con arriba y abajo, y pulsa
Enter. El loader guarda la configuración del emulador que estaba funcionando, flashea el elegido, le
devuelve la configuración que tenía y lo arranca. El botón de reset, o encender la placa, vuelve aquí.

A la izquierda, una tarjeta por cada emulador con al menos una imagen en la tarjeta SD (tres a la vez;
si hay más se desplazan, con flechas bajo la columna), con el sistema y cuántas versiones tiene. A la
derecha, las versiones del elegido en una tabla, siete a la vez, con la elegida a la vista. Sin ninguna
imagen, en el sitio de las tarjetas se indica dónde copiarlas; W sigue abriendo el
[modo WiFi](wifi.md) para subirlas.

<img src="../images/menu-empty.png" width="320" alt="Menú sin imágenes de emuladores">

Cuando ya hay un emulador cargado, arranca solo a los pocos segundos (*Arranque automático*) salvo
que se pulse una tecla; la cuenta atrás se ve arriba a la derecha.

### Vistas y temas
El menú tiene tres vistas (Opciones, Apariencia, *Menú*): la **lista** de arriba, un **carrusel** con
una tarjeta grande cada vez y tres versiones debajo, y tres **tarjetas** una al lado de otra con la
versión en un recuadro debajo. En la tarjeta elegida del carrusel y de las
tarjetas se desplazan, de derecha a izquierda, los ordenadores que emula (ESPectrum: 48K, 128K, +2,
+2A, +3, Pentagon, TK90X, TK95 y ZX81 con su ROM; CPCESP: CPC 464, 664 y 6128; MSPX: MSX1 PAL y NTSC).

<img src="../images/menu-carousel.png" width="320" alt="Vista de carrusel"> <img src="../images/menu-cards.png" width="320" alt="Vista de tarjetas">

Los colores de todas las pantallas siguen el tema (Opciones, Apariencia, *Tema*): Grafito (el de
fábrica), Noche, Grises, Spectrum, Amstrad y MSX.

<img src="../images/themes.png" width="640" alt="Los seis temas">

## Teclas
F1 las muestra también en la placa (EDIT en la membrana ZX; con un mando, Opciones > General > Ayuda),
con los botones de cada tipo de mando y qué significan las marcas del pie y de las versiones (las
flechas recorren sus secciones).

<img src="../images/help.png" width="480" alt="Ayuda, los botones de los mandos">

| Tecla | Acción |
|---|---|
| ← → | emulador |
| ↑ ↓ | versión (Re Pág / Av Pág: saltar 10 versiones; Inicio / Fin: la más nueva o la más antigua) |
| Enter | arrancar la versión |
| número pulsado + letra | arrancar la versión con las [teclas de arranque del emulador](#teclas-de-arranque-de-los-emuladores) |
| Supr | borrar la configuración guardada de la versión (pregunta antes) |
| F | filtrar versiones: mostrar solo un tipo (release, release candidate, prerelease, beta, alpha) |
| V | [modos de vídeo](#modos-de-vídeo) |
| O | [opciones](#opciones) |
| W | [modo WiFi y página web](wifi.md) |
| B | [Bluetooth](controllers.md#bluetooth) |
| C | agradecimientos (demo) |
| X | panel de diagnóstico: memoria interna (libre/bloque mayor, mínimo), PSRAM, carga de cada núcleo y las dos tareas con menos pila libre, en ámbar o rojo cuando van justas; también en el modo WiFi y en la web |
| F1 | ayuda, con estas teclas |
| Impr Pant | captura de pantalla en `/.loader/screenshots/` (en cualquier pantalla; parpadea la esquina superior izquierda) |
| Ctrl+Alt+Supr, F12 | reiniciar el loader |

Los joysticks, los mandos y el teclado ZX Spectrum tienen sus propias teclas: ver
[Mandos](controllers.md).

## Qué dice la pantalla
**Cada versión** de la tabla (y del carrusel) muestra su nombre (en verde si es la cargada), una marca
de dónde se publica (GitHub, Patreon, web, privada), su marca de huella, su tipo (Release, RC, Pre,
Beta, Alpha) y la fecha en que se publicó cuando la lista de huellas la conoce (`11/08/25`). Debajo de
la tabla, la elegida con su posición y su nombre entero, seguido de:

| Texto | Significado |
|---|---|
| `11/31` | posición entre las versiones mostradas; `4/9 (31)` cuando el filtro oculta algunas |
| `(upg)` | un [fichero de actualización](sd-card.md#imágenes-de-los-emuladores), solo la aplicación: su versión es la de su huella |
| `cargada` | la versión que tiene ahora la placa: arranca enseguida, sin flashear |
| `necesita PSRAM`, `particiones antiguas`, `sin teclado ZX` | no puede arrancar, o solo en parte: ver [Qué puede arrancar](sd-card.md#qué-puede-arrancar) |
| dos marcas junto a cada versión | de dónde viene y su huella (más abajo) |

En la vista de tarjetas lo mismo está en el recuadro de la versión, debajo de las tarjetas, en dos líneas.

**El pie**, debajo de una línea: la placa y el modo de vídeo a la izquierda; a la derecha,
los teclados (membrana ZX, PS/2, Bluetooth) y joysticks encontrados con la marca de Bluetooth, y debajo
la versión del loader.

### Huellas y origen
El loader reconoce las imágenes conocidas por su contenido (SHA-256), mientras el menú espera. Una
imagen conocida se muestra con su versión real, se llame como se llame, y con una marca de dónde se
publica:

| Marca | Publicada en |
|---|---|
| rama de git blanca | GitHub |
| P coral | Patreon |
| globo ámbar | las webs de los emuladores |
| sobre verde | privada |

Con la opción *Verificar firmwares*, una segunda marca dice si la imagen es la oficial:

| Marca | Significado |
|---|---|
| ✓ verde | verificada: el mismo fichero que el oficial |
| ✓ ámbar | conocida, sin confirmar todavía |
| ✗ roja | no está en la lista, o es distinta de la versión que dice su nombre (pregunta antes de arrancar) |
| ··· grises | aún sin mirar |

Qué hay en la lista y cómo ampliarla: [Huellas](technical.md#huellas).

## Primer arranque
Con una tarjeta sin `loader.ini`, después del modo de vídeo, el loader pregunta el idioma: las
banderas de los cinco, la elegida en grande y sus textos en ese idioma. Las flechas eligen y Enter
acepta; tras 10 segundos sin pulsar nada se queda el elegido (al principio, español). Se guarda en
`loader.ini` y se cambia después en las opciones o en la web.

<img src="../images/first-language.png" width="480" alt="Idioma del primer arranque">

## Opciones
<img src="../images/options.png" width="480" alt="Pantalla de opciones">

La tecla O las abre: las secciones a la izquierda (General, Apariencia, Vídeo, Emuladores, Bluetooth,
Actualizaciones), las opciones de la que está en uso a la derecha y, debajo, qué hace la elegida.
Arriba y abajo recorren las opciones (al llegar al final pasan a la sección siguiente; Tab o Av Pág
saltan a ella), izquierda, derecha y ESPACIO cambian un valor, y ESC guarda y vuelve. Todas las
opciones, con sus valores, están en [Ajustes](loader-ini.md).

## Modos de vídeo
La imagen se elige de una de estas tres formas:

1. **Sola, la primera vez** (y siempre que `video=auto`): los modos se muestran uno tras otro, unos
   segundos cada uno, primero los más compatibles. Pulsa Enter cuando la veas bien.
2. **V en el menú**: una lista de modos. Se prueba el elegido y solo se queda si se pulsa Enter en
   10 segundos, así que un modo que la pantalla no puede mostrar se deshace solo.
3. **Teclas pulsadas al encender**, cuando no se ve nada: un número y una letra de la tabla. La V
   sola empieza la búsqueda del punto 1.

<img src="../images/video-modes.png" width="480" alt="Lista de modos de vídeo">

| # | Teclas | Modo | Horizontal | Vertical |
|---|---|---|---|---|
| 0 | 1+Q | VGA 384x288 60Hz | 35,4 kHz | 59,1 Hz |
| 1 | 2+Q | VGA 400x300 60Hz | 37,9 kHz | 60,3 Hz |
| 2 | 3+Q | VGA 720x288 60Hz | 35,8 kHz | 60,0 Hz |
| 3 | 1+W | VGA 384x288 50Hz | 31,3 kHz | 50,1 Hz |
| 4 | 2+W | VGA 400x300 50Hz | 31,3 kHz | 50,1 Hz |
| 5 | 3+W | VGA 720x288 50Hz | 31,3 kHz | 50,1 Hz |
| 6 | 1+E | CRT 384x288 50Hz | 15,6 kHz | 50,1 Hz |
| 7 | 2+E | CRT 384x288 50Hz (igual que el 6) | 15,6 kHz | 50,1 Hz |
| 8 | 3+E | CRT 768x288 50Hz | 15,6 kHz | 50,1 Hz |
| 9 | 4+W | VGA 720x576 50Hz | 31,3 kHz | 50,1 Hz |

Son los modos de CPCESP 1.0, con los mismos números, teclas y tiempos. En los modos CRT (televisores
de 15 kHz) la imagen se mueve con *Imagen, posición horizontal (CRT)* y *vertical* en las opciones.
Con *Aplicar el modo de vídeo a los emuladores* el emulador arranca en el mismo modo: ver
[Configuración de los emuladores](emulator-settings.md#qué-escribe-el-loader-antes-de-arrancar).

### Teclas de arranque de los emuladores
Los emuladores leen sus propias teclas pulsadas al encender solo unos milisegundos después de
arrancar: cuando arrancan desde el loader, las teclas que ya estaban pulsadas no se ven. En su lugar,
en el menú, pulsa el número y la letra a la vez (mejor el número primero: la W sola abre el modo
WiFi): la versión seleccionada arranca enseguida y el
loader escribe en su configuración lo que esas teclas significan para ella, como haría el emulador.

| Emulador | Teclas |
|---|---|
| ESPectrum, MSPX | 1 VGA 60 Hz, 2 VGA 50 Hz, 3 CRT 15 kHz; con 1 o 2, Q es 4:3 (320x240) y W 16:9 (360x200) |
| CPCESP | las mismas que el loader (tabla de arriba) |

Mandan sobre *Aplicar el modo de vídeo a los emuladores* solo en ese arranque: el siguiente desde el
menú vuelve a escribir el modo del menú si esa opción está activada. Con un número pulsado, la W
arranca y no abre el modo WiFi. El 0+Z de ESPectrum (borrar su configuración) no se pasa: usa Supr en
el menú.
