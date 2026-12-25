#!/usr/bin/env bash
# Baut das Browserspiel nach out/web/spiel (Werkstattfassung). Web/paket.sh macht daraus das auslieferbare Paket.
#   Web/spiel.sh           Kern, Klang, Welt und Seite; was schon gebaut ist und noch passt, bleibt
#   Web/spiel.sh seite     nur die Quellen aus Web/ neu hinlegen (Augenblicke, kein Uebersetzen)
#   Web/spiel.sh kern      nur WebAssembly und Seite, Welt und Licht bleiben, wie sie sind
set -eu
cd "$(dirname "$0")/.."
was=${1:-alles}; ziel=out/web/spiel; mkdir -p "$ziel"
[ -f out/web/index.html ] || sh Web/bauen.sh > /dev/null
[ "$was" = seite ] && exec node Web/paket.mjs seite

# Schalter gelten fuer Bibliothek und Ausgaenge gleich. Woher die Wahl kommt, steht in Docs/Browser.md, Abschnitt «Schalter»
schalter=${AETHER_WASM_FLAGS:-"-O2 -msimd128"}
[ -n "${EM_COMPILER_WRAPPER:-}" ] || { command -v ccache > /dev/null && export EM_COMPILER_WRAPPER="$(command -v ccache)"; } || true
emcmake cmake -S Tests -B out/wasm -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="$schalter -DNDEBUG" > out/wasm.log 2>&1 || { tail -20 out/wasm.log; exit 1; }
cmake --build out/wasm --target aethercore ${AETHER_JOBS:+--parallel $AETHER_JOBS} >> out/wasm.log 2>&1 || { grep -E "error|FAILED" out/wasm.log | head -30; exit 1; }

gleich=(-std=c++20 $schalter -DNDEBUG -Wall -Wextra -Werror -fno-exceptions -fno-rtti -ISource/AetheriaCore/Public out/wasm/libaethercore.a
  -sMODULARIZE=1 -sENVIRONMENT=web,worker,node -sSTACK_SIZE=8388608 -sALLOW_MEMORY_GROWTH=1 -sMAXIMUM_MEMORY=4GB)
baue() { # ziel quelle schalter ...: nur, wenn Quelle, Bibliothek oder Kopfdateien neuer sind
  local z=$1 q=$2; shift 2
  if [ -s "$z" ] && [ -s "${z%.mjs}.wasm" ] && [ "$(cat "$z.mit" 2> /dev/null)" = "${gleich[*]} $*" ] && [ -z "$(find "$q" out/wasm/libaethercore.a Source/AetheriaCore/Public -newer "$z" -print -quit)" ]; then return; fi
  # Aussen herum die gepruefte Reihenfolge: Quelle vor der Bibliothek
  em++ "$q" "${gleich[@]}" "$@" -o "$z"; echo "${gleich[*]} $*" > "$z.mit"
}
baue "$ziel/kern.mjs" Web/spiel.cpp -sEXPORTED_RUNTIME_METHODS=UTF8ToString,stringToNewUTF8,ccall,HEAPU8,HEAPU32,HEAPF32 -sEXPORTED_FUNCTIONS=_malloc,_free
if [ -f Web/klang.cpp ]; then baue "$ziel/klang.mjs" Web/klang.cpp -sEXPORTED_RUNTIME_METHODS=UTF8ToString,HEAPU8,HEAPF32 -sEXPORTED_FUNCTIONS=_malloc,_free; fi
node Web/paket.mjs seite
[ "$was" = kern ] && exit 0

# Verdeckung gehoert genau zu diesem Kern. Sobald gebackene Weltdateien da sind (Ziel aether_bake), ersetzen sie das
if [ -f Tests/tools/bake.cpp ]; then
  cmake -S Tests -B out/build -G Ninja -DCMAKE_BUILD_TYPE=Release > out/backen.log 2>&1 && cmake --build out/build --target aether_bake ${AETHER_JOBS:+--parallel $AETHER_JOBS} >> out/backen.log 2>&1 || { tail -20 out/backen.log; exit 1; }
  if [ -z "$(find "$ziel/welt" -type f -newer out/build/aether_bake -print -quit 2> /dev/null)" ]; then rm -rf "$ziel/welt"; out/build/aether_bake "$ziel/welt"; fi
else
  node --input-type=module -e '
    import {createHash} from "node:crypto"; import {readFileSync} from "node:fs";
    try { process.exit(JSON.parse(readFileSync("out/web/spiel/licht.json")).kern === createHash("sha256").update(readFileSync("out/web/spiel/kern.wasm")).digest("hex") ? 0 : 1); } catch { process.exit(1); }' || node Web/licht.mjs
fi
