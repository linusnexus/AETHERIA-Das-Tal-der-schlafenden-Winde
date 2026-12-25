#!/usr/bin/env bash
# Baut den Klangrechner (kleines eigenes WebAssembly) nach out/web/spiel/klang. Braucht out/wasm/libaethercore.a nicht: nur die Rezepte selbst.
set -eu
cd "$(dirname "$0")/.."
ziel=${1:-out/web/spiel/klang}
mkdir -p "$ziel" out/wasm-klang
o=out/wasm-klang
em++ -std=c++20 -O3 -Wall -Wextra -Wshadow -Werror -fno-exceptions -fno-rtti -msimd128 -ISource/AetheriaCore/Public -c Source/AetheriaCore/Private/Synth.cpp -o $o/Synth.o
em++ -std=c++20 -O3 -Wall -Wextra -Wshadow -Werror -fno-exceptions -fno-rtti -msimd128 -ISource/AetheriaCore/Public -c Web/klang.cpp -o $o/klang.o
em++ -O3 $o/klang.o $o/Synth.o -o "$ziel/rechner.mjs" -sMODULARIZE=1 -sEXPORT_ES6=1 -sENVIRONMENT=worker,node -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=16777216 -sSTACK_SIZE=1048576 \
  -sEXPORTED_RUNTIME_METHODS=UTF8ToString,ccall,HEAPF32,HEAP16
cp Web/klang/*.js "$ziel/"
ls -l "$ziel" | awk 'NR>1 {print $5, $9}'
