#!/usr/bin/env bash
# Baut den Kern und fuehrt die Testgruppen parallel aus. Aufruf: Tools/run_tests.sh [Filter ...]
set -u; cd "$(dirname "$0")/.."; [ -d out/build ] || cmake -S Tests -B out/build -G Ninja >/dev/null
cmake --build out/build 2>&1 | grep -E "error|warning: |FAILED" | head -30; [ "${PIPESTATUS[0]}" = 0 ] || exit 1
G=("$@"); [ ${#G[@]} -gt 0 ] || G=(Netz Verzeichnis Begeh Sprung Windtritt Bildrate Balkon Dachluke Wasserfall Gipfel Turm Bergsee Aufwind Weltrand Robust Quest Wasserkette Schuetz Drachenquest Produktion Bewohner Regen Tueren Bauen Wurzelruf Frost Kombi Lichtfaden Steinhub Glut Koop)
[ $# -gt 0 ] || while read -r extra; do G+=("$extra"); done < <(cat Tests/groups.txt 2>/dev/null)
printf '%s\n' "${G[@]}" | xargs -P "$(nproc)" -I{} sh -c 'timeout 110 out/build/aether_tests "{}" 2>&1 || echo "[FEHLER] Gruppe {} (Abbruch oder Fehler)"' | grep -v " Tests, " | sort -u > out/tests.log
grep -E "FEHLER|Zustaende" out/tests.log; printf '%s ok, %s fehlerhaft\n' "$(grep -c '^\[ok\]' out/tests.log)" "$(grep -c '^\[FEHLER\]' out/tests.log)"; ! grep -q FEHLER out/tests.log
