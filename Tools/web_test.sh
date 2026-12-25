#!/usr/bin/env bash
# Browserproben: Tools/web_test.sh [Titelteil ...]   Muster und Hilfen in Tests/web/rahmen.mjs, Bilder und Protokolle in out/web_test
#   --liste     nur zeigen, was es gibt      --sichtbar  Browser mit Fenster      --streng  Entfallenes zaehlt als Fehler (CI)
# Proben ohne «baut» laufen direkt gegen die Quellen in Web/. Die uebrigen brauchen Web/spiel.sh, Paketproben dazu Web/paket.sh
set -eu
cd "$(dirname "$0")/.."
exec node Tests/web/lauf.mjs "$@"
