# Teclados, mandos y placas

[README](../../README.es.md) · [Instalación](installation.md) · [Tarjeta SD](sd-card.md) · [Menú](menu.md) · **Mandos** · [Teclados](keyboards.md) · [WiFi y página web](wifi.md) · [Ajustes](loader-ini.md) · [English](../en/controllers.md)

| Qué | Dónde funciona | Necesita |
|---|---|---|
| Teclado PS/2 | menú y modo WiFi | el primer puerto PS/2. En las placas ESPectrum, el conector USB-A: lleva PS/2, no USB, así que admite un teclado PS/2 con adaptador o un teclado USB que también hable PS/2. Los teclados solo USB necesitan un adaptador de USB a PS/2 como el [USB2PS2](#teclados-usb) |
| Teclado ZX Spectrum | menú y modo WiFi | una placa ESPectrum o ESPectrum+ |
| Joysticks DB9 | menú y modo WiFi | un [adaptador DB9](#joysticks-db9) (de DB9 a PS/2): ESPjoy, PowaJoy |
| Mandos y teclado Bluetooth | menú, y los emuladores que tienen Bluetooth (ESPectrum 1.5, MSPX 0.1) | nada: cualquier placa, con o sin PSRAM |

El pie del menú muestra una marca por cada teclado y joystick encontrado, y la marca de Bluetooth.
Cada tipo de teclado tiene la suya: PS/2 (marco cian), la membrana del ZX Spectrum (gris, con el arco
iris) y Bluetooth (marco azul, mientras hay uno conectado).

## Botones de joysticks y mandos
Lo que hace un botón depende de la pantalla: el menú y la pantalla del modo WiFi tienen el suyo, y en
todas las demás (opciones, preguntas, listas, el teclado en pantalla) A es sí y B es volver.

| Joystick DB9 (Mega Drive) | Mando Bluetooth | Menú | Modo WiFi | Otras pantallas |
|---|---|---|---|---|
| direcciones | cruceta o stick izquierdo | flechas | | flechas |
| A (disparo) | A (el botón de abajo) | arrancar | versiones (actualizar) | Enter: elegir, sí |
| B | B (el de la derecha) | modo de vídeo | volver al menú | ESC: volver, no |
| START | START | opciones | | opciones |
| MODE | SELECT | modo WiFi | redes | |
| Y | Y | Bluetooth | | (mando Bluetooth: ESC) |
| Z | X | filtro | | (mando Bluetooth: Enter) |
| C | CAPTURE | captura | captura | captura |

X de un joystick DB9 no hace nada: en un mando de 6 botones está encima de A, y arrancaba emuladores
sin querer. Algunos mandos repiten un botón en otro (la L de un 8BitDo M30 es su Z).

Mientras lo último usado sea un joystick o un mando, los textos de las pantallas nombran sus
botones (A, B, START, MODE; SELECT y X en un mando Bluetooth) en vez de las teclas, el pie del menú
muestra los del menú, y la ayuda (F1) añade una columna con ellos. En el modo WiFi,
el nombre y la contraseña de una red se escriben con ellos en un teclado en pantalla ([WiFi](wifi.md#red)).

## Teclado ZX Spectrum
El teclado integrado de las placas ESPectrum y ESPectrum+. Funciona a la vez que un teclado PS/2 en
su conector USB-A, y las pantallas nombran sus teclas (BREAK, EDIT, EXT):

| Teclas | Hace |
|---|---|
| CAPS SHIFT + 5 6 7 8 | flechas (se repiten mientras se mantienen) |
| ENTER, SPACE | Enter, espacio |
| CAPS SHIFT + SPACE (BREAK) | volver, cancelar |
| CAPS SHIFT + 0 (DELETE) | borrar un carácter; en el menú, borrar la configuración guardada |
| CAPS SHIFT + 1 (EDIT) | ayuda |
| CAPS SHIFT + SYMBOL SHIFT (EXTEND MODE) | mostrar u ocultar una contraseña |
| letras y números, CAPS SHIFT para mayúsculas | lo mismo |
| SYMBOL SHIFT + tecla | el símbolo rojo del 48K (`! @ # $ % & ' ( ) _ < > ; " = + - ^ : ? / * , .`) |

MSPX no lee el teclado ZX Spectrum, ni en las placas ESPectrum ni en las ESPectrum+: usa un teclado
PS/2 o uno Bluetooth compartido con él (el menú avisa si no hay ninguno).

Qué hace cada tecla del PC en cada emulador: [Teclados de los emuladores](keyboards.md).

## Teclados USB
La placa solo entiende PS/2. Un teclado USB que no hable también PS/2 funciona con un adaptador de
USB a PS/2 como el [USB2PS2](https://github.com/destroyer-dcf/usb2ps2) de Destroyer, hecho para
ESPectrum: teclado y ratón USB (la revisión 1.2, también botonera de cassette).

## Joysticks DB9
Los joysticks DB9 (Atari, Mega Drive de 3 o 6 botones) se conectan con un adaptador DB9, que los
convierte en códigos PS/2: dos joysticks a la vez. Sirve cualquier adaptador que mande los códigos
de joystick de ESPectrum (en los emuladores, *Teclado / Adapt. DB9*):

| Adaptador | De | |
|---|---|---|
| [ESPjoy](https://antoniovillena.es/store/product/espjoy/) | placa de Antonio Villena; firmware [DB9_2_Keyboard](https://github.com/dacarsoft/DB9_2_Keyboard) de David Carrión | dos joysticks; su firmware también manda códigos de teclado USB si se conecta a un ordenador |
| [PowaJoy](https://github.com/hash6iron/DB9_2_Keyboard_ESPectrum) | Antonio Tamairón, para montar con un Arduino Pro Mini o Nano; firmware derivado de DB9_2_Keyboard | solo PS/2; añade un botón de reset (F11 en ESPectrum) |

| Placa | Dónde va el adaptador |
|---|---|
| Lilygo TTGO VGA32 y otras placas con dos puertos PS/2 | el segundo puerto (el del ratón); el teclado sigue en el primero. O el primer puerto solo |
| ESPectrum, ESPectrum+ | el puerto PS/2 (conector USB-A); el teclado es el del ZX Spectrum |

El adaptador se detecta al pulsar su primer botón (no responde como un teclado).

Con *Activar el adaptador DB9 en emuladores*, si el loader ha encontrado el adaptador, al arrancar
un emulador también se selecciona allí (su *Segundo disp. PS/2*), si no tenía nada elegido: ESPectrum, CPCESP desde la 1.0.rc2 y MSPX desde la 0.1, que tienen esa opción (el
loader la encuentra en la imagen).

## Bluetooth
Dos mandos (Xbox, DualShock, DualSense, Switch, Wii y Wii U, 8BitDo y los demás que admite
[Bluepad32](https://github.com/ricardoquesada/bluepad32), Bluetooth clásico y BLE) y un teclado.
**B** en el menú, o *Dispositivos Bluetooth* en las opciones, abre su pantalla:

<img src="../images/bluetooth.png" width="480" alt="Pantalla de Bluetooth">

**Para emparejar un dispositivo**: elige *Emparejar un dispositivo nuevo* y pon el mando o el teclado en
modo de emparejamiento. Durante 60 segundos se acepta y se recuerda el primero que aparezca; mientras
tanto puedes volver al menú. El mando muestra su número en las luces y vibra un momento.

| Fila | Enter |
|---|---|
| Bluetooth | encender o apagar; el menú se reinicia para aplicarlo |
| Compartir emparejamientos con emuladores | encender o apagar (más abajo) |
| Emparejar un dispositivo nuevo | empieza o para el emparejamiento |
| cada dispositivo emparejado (hasta 4), con su estado y batería | olvidarlo (pregunta antes) |

- Un dispositivo emparejado se conecta solo al encenderlo. Cualquier otro se ignora fuera del
  emparejamiento.
- Los mandos se numeran por orden de emparejamiento, se enciendan en el orden que se enciendan: el
  primero emparejado es el mando 1 y el segundo el mando 2 (un tercero toma el número que esté libre).
- La marca del pie del menú: gris, Bluetooth encendido; cian con un número, dispositivos
  conectados; ámbar, emparejando.
- Al arrancar un emulador se desconectan los dispositivos, para que el emulador pueda usarlos.

**Compartidos con los emuladores.** ESPectrum 1.5, MSPX 0.1 y cualquier otro emulador con el mismo
software de Bluetooth reciben los dispositivos emparejados en el loader al arrancarlos, y el loader
recoge los emparejados en ellos al volver: se empareja una vez y vale en los dos lados. Un
dispositivo olvidado en un lado se olvida en el otro. Los mandos van a las posiciones de joystick del
emulador por orden de emparejamiento (mando 1 Joystick 1, mando 2 Joystick 2), y su Bluetooth se
enciende si hay algo emparejado, con su *Escanear en inicio* donde lo tiene (ESPectrum 1.5 pr4 a
rc5, MSPX), cuando recibe un mando. Cómo se hace: [Emparejamientos Bluetooth](technical.md#emparejamientos-bluetooth).

**Sin PSRAM** (algunas placas ESPectrum) el Bluetooth funciona igual en el menú, con menos memoria
de sobra: una imagen que está dentro de un `.zip` se flashea tras un reinicio corto del menú, sin
Bluetooth, porque descomprimir necesita la memoria que este ocupó. Que el mando funcione después en
el emulador depende del emulador. Si un arranque con Bluetooth acaba alguna vez en un fallo, el
siguiente lo deja apagado, y lo dice.

## Placas
El loader averigua al arrancar en qué placa está, en este orden, y muestra su nombre en el pie del
menú y en la página web:

| Placa | Cómo se reconoce |
|---|---|
| ESPectrum+ | su chip de teclado (MCP23017) responde en el bus I2C |
| RobGo-RG+ | la tarjeta responde en los pines de Olimex y la placa manda un reloj por GPIO 2 |
| Olimex ESP32-SBC-FabGL | la tarjeta responde en sus pines (MISO en GPIO 35) |
| ESPectrum (Antonio Villena), con o sin PSRAM | hay un teclado ZX Spectrum conectado |
| Lilygo TTGO VGA32 | la tarjeta responde en sus pines (MISO en GPIO 2) |

La RobGo-RG (sin +) no se distingue de las demás. Los valores leídos están en el log (línea `board`).

**Pines.** Primer puerto PS/2: GPIO 33 (reloj) y 32 (datos). Segundo puerto PS/2: GPIO 26 y 27, solo
donde están libres: no en ESPectrum (teclado ZX) ni en ESPectrum+ (MCP23017). `ps2_port2=off` en
`loader.ini` hace que el loader no use el segundo puerto.
