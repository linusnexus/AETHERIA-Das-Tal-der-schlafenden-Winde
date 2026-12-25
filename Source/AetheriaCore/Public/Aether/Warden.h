// Die 37 Hueter: Tabelle, Regeln, laufende Kaempfe. Namen, Stufen, Orte und Formen: Docs/Ausbau.md Abschnitt 4.
#pragma once
#include "Aether/Modul.h"

namespace aether {
struct WardenDef { const char* id; const char* name; int level; const char* region; /* Kennung des Gebiets */ const char* place; float size; /* Meter */ bool main; /* Haupthueter: langer Kampf */ };
AETHERIACORE_API const std::vector<WardenDef>& wardenDefs();         // feste Reihenfolge, neue nur hinten anhaengen
AETHERIACORE_API int wardenIndex(const std::string& id);              // -1: gibt es nicht

struct AETHERIACORE_API Wardens : Modul {
	static constexpr const char* key = "hueter";
};
} // namespace aether
