#!/usr/bin/env bash
# Schreibt Docs/Verzeichnis.md neu aus den Weltdaten.
set -euo pipefail; cd "$(dirname "$0")/.."; cmake --build out/build --target aether_atlas > out/build.log 2>&1 || { tail -20 out/build.log; exit 1; }; out/build/aether_atlas Docs/Verzeichnis.md
