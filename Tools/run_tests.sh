#!/usr/bin/env bash
# Baut den Kern und fuehrt alle Tests parallel aus. Aufruf: Tools/run_tests.sh [--asan] [Textfilter ...]
# --asan: Pruef-Build mit Speicher- und Verhaltenswaechter (dauert einige Minuten). Protokoll: out/tests.log
set -u; cd "$(dirname "$0")/.."; mkdir -p out; B=out/build; X=(); if [ "${1:-}" = --asan ]; then shift; B=out/asan; X=(-DCMAKE_BUILD_TYPE=RelWithDebInfo "-DCMAKE_CXX_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=undefined -O1"); fi
[ -f $B/build.ninja ] || cmake -S Tests -B $B -G Ninja "${X[@]}" > /dev/null || exit 1
cmake --build $B > $B.log 2>&1 || { grep -E "error|FAILED" $B.log | sort -u | head -30; echo "Build fehlgeschlagen"; exit 1; }
$B/aether_tests --parallel "$(nproc)" "$@" > out/tests.log 2>&1; r=$?; grep -E "FEHLER|Zustaende|ERROR|runtime error" out/tests.log; tail -1 out/tests.log; exit $r
