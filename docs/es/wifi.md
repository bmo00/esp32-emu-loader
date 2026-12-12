# Modo WiFi y página web

[README](../../README.es.md) · [Instalación](installation.md) · [Tarjeta SD](sd-card.md) · [Menú](menu.md) · [Mandos](controllers.md) · [Teclados](keyboards.md) · **WiFi y página web** · [Ajustes](loader-ini.md) · [English](../en/wifi.md)

Con W el loader se reinicia en su modo WiFi y sirve una página web para gestionar la tarjeta desde un
móvil o un ordenador: imágenes de los emuladores, juegos, actualizaciones y ajustes, sin sacar la
tarjeta.

<img src="../images/wifi.png" width="480" alt="Pantalla del modo WiFi">

1. Pulsa **W** en el menú. La primera vez, elige tu red y escribe su contraseña ([Red](#red)).
2. Abre **`http://esp32loader.local`** en un navegador de la misma red, o la dirección que muestra
   la pantalla (algunos móviles Android y algunas redes no encuentran el nombre: usa la dirección). O
   escanea con el móvil el código QR de la pantalla: abre la página; con la red propia de la placa,
   se conecta a esa red.
3. **ESC** en la placa vuelve al menú (también F12 y Ctrl+Alt+Supr).

Teclas en la placa: **N** redes, **U** versiones en GitHub, **X** panel de diagnóstico, **Impr Pant** captura de pantalla.

> **Seguridad.** La página no tiene contraseña: cualquiera en la misma red puede cambiar la tarjeta.
> Úsala en tu propia red, o en la red propia de la placa. La contraseña del WiFi se guarda en texto
> plano en `loader.ini`.

## La página
Está en el idioma del loader. Arriba, el estado de la placa: red, placa, emulador cargado y espacio
libre. Si la placa deja de responder (se está reiniciando, o está fuera de alcance), un aviso lo dice
y la página sigue intentándolo.

### Emuladores
<img src="../images/web.png" width="640" alt="Pestaña Emuladores">

Las imágenes de cada emulador, de la más nueva a la más antigua, cada una como la muestra el
[menú](menu.md#qué-dice-la-pantalla): versión, tipo, *cargada*, de dónde viene y su marca de huella.

**Logo**: el de la tarjeta del menú. *Cambiar logo* acepta cualquier imagen (PNG, JPG...): la página
le quita los márgenes transparentes, la ajusta a 92x28 puntos de los 64 colores del menú y la guarda
como `/.loader/logos/<carpeta>.img`. Va antes que el logo de serie, así que también cambia el de
ESPectrum, CPCESP o MSPX; *Quitar logo* vuelve al de serie. El menú lo muestra la próxima vez que
arranca. Sin logo, la tarjeta muestra el nombre del emulador.

**Para añadir imágenes**: *Subir ficheros*, o suéltalas en cualquier parte de la página, en la
carpeta elegida. Antes de enviar un fichero la página lo reconoce:

| El fichero es | Qué pasa |
|---|---|
| una imagen conocida | se envía enseguida, con su versión como nombre |
| una imagen de otro emulador | la página ofrece enviarla a su pestaña |
| desconocido | espera a *Subir igualmente* o *Saltar* |

La placa comprueba cada fichero recibido: que es una imagen y que lo escrito en la tarjeta es
exactamente lo que se envió. Si ya hay un fichero con ese nombre, pregunta antes de reemplazarlo.

**En cada imagen**: *Descargar*, y en **⋯**:

| Acción | Qué hace |
|---|---|
| Arrancar | la placa sale del modo WiFi, flashea la versión si hace falta y la arranca, como Enter en el menú. La página deja de responder; reset y W la traen de vuelta |
| Flashear y seguir en WiFi | la placa la flashea y vuelve al modo WiFi, en un minuto más o menos. La página espera y la marca como cargada |
| Renombrar o mover | otro nombre, u otra carpeta |
| Borrar | pregunta antes. La configuración guardada de esa versión se queda en la tarjeta |

No hace falta estar junto a la placa mientras flashea: si la versión aún no tiene configuración,
recibe la de la última versión del mismo emulador.

**Los ficheros zip** se abren como una lista de las imágenes de dentro, que se pueden descargar,
renombrar, borrar o flashear una a una.

<img src="../images/web-zip.png" width="640" alt="Imágenes dentro de un zip">

### Tarjeta SD
<img src="../images/web-sd.png" width="640" alt="Explorador de la tarjeta SD">

Un explorador de toda la tarjeta, para juegos y programas:

- Haz clic en una carpeta para entrar; la ruta de arriba sirve para volver.
- *Subir ficheros aquí* (o suéltalos en la página) y *Carpeta nueva*.
- En cada fichero o carpeta, *Descargar* y en **⋯** *Renombrar o mover* y *Borrar* (una carpeta se
  borra con todo lo que tiene dentro; pregunta antes). Para mover, escribe una ruta desde la raíz de
  la tarjeta, como `Juegos/Spectrum/juego.tap`.
- Junto a cada fichero, los emuladores que lo leen; *Ficheros que lee cada emulador* abre
  [la tabla completa](sd-card.md#juegos-y-programas).

`/.loader`, donde el loader guarda sus ficheros, se puede ver pero no cambiar desde aquí: sus
imágenes se gestionan en *Emuladores*.

### Novedades
<img src="../images/web-versions.png" width="640" alt="Versiones en GitHub">

*Buscar versiones* pregunta a GitHub por las releases del loader y de los emuladores, y a los
instaladores web de los emuladores por la versión que graban (ESPectrum desde la 1.5 y CPCESP desde
la 1.0 se publican así). Cada una dice si es *nueva*, si está *en la tarjeta*, si está *instalada* o
si es *anterior*, con un enlace a sus notas cuando las tiene. *Descargar* la guarda en la carpeta de su emulador; *Descargar las N nuevas* se las trae
todas. La pestaña muestra cuántas hay nuevas.

- **Si sirve para esta placa**, según la lista de versiones conocidas ([Huellas](technical.md#huellas)):
  en ámbar, *sin probar*, una versión que no está en la lista (normalmente una nueva: algo puede no
  funcionar); en rojo, *no compatible*, una que necesita PSRAM en una placa que no tiene, que no lee
  el teclado de la ESPectrum+ en esa placa, o que tiene las particiones antiguas que este loader no
  puede arrancar. Las dos se pueden descargar igualmente: la página y la placa dicen por qué y
  preguntan antes. *Descargar las N nuevas* las deja fuera.
- Necesita una red con Internet (no la red propia de la placa). Las descargas van a unos 100 KB/s y
  se comprueban con el SHA-256 que da GitHub.
- Solo se encuentran las releases de GitHub y la versión de cada instalador web. Las versiones de
  prueba privadas o de Patreon se suben en *Emuladores*.
- Las versiones de prueba se ofrecen con *Ofrecer versiones de prueba de GitHub*; la búsqueda también
  puede hacerse sola al arrancar el modo WiFi. Las dos cosas están en [Ajustes](loader-ini.md#versiones-nuevas),
  con los repositorios y los instaladores web.

En la placa, **U** muestra la misma lista: Enter descarga una versión y R vuelve a buscar.

<img src="../images/versions.png" width="480" alt="Versiones en GitHub, en la placa">

### Loader
<img src="../images/web-loader.png" width="640" alt="Pestaña Loader">

Cuatro partes:
- **Ajustes**: los [ajustes](loader-ini.md) marcados *web*, que se aplican al volver a arrancar el
  menú.
- **Diagnóstico**: si un fallo reinició el loader, una línea arriba de la página y un recuadro al principio: dónde estaba, listo para copiar en un informe, un enlace para abrir uno en GitHub con él, los ficheros de depuración de esa versión (su ELF, para leer las direcciones) y *Borrar*. Después, el panel de diagnóstico de la pantalla (X), en vivo (cada segundo), y el log en una caja de la página (*Actualizar*, descargarlo o borrarlo; se escribe
  con *Escribir el fichero de log* activado), y las capturas hechas con Impr Pant (un clic
  abre una ampliada encima de la página; ↓ la descarga, ✕ la borra).
- **Explorador NVS**: lo que cada emulador guarda en su partición NVS, la de la versión cargada en
  la placa o la copia guardada de cada versión (y su copia anterior). *Ver* la muestra; *Comparar*
  enseña solo lo que cambia entre dos. Los valores de los blobs, como los emparejamientos Bluetooth,
  no se muestran: solo su tamaño y el principio de su SHA-256.
  También es un editor: los valores se cambian en su sitio (una lista para `true`/`false`, los números
  comprobados según el rango de su tipo), ✕ borra una clave (otra vez para conservarla) y la última
  fila añade una (espacio, clave, tipo de `u8` a `i32` o `str`, valor). *Guardar* escribe todos los
  cambios a la vez; *Revertir* los descarta. En la configuración del emulador cargado se escriben al
  momento, tras una copia de toda la partición (*Deshacer el último cambio* la vuelve a poner). En una
  copia guardada quedan pendientes, en ámbar, y se escriben al cargar esa versión, antes de lo que
  escribe el propio loader (↶ quita uno). Los blobs y las copias anteriores no se cambian.
- **Actualizar**: *Instalar* la versión nueva encontrada en GitHub, o elegir el fichero
  `loader-<versión>.bin` de una release. La placa se reinicia dos veces y vuelve en un minuto más o
  menos; la pantalla y la página muestran los pasos (*paso 1 de 2*, *paso 2 de 2*). No la apagues
  mientras tanto (si se va la corriente, se recupera en el siguiente arranque). El emulador que
  estaba cargado deja su sitio a la actualización: al final se vuelve a grabar, con su
  configuración, y sigue cargado.

<img src="../images/web-nvs.png" width="640" alt="Dos copias de la configuración de ESPectrum comparadas">

<img src="../images/web-phone.png" width="300" alt="La página en un móvil">

## Red
La primera vez, y con **N**, la placa muestra las redes que hay alrededor:

- **Una red**: Enter, y luego su contraseña (Tab la muestra u oculta, F2 cambia la distribución del
  teclado).
  Sin teclado se escribe con un joystick o un mando en el teclado de la pantalla: la cruceta se mueve
  por él, A escribe el carácter (o hace la tecla: `ABC` mayúsculas, `#+=` símbolos, el espacio, `<-`
  borrar, `***` mostrar u ocultar, `OK`), B borra el último (sin nada escrito, vuelve atrás), START
  acepta y MODE muestra u oculta la contraseña. Las flechas de un teclado también se mueven por él.

  <img src="../images/osk.png" width="480" alt="Teclado en pantalla">
- **Otra red (oculta)**: para redes ocultas; también se escribe el nombre.
- **Red propia (punto de acceso)**: para sitios sin WiFi. La placa crea `esp32loader-XXXX`, muestra
  su contraseña, y la página está en `http://192.168.4.1`.

<img src="../images/networks.png" width="480" alt="Lista de redes">

La elección se guarda en `loader.ini`. Solo se ven las redes de 2,4 GHz: el ESP32 no tiene radio de
5 GHz.

## Notas técnicas
- El nombre `esp32loader.local` se anuncia con mDNS; lo encuentran Windows 10 y posteriores, macOS,
  iOS y Linux con Avahi. `hostname` en `loader.ini` lo cambia.
- El menú y el modo WiFi son el mismo programa, reiniciado para que el WiFi tenga toda la memoria:
  ver [Menú y modo WiFi](technical.md#menú-y-modo-wifi) y [Memoria](technical.md#memoria).
- Cómo se instala una actualización del loader:
  [Actualizaciones del loader](technical.md#actualizaciones-del-loader).
- El modo WiFi no toca la configuración del emulador cargado.
- Qué le pide la página a la placa: [API web](technical.md#api-web).
