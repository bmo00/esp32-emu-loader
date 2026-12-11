# Compilar

[README](../../README.es.md) · [Cómo funciona el loader](technical.md) · [English](../en/building.md)

Para quien quiera compilar el loader o cambiarlo.

## Firmware
ESP-IDF 4.4.8 con Arduino-ESP32 2.0.17, FabGL, Bluepad32 4.2.0 y su BTstack como componentes, que
`tools/get_components.sh` descarga y parchea (`patches/`):

    bash tools/get_components.sh
    npm install playwright && npx playwright install chromium
    node tools/make_assets.js
    idf.py build

- `tools/make_assets.js` descarga los logos de ESPectrum y CPCESP (usados con permiso de su autor,
  no se guardan en este repositorio), dibuja el logo del loader, el nombre de MSPX y las banderas, y
  escribe `main/generated/assets.inc`; sin él el firmware compila y el menú muestra texto.
- El modo WiFi está en `main/net/`; su página, `main/net/page.html`, va dentro del programa
  comprimida.
- `sdkconfig.defaults`: un solo binario para todas las placas, con soporte de PSRAM y el controlador
  Bluetooth (ver [Memoria](technical.md#memoria)); los datos del WiFi fuera del NVS y buffers de WiFi
  y TLS pequeños; formateo de newlib-nano, sin textos de log ni nombres de error de IDF y con
  aserciones silenciosas, para que la imagen sea pequeña.
- `main/linker.lf` agrupa la memoria estática del código de WiFi y del host Bluetooth, que el menú
  cede al heap (`main/netmem.cpp`).

### Parches
| Parche | Por qué |
|---|---|
| `fabgl-keyboard-boot-keys.patch` | quita la orden "set scancode set 2" que FabGL manda tras reiniciar el teclado; muchos teclados olvidan después las teclas pulsadas (el FabGL de ESPectrum hace lo mismo) |
| `fabgl-keyboard-joystick.patch` | los códigos de los adaptadores DB9 (de DB9 a PS/2, como el ESPjoy) como teclas de joystick |
| `fabgl-composite-sync.patch` | sincronismo compuesto en los modos CRT como lo da ESPectrum: H xor V en la patilla de HSync, activo a nivel bajo, y la de VSync fija a 1, ajuste `csync` |
| `fabgl-drawing-out-of-iram.patch` | el código de dibujo del controlador de 64 colores fuera de la IRAM, que necesita el controlador Bluetooth |
| `btstack-*.patch`, `bluepad32-*.patch` | solo se compila lo que necesitan los mandos y teclados (sin audio, mesh, consola ni placas de Bluepad32), buffers pequeños reservados al encender el Bluetooth, y las claves en la partición `ldrnvs` en lugar de en los ajustes del emulador |

## Tests y CI
- `tests/run.sh` compila para el PC las partes que no dependen del ESP32 (catálogo, `loader.ini`,
  almacenamiento en la tarjeta, escritura de la flash, huellas, modos de vídeo, lectura de zip,
  nombres de fichero de la página web, mandos, informes de teclado, emparejamientos Bluetooth
  compartidos con los emuladores) y las ejecuta, con la copia de miniz de ESP-IDF para el inflado y
  zips hechos por `tests/make_zips.py`. Usa `c++`, o `CXX="python -m ziglang c++"` tras
  `pip install -r tools/requirements-dev.txt`. `testTextWidths` comprueba que cada texto cabe en su sitio en todos los
  idiomas y con todos los teclados (de `main/layout.h`).
  Después va `tests/test_tools.py`: las herramientas de las que dependen los workflows (notas de la
  release, plan de CI, tabla de tamaños) y que los ficheros generados (`main/firmware_db.inc`,
  `main/loader_ini.inc`) están al día. Cada test muestra su tiempo y la memoria que ha tomado en el
  PC; `TEST_FLAGS` los compila con otras opciones, como los sanitizers.
- Cada push y pull request ejecuta `.github/workflows/ci.yml`, cuyos jobs van a la vez y solo cuando
  el cambio los pide (`tools/ci_plan.py`: la documentación sola no compila nada):

  | Job | Qué hace |
  |---|---|
  | Plan | qué ha cambiado y qué se ejecuta; dice si al fusionar se publica una release, y entonces comprueba la sección de la versión en `CHANGELOG.md` (con fecha, en un pull request a `main`) |
  | Code format | `tools/check_format.sh` |
  | Tests | los tests del PC dos veces (`tests.yml`): con Zig, midiendo la memoria, y con GCC y sus sanitizers de direcciones y de comportamiento indefinido |
  | Web pages | `tools/web_preview.js` en los cinco idiomas y `tools/installer_preview.js`; las capturas quedan como artefacto |
  | Build | el firmware y la compilación de prueba sin PSRAM (`build.yml`), y `tools/check_sizes.py`: binario, RAM estática (también lo que queda en el menú) e IRAM frente a [`tools/size_budget.json`](../../tools/size_budget.json), a los tamaños de `main` y a la última release. Pasarse de un límite hace fallar el job. El ELF y el fichero map se guardan 14 días, para descifrar un fallo de esa compilación |
  | Report | los tamaños y el aviso de release, en un único comentario del pull request |
  | CI | falla si alguno de los otros falló: la comprobación que hay que exigir en las reglas de la rama |

  Cada job escribe su tabla en el resumen de la ejecución. Un push a una rama con un pull request
  abierto lo comprueba solo el pull request.
- Los tamaños estáticos son los mismos con y sin PSRAM (un firmware para las dos). La memoria libre
  de una placa en marcha se mide en ella: `tools/board_test.py memory --host <dirección> --save
  con.json`, y `--baseline` para comparar dos compilaciones o dos placas.
- Los cambios llegan a `main` por pull request. Las versiones de las herramientas que usa CI están
  en `tools/requirements-dev.txt` y `tools/package.json`; Dependabot propone sus actualizaciones, y
  las de las actions, una vez al mes.

## Estilo del código
El formato lo fijan herramientas, con su configuración en la raíz del repositorio, y lo comprueba el
CI (trabajo *Code format*):

| Código | Herramienta | Configuración | Formatear | Comprobar |
|---|---|---|---|---|
| C++ (`main/`, `tests/`) | clang-format 23 | `.clang-format` | `clang-format -i main/*.cpp main/*.h main/net/*.cpp main/net/*.h tests/test.cpp` | `--dry-run --Werror` |
| Python (`tools/`, `tests/`) | ruff | `ruff.toml` | `ruff format tools tests` | `ruff check tools tests` |
| Shell (`tools/*.sh`, `tests/run.sh`) | shfmt, shellcheck | opciones en `tools/check_format.sh` | `shfmt -i 2 -ci -bn -w tests/run.sh tools/*.sh` | `shellcheck tests/run.sh tools/*.sh` |
| JavaScript, HTML y los workflows | prettier 3 | `.prettierrc.json` | `prettier --write web/app.js web/index.html tools/*.js main/net/page.html .github/workflows/*.yml` | `--check` |
| Workflows (`.github/workflows/`) | actionlint | | | `actionlint .github/workflows/*.yml` |

`tools/check_format.sh` hace todas las comprobaciones, igual que el trabajo *Code format*: ejecútalo antes de un push.

Las reglas que no cubren las herramientas:
- **Módulos**: una pareja `.h`/`.cpp` por tarea. El `.h` empieza diciendo qué hace el módulo y
  documenta cada función pública: qué hace, sus argumentos y su resultado. El `.cpp` incluye primero
  su propia cabecera, después la biblioteca de C y C++, los frameworks (ESP-IDF, Arduino, FabGL,
  Bluetooth) y las cabeceras del proyecto (clang-format mantiene este orden). Los módulos marcados
  como *plain C++, tested on the PC* no usan ESP-IDF y forman parte de `tests/run.sh`.
- **Nombres**: tipos en `PascalCase`, funciones y variables en `camelCase`, constantes y valores de
  enumeraciones en `UPPER_CASE`, ficheros en minúsculas.
- **Constantes**: `constexpr` con tipo. `#define` solo para rutas que se forman uniendo textos
  (`LOADER_DIR "/settings"`) y para compilación condicional.
- **Comentarios** en inglés. Encima de una función, tipo o bloque: qué hace y por qué, empezando con
  mayúscula. Al final de una línea: una nota corta en minúsculas. Sin historia de cambios ni código
  comentado.
- **Sin código de compatibilidad** con ficheros o ajustes de versiones del loader que ya nadie usa.
- **Utilidades comunes** en vez de copias: textos en `text.h`, ficheros de la tarjeta en `store.h`.
- **Funciones largas** divididas en pasos con nombre (ver `main.cpp`: arranque, modo de vídeo,
  catálogo, arranque de un emulador, bucle del menú).
- **Python**: cada script empieza con un docstring que dice qué hace y cómo se usa, tiene un `main()`
  llamado bajo `if __name__ == "__main__"`, anotaciones de tipos y un docstring en cada función,
  constantes en `UPPER_CASE` y `pathlib` para los ficheros; solo la biblioteca estándar, salvo
  pyserial y esptool en `board_test.py`. Los que se ejecutan dentro del contenedor de ESP-IDF 4.4
  (`check_sizes.py`, `remove_release.py`, `tests/make_zips.py`) empiezan con
  `from __future__ import annotations`, por su Python 3.8.
- **Workflows**: pasos cortos con nombre; lo que ocupa más de unas líneas es un script de `tools/`
  que también se puede ejecutar a mano (`package_release.sh`, `pages_site.py`, `remove_release.py`).
- **Shell**: `set -euo pipefail`, un comentario al principio con qué hace el script y cómo se usa, y
  una función por tarea.
- **Web**: `main/net/page.html` y `web/` no se compilan ni tienen dependencias, salvo la copia de
  esptool-js en `web/esptool-js/`.

## Instalador web
`web/` es el [instalador web](https://bmo00.github.io/esp32-emu-loader/), una página estática que
flashea la placa desde el navegador por Web Serial con
[esptool-js](https://github.com/espressif/esptool-js) (`web/esptool-js/bundle.js`, su paquete npm
0.7.1, sin cambios). `.github/workflows/pages.yml` la publica en GitHub Pages con el
`loader-full-<versión>.bin` de cada release y su lista, `versions.json` (tamaño y SHA-256, que la
página comprueba): el navegador no puede descargar los ficheros de las releases desde otra web. Se
ejecuta tras cada release, a mano, o cuando cambia `web/` en `main`. `tools/installer_preview.js`
prueba la página en un navegador sin placa.

## Releases
Las hace `.github/workflows/release.yml`:

- **Sola**, cuando un cambio de `version.txt` llega a `main`: el pull request que prepara una
  versión (su número en `version.txt`, su sección en [`CHANGELOG.md`](../../CHANGELOG.md) con la
  fecha) es la release, que se publica al fusionarlo. CI lo dice en el pull request, y falla si
  falta la sección o su fecha, o si la versión ya está publicada.
- **A mano** (Actions -> Release -> Run workflow), desde una rama, una etiqueta o un commit:
  versiones de prueba (`1.2.0-beta1` se publica como prerelease, con la sección de 1.2.0),
  borradores, o rehacer una release con la opción `replace` (`tools/remove_release.py`). La entrada
  opcional `version` da nombre a la ejecución y tiene que coincidir con `version.txt`.

La etiqueta es `v<versión>` y la descripción es la sección del changelog
(`tools/release_notes.py`). Los tests y la compilación van a la vez, sin la caché del compilador;
solo el último job puede escribir en el repositorio, y publica con la CLI de GitHub. Los ficheros
salen de `tools/package_release.sh`, que también se puede ejecutar a mano tras compilar: las
imágenes, `SHA256SUMS` y `debug-<versión>.zip` (el ELF y el fichero map, para descifrar las
direcciones de un fallo en `loader.log`). Después de una release (que no sea borrador) se vuelve a
publicar el instalador web (`tools/pages_site.py`).

## Herramientas
| Herramienta | Uso |
|---|---|
| `tools/check_firmware.py <ficheros o carpetas>` | qué imágenes de emulador (`.bin`, `.upg`, o dentro de `.zip`) caben en la partición del emulador, y su versión y origen en la base de huellas |
| `tools/video_modes.py <ficheros o carpetas>` | muestra la tabla de modos de vídeo, el tamaño y el SHA-256 de cada imagen (`.bin`, o dentro de `.zip`) |
| `tools/make_db.py revision` | sube la revisión de `tools/firmware.db` tras editarla a mano (el CI lo pide) |
| `tools/make_db.py add [--origin github\|patreon\|web\|private] <carpetas>` | añade imágenes a la base de huellas, y el `.upg` de cada `.bin` de ESPectrum desde la 1.2; `tools/make_db.py` regenera `main/firmware_db.inc` |
| `tools/make_ini.py` | genera `main/loader_ini.inc` a partir de `tools/loader.ini.example`: el `loader.ini` que crea el loader es ese fichero (los tests del PC comprueban que coinciden) |
| `tools/nvs_dump.py <origen> [<otro>]` | los ajustes de una partición NVS (un `nvs.bin` que guarda el loader, o una copia completa de la flash), o solo lo que cambia entre dos |
| `tools/make_logo.py <imagen.png> <carpeta> [<tarjeta>]` | hace el logo de un emulador para el menú, como la página web: `<tarjeta>/.loader/logos/<carpeta>.img` |
| `tools/extra_logos.js` | dibuja los logos de [Emuladores extra](extra-emulators.md) que no tienen en `docs/extra-emulators/logos`, y los escribe junto con los publicados en `out/assets` para `preview.js` |
| `tools/preview.js` | dibuja las pantallas en `out/preview` (de ahí salen las imágenes de `docs/images`; `PREVIEW_VERSION=1.0.0` fija la versión mostrada) |
| `tools/web_preview.js [idioma]` | sirve la página web con una API simulada, prueba subidas, renombrados y borrados en un navegador y guarda `out/preview/web-<idioma>.png` |
| `tools/installer_preview.js` | sirve el instalador web con versiones simuladas, lo prueba en un navegador y guarda `out/preview/installer-<idioma>.png` |
| `tools/keyboards.js` | dibuja los teclados de [Teclados de los emuladores](keyboards.md) en `docs/images/keyboard-<emulador>-<idioma>.png` |
| `tools/demo_preview.sh` | dibuja fotogramas de la pantalla de agradecimientos en `out/preview/demo.png` |
| `tools/board_test.py` | pruebas en una placa real: salida del puerto serie con resumen, chip, copia y comprobación de la flash (esptool), la API web (lectura y, con `--write`, una carpeta de prueba en la tarjeta), flasheo desde el modo WiFi, la memoria del modo WiFi en una tabla |
| `tools/check_sizes.py` | tamaños tras compilar, frente a los límites, a los tamaños de `main` (`--baseline`) y a la última release |
| `tools/ci_plan.py` | qué tiene que hacer una ejecución de CI según los ficheros cambiados, y qué pasa con las releases al fusionar |
| `tools/release_notes.py <versión> [--dated]` | muestra la sección de `CHANGELOG.md` de una versión; `--dated` falla si su título no tiene fecha |
| `tools/package_release.sh <versión>` | empaqueta una compilación en los ficheros de una release, en `dist/`: `loader-full`, `loader`, bootloader, `loader.ini.example`, `debug-<versión>.zip`, `SHA256SUMS` |
| `tools/pages_site.py --repo <propietario/repo>` | prepara el sitio del instalador web: `web/`, la imagen completa de cada release y `versions.json` |
| `tools/remove_release.py <etiqueta> [--replace]` | borra una release y su etiqueta antes de volver a publicarla (solo con `--replace` si la release existe) |

Herramientas usadas solo para compilar, probar o hacer las capturas (no van en el firmware):

| Herramienta | Uso | Licencia |
|---|---|---|
| [esptool](https://github.com/espressif/esptool) | unir las imágenes de la release | GPL v2 |
| [Playwright](https://github.com/microsoft/playwright) y Chromium | gráficos, capturas, tests de la página web | Apache 2.0, BSD 3-clause |
| [esptool-js](https://github.com/espressif/esptool-js) (con pako) | el instalador web, en `web/` | Apache 2.0 (pako: MIT y Zlib) |
| GitHub Actions: `actions/configure-pages`, `actions/upload-pages-artifact`, `actions/deploy-pages` | publicar el instalador web | MIT |
| [Zig](https://ziglang.org) (paquete `ziglang`) | compilador de C++ de los tests del PC | MIT |
| GitHub Actions: `actions/checkout`, `actions/setup-node`, `actions/setup-python`, `actions/cache`, `actions/upload-artifact`, `actions/download-artifact` | workflows de CI y de release | MIT |
