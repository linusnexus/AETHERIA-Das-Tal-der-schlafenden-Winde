#!/usr/bin/env bash
# Kern als WebAssembly fuer Tests/web/kern.mjs und rundgang.mjs: baut out/kernprobe/kern.mjs und laesst beide Proben laufen
set -eu
cd "$(dirname "$0")/../.."
emcmake cmake -S Tests -B out/wasm -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="-O3 -msimd128 -DNDEBUG" > /dev/null # wie Web/spiel.sh, sonst baut jeder Wechsel alles neu
cmake --build out/wasm --target aethercore
mkdir -p out/kernprobe
em++ -std=c++20 -O2 -msimd128 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -ISource/AetheriaCore/Public Tests/web/kern.cpp out/wasm/libaethercore.a -o out/kernprobe/kern.mjs \
  -sMODULARIZE=1 -sENVIRONMENT=web,node -sSTACK_SIZE=8388608 -sALLOW_MEMORY_GROWTH=1 -sEXPORTED_RUNTIME_METHODS=UTF8ToString,ccall -sEXPORTED_FUNCTIONS=_malloc,_free
node Tests/web/kern.mjs
node Tests/web/rundgang.mjs
