#!/usr/bin/env bash
# Strenge Syntaxpruefung der Unreal-Schicht gegen den Nachbau (Tests/unreal/shim).
set -u; cd "$(dirname "$0")/../.."; python3 Tests/unreal/uht.py out/shim || exit 1
F="-std=c++20 -fsyntax-only -Wall -Wextra -Wshadow -Werror -Wno-unused-parameter -Wno-misleading-indentation -fno-exceptions -ISource/Aetheria/Public -ISource/Aetheria/Private -isystem Source/AetheriaCore/Public -isystem Tests/unreal/shim -isystem out/shim"
ls Source/Aetheria/Private/*.cpp Source/AetheriaCore/Private/AetheriaCoreModule.cpp out/shim/*.gen.cpp Tests/unreal/shim/Shim.cpp | xargs -P"$(nproc)" -I{} ${CXX:-clang++} $F {}
