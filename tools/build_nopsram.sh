#!/usr/bin/env bash
# Builds the loader in build-nopsram/ as it runs on a board without PSRAM: the same code and settings,
# with the PSRAM chip not found (tools/test_nopsram.c). To measure memory on a board that has PSRAM;
# never for a release. Usage: tools/build_nopsram.sh   (after ". .tools/env.sh")
set -euo pipefail
cd "$(dirname "$0")/.."
idf.py -B build-nopsram -D SDKCONFIG=build-nopsram/sdkconfig -D LOADER_TEST_NO_PSRAM=1 build
