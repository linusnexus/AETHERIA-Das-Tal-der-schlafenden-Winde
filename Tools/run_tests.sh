#!/usr/bin/env bash
# Baut den Kern und die Unreal-Schicht (gegen den Nachbau) und fuehrt alle Tests parallel aus. Aufruf: Tools/run_tests.sh [--asan] [--teil I/N] [Textfilter ...]
# --asan: Pruef-Build mit Speicher- und Verhaltenswaechter (dauert einige Minuten). Protokoll: out/tests.log
# Im Pruef-Build sind zwei Warnungen aus: GCC 13 meldet sie zusammen mit dem Speicherwaechter falsch (Zuweisung einer Liste mit einem Eintrag). Der gewoehnliche Bau prueft sie weiter.
# Der Kern entsteht ohne RTTI, die Tests mit: die vptr-Pruefung des Waechters meldet dann jedes Objekt als fremd und bleibt darum aus
set -u; cd "$(dirname "$0")/.."; mkdir -p out; B=out/build; X=(); if [ "${1:-}" = --asan ]; then shift; B=out/asan; X=(-DCMAKE_BUILD_TYPE=RelWithDebInfo "-DCMAKE_CXX_FLAGS=-fsanitize=address,undefined -fno-sanitize=vptr -fno-sanitize-recover=undefined -O1 -Wno-array-bounds -Wno-stringop-overflow -Wno-stringop-overread"); fi
T=(); if [ "${1:-}" = --teil ]; then T=(--teil "$2"); shift 2; fi # nur ein Teil der Kerntests, die Unreal-Schicht laeuft mit Teil 1
[ -f $B/build.ninja ] || cmake -S Tests -B $B -G Ninja "${X[@]}" > /dev/null || exit 1
# Wer waehrend des Bauens eine Datei speichert, bekaeme sonst Objekte mit verschiedenen Klassengroessen: geaenderte Dateien neu stempeln und nochmals bauen
for _ in 1 2 3; do
	touch $B.start; cmake --build $B -- -k 0 > $B.log 2>&1 || { grep -E "error|FAILED" $B.log | sort -u | head -30; echo "Build fehlgeschlagen"; exit 1; }
	N=$(find Source Tests -newer $B.start -type f); [ -z "$N" ] && break; echo "Waehrend des Bauens geaendert, baue nach: $(echo $N | cut -c1-160)"; echo "$N" | xargs -d '\n' touch
done
r=0; : > out/tests.log
run() { local n=$1; shift; "$@" > "out/$n.log" 2>&1; local e=$?; { echo "== $n"; cat "out/$n.log"; } >> out/tests.log; grep -E "FEHLER|Zustaende|ERROR|runtime error" "out/$n.log"; echo "$n: $(tail -1 "out/$n.log")"; return $e; }
W=0; if [ $# -gt 0 ]; then W=1; fi # mit Filter darf ein Teil leer ausgehen
run kern $B/aether_tests "${T[@]}" --parallel "$(nproc)" "$@" || [ $W = 1 ] && grep -q "0 fehlerhaft" out/kern.log || r=1
[ ${#T[@]} -gt 0 ] && [ "${T[1]%%/*}" != 1 ] && exit $r
# Der Bildzeittest braucht freie CPU-Zeit. Auf kleinen Cloud-Rechnern getrennt planen.
layer_jobs=${AETHER_LAYER_JOBS:-$(nproc)}
if ! [[ $layer_jobs =~ ^[1-9][0-9]*$ ]]; then echo "AETHER_LAYER_JOBS muss eine positive Zahl sein" >&2; exit 2; fi
[ -x $B/aether_unreal_tests ] && { run unreal_schicht $B/aether_unreal_tests --parallel "$layer_jobs" "$@" || [ $W = 1 ] && grep -q "0 fehlerhaft" out/unreal_schicht.log || r=1; }
[ $W = 1 ] || run unreal_material python3 Tests/unreal/materials_test.py || r=1
# Klang im Browser, sobald das Spiel gebaut ist (Web/spiel.sh). Ohne Browser oder Bau steht hier nur, dass er ungeprueft blieb
[ $W = 1 ] || [ $B = out/asan ] || { Tools/run_web_tests.sh $B; e=$?; [ $e = 0 ] || [ $e = 3 ] || r=1; }
exit $r
