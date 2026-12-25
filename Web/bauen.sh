#!/bin/sh
# Stellt die Bilderseite zusammen: nur die Bilder, die sie wirklich zeigt, kommen aus Docs/Bilder mit. Das Spiel in out/web/spiel bleibt liegen
set -e
cd "$(dirname "$0")/.."
rm -rf out/web/index.html out/web/bilder out/web/schrift; mkdir -p out/web/bilder out/web/schrift
cp Web/index.html out/web/
cp Content/Fonts/*.ttf Content/Fonts/OFL.txt out/web/schrift/
for b in $(grep -o 'bilder/[a-z-]*\.jpg' Web/index.html | sort -u); do cp "Docs/Bilder/${b#bilder/}" out/web/bilder/; done
ls out/web/bilder | wc -l
