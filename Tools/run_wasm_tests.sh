#!/usr/bin/env bash
# Vollstaendiger Kerntest mit Node. Keine Unreal-Schicht im Browser.
set -eu
cd "$(dirname "$0")/.."
emcmake cmake -S Tests -B out/wasm -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_FLAGS_RELEASE="-O2 -DNDEBUG"
cmake --build out/wasm --target aether_tests
node out/wasm/aether_tests.js "$@"
