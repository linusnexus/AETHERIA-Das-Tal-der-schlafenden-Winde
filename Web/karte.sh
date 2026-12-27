#!/usr/bin/env bash
# Baut den Kartenzeichner (kleines eigenes WebAssembly) nach out/web/spiel/ui. Karte.sh [ziel] [kernbibliothek]: vorher muss die Bibliothek fuer den Browser stehen, Web/spiel.sh sorgt dafuer.
set -eu
cd "$(dirname "$0")/.."
ziel=${1:-out/web/spiel/ui}; kern=${2:-out/wasm/libaethercore.a}; o=out/wasm-karte; mkdir -p "$ziel" "$o"
for f in Source/AetheriaCore/Private/MapPaint.cpp Web/karte.cpp; do
  em++ -std=c++20 -O3 -msimd128 -Wall -Wextra -Wshadow -Werror -Wno-misleading-indentation -fno-exceptions -fno-rtti -ISource/AetheriaCore/Public -c "$f" -o "$o/$(basename "$f" .cpp).o"
done
em++ -O3 "$o/MapPaint.o" "$o/karte.o" "$kern" -o "$ziel/karte.mjs" -sMODULARIZE=1 -sEXPORT_ES6=1 -sENVIRONMENT=worker -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=33554432 -sSTACK_SIZE=1048576 -sEXPORTED_RUNTIME_METHODS=HEAPU8,HEAPF32
ls -l "$ziel"/karte.mjs "$ziel"/karte.wasm | awk '{print $5, $9}'
