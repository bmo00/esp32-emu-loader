#!/usr/bin/env bash
# Packs a built loader (idf.py build) into the files of a release, in dist/:
#   loader-full-VERSION.bin  the whole flash for USB: bootloader, partition table, OTA data, loader
#   loader-VERSION.bin       the loader alone, for updates from the WiFi mode (the name it looks for)
#   bootloader.bin
#   loader.ini.example       every setting with its default (the loader.ini the loader creates)
#   debug-VERSION.zip        the ELF and the map file of the build: what turns the addresses of a
#                            fault in loader.log into functions and lines (xtensa-esp32-elf-addr2line
#                            -pfiaC -e emu-loader-esp32.elf ADDRESS...)
#   SHA256SUMS               the SHA-256 of the files above (sha256sum -c SHA256SUMS)
# Usage: tools/package_release.sh VERSION   (with ESP-IDF in the environment)
set -euo pipefail
cd "$(dirname "$0")/.."

version=${1:?usage: tools/package_release.sh VERSION}
esptool="$IDF_PATH/components/esptool_py/esptool/esptool.py"

rm -rf dist
mkdir -p dist

python "$esptool" --chip esp32 merge_bin -o "dist/loader-full-$version.bin" \
  --flash_mode dio --flash_freq 80m --flash_size 4MB \
  0x1000 build/bootloader/bootloader.bin \
  0x8000 build/partition_table/partition-table.bin \
  0x3e000 build/ota_data_initial.bin \
  0x220000 build/emu-loader-esp32.bin
cp build/emu-loader-esp32.bin "dist/loader-$version.bin"
cp build/bootloader/bootloader.bin tools/loader.ini.example dist/
python -c 'import sys, zipfile
with zipfile.ZipFile(sys.argv[1], "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for name in sys.argv[2:]:
        z.write("build/" + name, name)' "dist/debug-$version.zip" emu-loader-esp32.elf emu-loader-esp32.map
(cd dist && sha256sum -- * >../SHA256SUMS && mv ../SHA256SUMS .)

ls -l dist
