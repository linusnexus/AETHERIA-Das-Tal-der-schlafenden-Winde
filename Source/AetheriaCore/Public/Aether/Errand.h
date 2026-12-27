// Bitten: jede Person der vier Doerfer hat eine eigene Aufgabe, die etwas Bleibendes hinterlaesst.
// Stand in den Fakten: bitte.<id> = 0 unbekannt, 1.. laufender Schritt, kErrandDone erfuellt; bitte.<id>.m = gefundene Stellen als Bits.
#pragma once
#include "Aether/Quest.h"
#include "Aether/Realm.h"
#include <vector>

namespace aether {
struct World; struct Kit;
enum class Relic : uint8_t { None, Float, Hewn, Plant, Millstone, Boulder, DryBed, Star, Sand, Chime, DeadLamp, Spores, Komma, Page, // zu finden
	Cairn, Bloom, Lamp, Mushrooms, // bleiben an der Stelle zurueck
	NetRack, Stele, Hammock, Boat, VioletLamp, Washing, Mill, StarBed, Cheese, Orrery, Mobile, Bells, Harp, Perch, Lectern, Twin, // Dank, der stehen bleibt
	Ribs, Seed, Count }; // steht da, bevor geholfen ist: Mattis' Boot auf dem Bock, Rosas Samen im Thymian
enum class Ask : uint8_t { Find, Talk, Give };
struct ErrandStep { Ask kind; const char* todo; const char* key; /* Find: Beschriftung, Talk: Name, Give: Preis */ Relic look = Relic::None, after = Relic::None; std::vector<V2> at = {}; std::vector<const char*> say = {}; };
struct Errand { const char *id, *who, *title, *needs; std::vector<const char*> ask; std::vector<ErrandStep> steps; const char* home; /* Rueckweg */ std::vector<const char*> thanks; Relic gift; V2 at; float yaw; const char *left /* was bleibt */, *reward; };
constexpr int kErrandDone = 99;
AETHERIACORE_API const std::vector<Errand>& errands();
AETHERIACORE_API int errandOf(const std::string& who); // -1: hat keine Bitte
AETHERIACORE_API int errandState(const Facts& f, int i); // 0 unbekannt, 1.. Schritt, steps+1 zurueck zu who, kErrandDone
AETHERIACORE_API bool errandOpen(const Facts& f, int i); // laesst sich annehmen
AETHERIACORE_API std::string errandTodo(const Facts& f, int i);
AETHERIACORE_API int errandsDone(const Facts& f); AETHERIACORE_API int errandsDone(const Facts& f, int village);
AETHERIACORE_API V3 errandSpot(const World& w, int i, V2 at); // Boden unter der Stelle
bool errandSite(Realm r, float x, float y, float m); // hier waechst und baut niemand
void errandWorks(World& w, const Facts& f, Kit& k); void sightGeo(World& w, Kit& k, Relic s, uint32_t seed);
} // namespace aether
