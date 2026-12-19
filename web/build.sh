#!/usr/bin/env bash
# Builds the shared office core to WebAssembly for the browser demo (site/play/core.js, wasm inlined).
# Needs Emscripten (emcc) on PATH.
set -euo pipefail
cd "$(dirname "$0")/.."
out=site/play
mkdir -p "$out" build-web
emcc -O2 -Icore/include -c web/bridge.c -o build-web/bridge.o
funcs=$(sed -n 's/^[a-z].* \**\(ppo_[a-z_0-9]*\)(.*/_\1/p' core/include/pixelpetie/office_c.h | sort -u | paste -sd, -)
em++ -O2 -std=c++17 -Icore/include \
  core/src/office.cpp core/src/office_c.cpp core/src/canvas.cpp core/src/generated/sprite_data.cpp build-web/bridge.o \
  -o "$out/core.js" \
  -sMODULARIZE=1 -sEXPORT_ES6=1 -sSINGLE_FILE=1 -sALLOW_MEMORY_GROWTH=1 -sENVIRONMENT=web \
  -sEXPORTED_FUNCTIONS="_malloc,_free,$funcs" \
  -sEXPORTED_RUNTIME_METHODS=UTF8ToString,stringToUTF8,HEAPU8
echo "built $out/core.js ($(wc -c < "$out/core.js") bytes)"
