#!/usr/bin/env bash
# Downloads the components the loader is built with, which are not kept in this repository, and
# applies patches/*.patch to them. Used by the workflows and to build by hand; a component already
# there is left as it is (delete its folder to get it again).
#   arduino     Arduino-ESP32 2.0.17 (FabGL needs its headers)
#   fabgl       FabGL 484eeac                                 + patches/fabgl-*.patch
#   bluepad32   Bluepad32 4.2.0, the last one for ESP-IDF 4.4   + patches/bluepad32-*.patch
#   btstack     the BTstack that Bluepad32 4.2.0 brings, with its own patches, laid out as a component
#               the way its port/esp32/integrate_btstack.py does + patches/btstack-*.patch
# Usage: tools/get_components.sh
set -euo pipefail
cd "$(dirname "$0")/.."

ARDUINO_VERSION=2.0.17
FABGL_COMMIT=484eeac
BLUEPAD32_VERSION=4.2.0

# Applies the patches of the project whose names start with $2 to the component $1.
apply_patches() {
  local component=$1 prefix=$2 patch
  for patch in patches/"$prefix"-*.patch; do
    [ -e "$patch" ] || continue
    git apply --directory="components/$component" "$patch"
    echo "  $patch"
  done
}

get_arduino() {
  [ -d components/arduino ] && return
  git clone -q --depth 1 -b "$ARDUINO_VERSION" https://github.com/espressif/arduino-esp32 components/arduino
}

get_fabgl() {
  [ -d components/fabgl ] && return
  git clone -q https://github.com/fdivitto/FabGL components/fabgl
  git -C components/fabgl checkout -q "$FABGL_COMMIT"
  apply_patches fabgl fabgl
}

# Bluepad32 and the BTstack inside it, as two components of ESP-IDF.
get_bluepad32() {
  [ -d components/bluepad32 ] && [ -d components/btstack ] && return
  rm -rf components/bluepad32 components/btstack
  tmp=$(mktemp -d) # global: the trap runs after the function
  trap 'rm -rf "$tmp"' EXIT
  git -c advice.detachedHead=false clone -q --depth 1 -b "$BLUEPAD32_VERSION" \
    https://github.com/ricardoquesada/bluepad32 "$tmp/bp"
  git -C "$tmp/bp" submodule update -q --init --depth 1
  local btstack="$tmp/bp/external/btstack"
  git -C "$btstack" apply "$tmp"/bp/external/patches/*.patch
  cp -r "$btstack/port/esp32/components/btstack" components/btstack
  # the audio codecs are not built, but btstack.h includes their headers
  local folder
  for folder in src 3rd-party/md5 3rd-party/micro-ecc 3rd-party/yxml platform/freertos \
    3rd-party/bluedroid/decoder/include 3rd-party/bluedroid/encoder/include 3rd-party/lc3-google/include; do
    mkdir -p "components/btstack/$(dirname "$folder")"
    cp -r "$btstack/$folder" "components/btstack/$folder"
  done
  mkdir -p components/btstack/platform/embedded
  cp "$btstack/platform/embedded/hal_time_ms.h" components/btstack/platform/embedded/
  cp -r "$tmp/bp/src/components/bluepad32" components/bluepad32
  apply_patches btstack btstack
  apply_patches bluepad32 bluepad32
}

mkdir -p components
get_arduino
get_fabgl
get_bluepad32
echo "components ready"
