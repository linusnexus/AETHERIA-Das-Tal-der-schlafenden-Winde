#!/usr/bin/env bash
# Klang im Browser pruefen: fuenf Szenen gegen den Mischer, erster Besuch, Pultwechsel, Stoerungen, dann das gebaute Spiel. Rund fuenf Minuten.
# Braucht einmal npm ci in Tools/Preview und das gebaute Spiel (Web/spiel.sh). Aufruf: Tools/run_web_tests.sh [Ordner mit aether_sound]. Fehlt etwas, sagt es das und endet mit 3.
set -u; cd "$(dirname "$0")/.."; B=${1:-out/build}; r=0; mkdir -p out/klang
fehlt() { echo "Klang im Browser NICHT geprueft: $1"; exit 3; }
(cd Tools/Preview && node -e "const fs=require('fs');if(!fs.existsSync(require('playwright').chromium.executablePath()))process.exit(1)") 2> /dev/null || fehlt "npm ci in Tools/Preview fehlt, oder Chromium"
[ -x "$B/aether_sound" ] || fehlt "$B/aether_sound ist nicht gebaut"
[ -s out/web/spiel/kern.wasm ] && [ -s out/web/spiel/klang/rechner.wasm ] || fehlt "zuerst Web/spiel.sh"
neu=$(find Source/AetheriaCore Web/klang.cpp Web/klang_aus.h Web/spiel.cpp Web/spiel.js -newer out/web/spiel/kern.wasm -type f | head -3)
[ -z "$neu" ] || fehlt "Web/spiel.sh ist aelter als $(echo $neu)"
cp Web/klang/*.js out/web/spiel/klang/
"$B/aether_sound" out/klang szenen > out/klang/szenen.log || exit 1
for t in gueltig namen stilnamen haut stoffe; do node Tests/web/$t.mjs > out/$t.log 2>&1 || r=1; grep -A2 "FEHLER" out/$t.log; echo "$t: $(tail -1 out/$t.log)"; done # Shader ohne Browser
for t in klang_vorrat klang klang_spiel; do node Tests/$t.mjs > out/$t.log 2>&1 || r=1; grep -E "FEHLER|Error" out/$t.log; echo "$t: $(tail -1 out/$t.log)"; done
exit $r
