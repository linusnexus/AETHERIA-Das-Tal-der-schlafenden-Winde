#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
node Tests/web/gueltig.mjs # zuerst: laesst sich jede Datei lesen?
node Tests/web/quelle.mjs # Listen des Kerns bleiben lesbar, wenn sein Speicher mitten im Bild waechst
node Tests/web/koerper.mjs # kein schwarzer Umriss, solange die Farbe eines Koerpers noch uebersetzt
emcmake cmake -S Tests -B out/wasm -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="-O3 -msimd128 -DNDEBUG"
cmake --build out/wasm --target aethercore
mkdir -p out/web/spiel out/web/Shaders
em++ -std=c++20 -O3 -msimd128 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -ISource/AetheriaCore/Public \
  Web/spiel.cpp out/wasm/libaethercore.a -o out/web/spiel/kern.mjs \
  -sMODULARIZE=1 -sENVIRONMENT=web,node -sSTACK_SIZE=8388608 -sALLOW_MEMORY_GROWTH=1 -sMEMORY_GROWTH_GEOMETRIC_STEP=0.05 \
  -sEXPORTED_RUNTIME_METHODS=UTF8ToString,ccall,HEAPF32,HEAPU32,HEAPU16,HEAPF64,HEAPU8 -sEXPORTED_FUNCTIONS=_malloc,_free
cp Web/start.js out/web/spiel/ # licht.mjs prueft damit am Ende, ob der Kern sein Licht annimmt
node Web/licht.mjs
bash Web/klang.sh
cp Shaders/Aether{Common,Surface,Post}.ush out/web/Shaders/
cp Tools/Preview/node_modules/three/build/{three.module,three.core}.js Tools/Preview/viewer.js out/web/spiel/
cp Web/spiel.html out/web/spiel/index.html; cp Docs/Bilder/tal.jpg out/web/spiel/
mkdir -p out/web/schrift && cp Content/Fonts/*.ttf Content/Fonts/OFL.txt out/web/schrift/
cp Web/{start,spiel,steuerung,finger,speicher,tafel}.js out/web/spiel/
rm -rf out/web/spiel/bild && cp -R Web/bild out/web/spiel/ # neuer Zeichner samt Messseite (bild/messen.html)
rm -rf out/web/spiel/ui && cp -R Web/ui out/web/spiel/ # Anzeige und Seiten; was da ist, steht in ui/da.js, alles andere zeichnet der Kern
bash Web/karte.sh out/web/spiel/ui # Kartenzeichner: laeuft in einem eigenen Faden (ui/kartenarbeiter.js)
(cd Web/ui && ls ./*.js | sed "s|^./\(.*\)\.js$|'\1'|" | paste -sd, - | sed 's/^/export default [/; s/$/];/') > out/web/spiel/ui/da.js
cp Web/{konto,supabase,dienst}.js out/web/spiel/
