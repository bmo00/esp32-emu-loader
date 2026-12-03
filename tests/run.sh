#!/usr/bin/env bash
# Builds and runs the PC tests. CXX selects the compiler, e.g. CXX="python -m ziglang c++".
set -euo pipefail
cd "$(dirname "$0")/.."
if [ -z "${CXX:-}" ]; then
  if [ -x .tools/host/bin/python ]; then CXX=".tools/host/bin/python -m ziglang c++"; else CXX=c++; fi
fi
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir "$work/sd"
$CXX -std=gnu++11 -Wall -Werror -Imain -DSD_ROOT="\"$work/sd\"" \
  tests/test.cpp main/catalog.cpp main/config.cpp main/store.cpp main/menu.cpp main/flashsync.cpp main/video.cpp main/fingerprint.cpp -o "$work/test"
"$work/test"
