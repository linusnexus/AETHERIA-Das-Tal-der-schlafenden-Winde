#!/usr/bin/env bash
# Oberflaeche ueber der echten Szene: Tools/ui.sh [-n] ziel.png bild…      -n: ohne Szene (schnell)
set -euo pipefail; cd "$(dirname "$0")/.."; scene=1; opt=(); while [[ "${1:-}" == -* ]]; do [ "$1" = "-n" ] && scene=0; opt+=("$1"); shift; done; out=$1; shift
cmake --build out/build -j4 --target aether_ui > out/build.log 2>&1 || { grep -E "error" out/build.log | sort -u | head -20; echo "Build fehlgeschlagen"; exit 1; }
[ $scene = 1 ] && [ out/build/libaethercore.a -nt out/dump.log ] && cmake --build out/build -j4 --target aether_dump > out/build.log 2>&1 && out/build/aether_dump out/preview > out/dump.log
stamp=$(mktemp); rm -f out/preview/ui_*.json; n=$#; h=$(( (n + 1) / 2 )); pids=(); out/build/aether_ui out/preview "${opt[@]}" "${@:1:h}" & pids+=($!); [ "$n" -gt "$h" ] && { out/build/aether_ui out/preview "${opt[@]}" "${@:h+1}" & pids+=($!); }; for p in "${pids[@]}"; do wait "$p"; done
if [ $scene = 1 ]; then names=(); for f in out/preview/ui_*.json; do b=$(basename "$f" .json); names+=("sz_$b"); done; n=${#names[@]}; h=$(( (n + 1) / 2 )); pids=(); for part in "${names[*]:0:h}" "${names[*]:h}"; do [ -n "$part" ] && { ( cd Tools/Preview; timeout 115 node shoot.mjs ../../out/shots $part > ../../out/shoot_$RANDOM.log 2>&1 ) & pids+=($!); }; done; for p in "${pids[@]}"; do wait "$p" || { echo "Szenenbild fehlgeschlagen"; exit 1; }; done; fi
( cd Tools/Preview; node ui.mjs ../../out/shots "$@" ); pics=(); for s in "$@"; do for f in out/shots/ui_${s}_[0-9].png; do [ -f "$f" ] && [ "$f" -nt "$stamp" ] && pics+=("$f"); done; done; rm -f "$stamp"; [ ${#pics[@]} -gt 0 ] || { echo "keine frischen Bilder"; exit 1; }
python3 Tools/Preview/sheet.py "$out" 2 960 "${pics[@]}"; echo "${#pics[@]} frische Bilder"
