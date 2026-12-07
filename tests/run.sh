#!/usr/bin/env bash
# Builds and runs the PC tests. CXX selects the compiler, e.g. CXX="python -m ziglang c++".
# The inflate code comes from the copy of miniz in ESP-IDF, as in the firmware.
set -euo pipefail
cd "$(dirname "$0")/.."
if [ -z "${CXX:-}" ]; then
  if [ -x .tools/host/bin/python ]; then CXX=".tools/host/bin/python -m ziglang c++"; else CXX=c++; fi
fi
idf=${IDF_PATH:-.tools/esp-idf}
miniz="$idf/components/esptool_py/esptool/flasher_stub"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir "$work/sd"
python3 tests/make_zips.py "$work/zips"
$CXX -x c -w -c "$miniz/miniz.c" -I"$miniz/include" -o "$work/miniz.o"
$CXX -std=gnu++11 -Wall -Werror -Imain -Imain/net -I"$miniz/include" -DSD_ROOT="\"$work/sd\"" -DZIPS="\"$work/zips\"" -DNVS_SAMPLE="\"tests/data/nvs-sample.bin\"" \
  tests/test.cpp main/catalog.cpp main/emulators.cpp main/logos.cpp main/text.cpp main/nvsread.cpp main/nvsedit.cpp main/versions.cpp main/config.cpp main/store.cpp main/menu.cpp main/flashsync.cpp \
  main/video.cpp main/pad.cpp main/hid.cpp main/btshare.cpp main/layout.cpp main/fingerprint.cpp main/sha256.cpp main/binfile.cpp main/net/files.cpp main/net/zipedit.cpp main/net/releases.cpp main/net/offers.cpp main/net/manifest.cpp "$work/miniz.o" -o "$work/test"
"$work/test"
