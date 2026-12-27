// Kampfplaetze der Hueter in der Welt: wo sie schlafen, was dort steht, was dort nicht waechst.
#pragma once
#include "Aether/Fern.h"
#include "Aether/Warden.h"

namespace aether {
struct World;
struct ArenaDef { const char* warden; const char* place; /* Ortskennung */ V2 p; float z, r; /* Halbmesser des Kampfs */ V3 heap; /* halbe Masse des Schlafenden */ float yaw; /* hier kommt man an, dorthin schaut der Schlafende */ const char* call; /* so meldet er sich, sobald er offen ist */ };
AETHERIACORE_API const std::vector<ArenaDef>& arenas();
AETHERIACORE_API const ArenaDef* arenaOf(const std::string& warden);
constexpr float kMuehlX = -155.f, kMuehlY = 18.f, kMuehlZ = 9.f, kMuehlR = 19.f; // Untere Muehle: Platz des Mahlgasts
constexpr V3 kMuehlHaus{-172.f, -3.2f, 6.35f};                                      // Ruine am Bach
struct Terrain; struct Polyline;
AETHERIACORE_API bool arenaTrail(const Polyline& l);                                 // Wege zu den Kampfplaetzen, spaeter angelegt als der Wald
AETHERIACORE_API bool arenaSite(const Terrain& t, float x, float y, float m);       // hier waechst kein Baum und kein Busch
void buildArenas(World& w, Fern ort = Fern::Kein);
} // namespace aether
