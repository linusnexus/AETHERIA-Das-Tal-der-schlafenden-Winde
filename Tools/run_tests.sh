#!/usr/bin/env bash
# Baut den Kern und fuehrt alle Tests parallel aus. Aufruf: Tools/run_tests.sh [Textfilter ...]
# Die Tests kommen aus dem Programm selbst; fehlt am Ende einer, gilt der Lauf als fehlgeschlagen.
set -u; cd "$(dirname "$0")/.."; mkdir -p out; [ -f out/build/build.ninja ] || cmake -S Tests -B out/build -G Ninja > /dev/null || exit 1
cmake --build out/build > out/build.log 2>&1 || { grep -E "error|FAILED" out/build.log | sort -u | head -30; echo "Build fehlgeschlagen"; exit 1; }
N=(); if [ $# -gt 0 ]; then for f in "$@"; do mapfile -t -O "${#N[@]}" N < <(out/build/aether_tests --liste "$f"); done; else mapfile -t N < <(out/build/aether_tests --liste); fi
mapfile -t N < <(printf '%s\n' "${N[@]}" | sort -un | grep .); [ ${#N[@]} -gt 0 ] || { echo "kein Test passt"; exit 1; }
printf '%s\n' "${N[@]}" | xargs -P "$(nproc)" -I{} sh -c 'timeout 110 out/build/aether_tests --nr {} 2>&1; r=$?; [ $r -le 1 ] || echo "[FEHLER] Test Nr. {} abgebrochen (Code $r)"' | grep -v "^1 Tests, " > out/tests.log
grep -E "FEHLER|Zustaende" out/tests.log; ok=$(grep -c '^\[ok\]' out/tests.log); bad=$(grep -c '^\[FEHLER\]' out/tests.log)
echo "$ok ok, $bad fehlerhaft, ${#N[@]} erwartet"; [ "$bad" = 0 ] && [ "$ok" = "${#N[@]}" ]
