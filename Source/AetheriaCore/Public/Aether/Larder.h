// Vorrat: teure Koerper (Tiere, Hueter, die grossen Gegner) im Voraus bauen, Stueck fuer Stueck. Ohne Vorrat entsteht jeder beim ersten Anblick und haelt das Bild an.
// Der Browser liefert den fertigen Vorrat mit (Web/licht.mjs), sonst baut ihn der Ladebildschirm.
#pragma once
#include "Aether/Math.h"

namespace aether {
AETHERIACORE_API int larderParts();          // Zahl der Stuecke
AETHERIACORE_API void larderPart(int k);     // ein Stueck bauen; schon gebaut kostet nichts
AETHERIACORE_API const char* larderName(int k); // Kennung, fuer Messungen
void growNyxar(); void growAurelion();
} // namespace aether
