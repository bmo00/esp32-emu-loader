#!/usr/bin/env bash
# Builds and runs the PC tests, then the tests of the tools (tests/test_tools.py).
#   CXX          the compiler, e.g. CXX="python -m ziglang c++"
#   MINIZ_DIR    the copy of miniz in ESP-IDF (the inflate code of the firmware), when ESP-IDF is not
#                there: the folder flasher_stub of its esptool
#   TEST_FLAGS   more compiler options, e.g. "-fsanitize=address,undefined"; the heap each test takes
#                is then not measured (the sanitizers have their own malloc)
#   TEST_REPORT  file the table of the tests is added to, as Markdown
set -euo pipefail
cd "$(dirname "$0")/.."
if [ -z "${CXX:-}" ]; then
  if [ -x .tools/host/bin/python ]; then CXX=".tools/host/bin/python -m ziglang c++"; else CXX=c++; fi
fi
idf=${IDF_PATH:-.tools/esp-idf}
miniz=${MINIZ_DIR:-$idf/components/esptool_py/esptool/flasher_stub}
flags=${TEST_FLAGS:-}
if [ -z "$flags" ]; then
  flags="-DTEST_MEMORY -Wl,--wrap=malloc -Wl,--wrap=calloc -Wl,--wrap=realloc -Wl,--wrap=free"
fi
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir "$work/sd"
python3 tests/make_zips.py "$work/zips"
# shellcheck disable=SC2086
$CXX -x c -w -c "$miniz/miniz.c" -I"$miniz/include" -o "$work/miniz.o"
# shellcheck disable=SC2086  # the compiler and its options are lists of words
$CXX -std=gnu++11 -Wall -Werror $flags -Imain -Imain/net -I"$miniz/include" -DSD_ROOT="\"$work/sd\"" -DZIPS="\"$work/zips\"" -DNVS_SAMPLE="\"tests/data/nvs-sample.bin\"" \
  tests/test.cpp main/catalog.cpp main/emulators.cpp main/logos.cpp main/text.cpp main/nvsread.cpp main/nvsedit.cpp main/versions.cpp main/config.cpp main/store.cpp main/menu.cpp main/flashsync.cpp \
  main/video.cpp main/pad.cpp main/hid.cpp main/btshare.cpp main/layout.cpp main/fingerprint.cpp main/sha256.cpp main/binfile.cpp main/net/files.cpp main/net/zipedit.cpp main/net/releases.cpp main/net/offers.cpp main/net/manifest.cpp main/net/osk.cpp main/faultlog.cpp main/themes.cpp "$work/miniz.o" -o "$work/test"
"$work/test"
python3 -m unittest -q tests/test_tools.py
