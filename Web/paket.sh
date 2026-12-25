#!/usr/bin/env bash
# Schnuert aus out/web das auslieferbare Paket out/paket (vercel.json und public/). Letzte Zeile der Ausgabe ist der Ordner. Schalter: siehe Web/paket.mjs
set -eu
cd "$(dirname "$0")/.."
exec node Web/paket.mjs paket "$@"
