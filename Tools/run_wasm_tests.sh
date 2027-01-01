#!/usr/bin/env bash
# Vollstaendiger Kerntest mit Node. Keine Unreal-Schicht im Browser.
set -eu
cd "$(dirname "$0")/.."
emcmake cmake -S Tests -B out/wasm -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_FLAGS_RELEASE="-O2 -DNDEBUG"
cmake --build out/wasm --target aether_tests -- -k 0
run=(node out/wasm/aether_tests.js --gruppe)
count=$("${run[@]}" anzahl "$@")
[[ $count =~ ^[1-9][0-9]*$ ]] || exit 1
# Jede Testdatei haelt eigene Weltkopien. Zu viele in einem Programm sprengen die 4 GB von WebAssembly.
jede=${GRUPPE:-4}
status=0
for ((begin=0; begin<count; begin+=jede)); do
  end=$((begin+jede))
  if (( end > count )); then end=$count; fi
  echo "Kerntests $((begin+1)) bis $end von $count"
  "${run[@]}" "$begin-$end" "$@" || status=1
done
exit "$status"
