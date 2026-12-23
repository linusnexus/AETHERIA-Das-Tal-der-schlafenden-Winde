#!/usr/bin/env bash
# Erzeugt mit dem Kern einer bestimmten Fassung einen weit gespielten Spielstand fuer Tests/saves. Aufruf: Tools/spielstand.sh <Commit> <Name> [Ausbau ...]
set -eu; cd "$(dirname "$0")/.."; R=$1; N=$2; shift 2; Z=$(mktemp -d); trap 'rm -rf "$Z"' EXIT
git archive "$R" Source/AetheriaCore | tar -x -C "$Z"; cp Tests/tools/altstand.cpp "$Z/"; mkdir "$Z/o"; rm "$Z/Source/AetheriaCore/Private/AetheriaCoreModule.cpp"
ls "$Z"/Source/AetheriaCore/Private/*.cpp "$Z/altstand.cpp" | xargs -P "$(nproc)" -I{} sh -c 'g++ -std=gnu++20 -O1 -fno-exceptions -fno-rtti -w -I"'"$Z"'/Source/AetheriaCore/Public" -c {} -o "'"$Z"'/o/$(basename {} .cpp).o"'
g++ -o "$Z/gen" "$Z"/o/*.o -lpthread; "$Z/gen" "Tests/saves/$N.txt" "$@"
