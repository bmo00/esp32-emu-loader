#!/usr/bin/env bash
# Builds the thanks demo for the PC and renders some frames into out/preview/demo.png.
# Language: first argument (0 en, 1 es, 2 pt, 3 it, 4 fr), Spanish by default.
set -euo pipefail
cd "$(dirname "$0")/.."
if [ -z "${CXX:-}" ]; then
  if [ -x .tools/host/bin/python ]; then CXX=".tools/host/bin/python -m ziglang c++"; else CXX=c++; fi
fi
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
$CXX -std=gnu++11 -O2 -Imain -Icomponents/fabgl/src tests/demo_preview.cpp main/demo.cpp -o "$work/demo"
times=(2000 6500 12500 16000 26000 28500) # milliseconds of the frames shown
"$work/demo" "$work/frames.rgb" "${1:-1}" "${times[@]}"
node tools/demo_preview.js "$work/frames.rgb" "${times[@]}"
