// Ein Gebiet je Datei: Verzeichniszeile, vier Stimmungen, Wetter, Namen der Orte. Neues Gebiet: Datei anlegen, hier und in Region.cpp eintragen.
#pragma once
#include "Aether/Region.h"

namespace aether {
struct Clime { double t = 0; float hour = 12, day = 1 /* 0 Nacht .. 1 Tag */, rain = 0, cloud = .3f /* Grosswetter im Tal */; uint32_t seed = 7; V3 p; }; // woraus Wetter entsteht
struct SiteName { const char* id; const char* name; const char* line; int level; }; // line leer: nur ein kurzer Hinweis beim Entdecken
struct RegionBook { RegionDef def; RegionAir air[4]; Weather2 (*weather)(const Clime&); std::vector<SiteName> sites; };

// Wetterlage, die kommt und geht: alle period Sekunden einmal, length lang, mit ramp Sekunden Anlauf; lead Sekunden vorher meldet sie sich
struct Spell { float now = 0, warn = 0; };
Spell spell(const Clime& c, uint32_t salt, float period, float length, float ramp, float lead);
float patches(const Clime& c, float size, V2 drift, uint32_t salt); // 0..1, wandernde Flecken von size Metern
RegionAir over(int part, Col zenith, Col horizon, Col sun, float haze, float mist, Col mistC); // gewuenschte Farben am Himmel (linear) als Faktoren auf den Talhimmel dieser Tageszeit
inline Weather2 calm(const Clime&) { return {}; }

const RegionBook& regionTal(); const RegionBook& regionNebel(); const RegionBook& regionKueste(); const RegionBook& regionGras(); const RegionBook& regionDorn(); const RegionBook& regionGlas(); const RegionBook& regionFrost(); const RegionBook& regionAsche(); const RegionBook& regionUhr();
const RegionBook& regionElysara(); const RegionBook& regionUmbrael(); const RegionBook& regionSturmreich(); const RegionBook& regionKristall(); const RegionBook& regionStadt(); const RegionBook& regionSpiegel(); const RegionBook& regionLeere(); const RegionBook& regionGerippe(); const RegionBook& regionArchiv(); const RegionBook& regionMond();
const RegionBook& regionBook(int region);
} // namespace aether
