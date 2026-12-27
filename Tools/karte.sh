#!/usr/bin/env bash
# Bild der Landkarte ohne Browser: Tools/karte.sh ziel.png <blatt 0 Land 1 Himmel 2 Tiefe> <stufe 0..6> <u> <v> <breite> <hoehe> [bekannt bis m]
# u, v: Mitte in Metern auf dem Blatt (Tal = 1280 1280). Braucht die gebaute Kernbibliothek (out/cc oder out/build).
set -eu
cd "$(dirname "$0")/.."
lib=$(ls out/cc/libaethercore.a out/build/libaethercore.a 2>/dev/null | head -1)
mkdir -p out/probe
[ out/probe/karte -nt "$lib" ] && [ out/probe/karte -nt Tests/tools/karte.cpp ] || g++ -std=c++20 -O2 -ISource/AetheriaCore/Public Tests/tools/karte.cpp "$lib" -lpthread -o out/probe/karte
t=$(mktemp --suffix=.ppm); z=$1; shift
./out/probe/karte "$t" "$@"
python3 -c "import sys; from PIL import Image; Image.open(sys.argv[1]).save(sys.argv[2])" "$t" "$z"; rm -f "$t"
