#!/usr/bin/env bash
# Baut den Kern, schreibt Welt und Szenen neu und rendert sie. Bricht bei jedem Fehler ab,
# damit nie alte Bilder fuer neue gehalten werden.
#   Tools/preview.sh [-w] ziel.png szene…      -w: Weltdatei ebenfalls neu schreiben
set -euo pipefail
cd "$(dirname "$0")/.."
world=0; if [ "${1:-}" = "-w" ]; then world=1; shift; fi
out=$1; shift
cmake --build out/build -j4 --target aether_dump aether_scene > out/build.log 2>&1 || { grep -E "error" out/build.log | sort -u | head -20; echo "Build fehlgeschlagen"; exit 1; }
stamp=$(mktemp); pids=()
[ $world = 1 ] && { ./out/build/aether_dump out/preview > out/dump.log & pids+=($!); }
bases=(); for s in "$@"; do bases+=("$(echo "$s" | sed -E 's/_[0-9]+$//')"); done
mapfile -t bases < <(printf '%s\n' "${bases[@]}" | sort -u)
half=$(( (${#bases[@]} + 1) / 2 ))
./out/build/aether_scene out/preview "${bases[@]:0:half}" & pids+=($!)
[ ${#bases[@]} -gt $half ] && { ./out/build/aether_scene out/preview "${bases[@]:half}" & pids+=($!); }
for p in "${pids[@]}"; do wait "$p"; done
names=(); for s in "$@"; do names+=("sz_$s"); done
n=${#names[@]}; h=$(( (n + 1) / 2 )); pids=()
( cd Tools/Preview; timeout 110 node shoot.mjs ../../out/shots "${names[@]:0:h}" > ../../out/shoot1.log 2>&1 ) & pids+=($!)
[ $n -gt $h ] && { ( cd Tools/Preview; timeout 110 node shoot.mjs ../../out/shots "${names[@]:h}" > ../../out/shoot2.log 2>&1 ) & pids+=($!); }
for p in "${pids[@]}"; do wait "$p" || { cat out/shoot?.log | tail -20; exit 1; }; done
pics=(); for s in "${names[@]}"; do for f in out/shots/$s.png out/shots/${s}_[0-9].png; do [ -f "$f" ] && [ "$f" -nt "$stamp" ] && pics+=("$f"); done; done
rm -f "$stamp"; [ ${#pics[@]} -gt 0 ] || { echo "keine frischen Bilder"; exit 1; }
python3 Tools/Preview/sheet.py "$out" 2 800 "${pics[@]}"; echo "${#pics[@]} frische Bilder"
