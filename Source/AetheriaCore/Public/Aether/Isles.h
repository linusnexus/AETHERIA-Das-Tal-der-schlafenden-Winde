// Elysara: die schwebenden Inseln ueber der Wolkendecke. Orte, Hoehen und der Himmelsstrom, der hinauffuehrt.
#pragma once
#include "Aether/Layout.h"
#include "Aether/Realm.h"
#include <vector>

namespace aether {
struct World; struct Facts; struct Kit; struct WaterHit; struct Updraft;
struct Isle { V3 c; float R, T, hill; uint32_t seed; const char* name; }; // c.z: Hoehe der Oberseite, T: Dicke in der Mitte
constexpr V3 kSkyWell{185.f, 35.f, 302.f};           // Himmelsquell genau ueber dem Bergsee
constexpr float kWellHole = 10.f;                 // Halbmesser des Lochs, durch das der Himmelsstrom steigt
constexpr V3 kGarden{372.f, 112.f, 330.f};          // Mitte der Himmlischen Gaerten
constexpr V3 kSkyTemple{406.f, 142.f, 339.f}, kSkyLake{344.f, 150.f, 328.6f}, kLightTree{372.f, 98.f, 333.f};
constexpr float kSkyLakeR = 19.f, kRootHallZ = 296.f; // Wurzelhalle unter dem Lichtbaum
constexpr float kStreamTop = 322.f, kStreamR = 9.f;
AETHERIACORE_API const std::vector<Isle>& isles();
AETHERIACORE_API float isleRim(size_t i, float x, float y);  // 0 in der Mitte, 1 am Rand
AETHERIACORE_API float isleTop(size_t i, float x, float y);  // Hoehe der Oberseite, nur innerhalb des Rands sinnvoll
AETHERIACORE_API float isleField(size_t i, V3 p);            // > 0 Luft, < 0 Stein, ungefaehr Meter
AETHERIACORE_API const std::vector<V3>& rootWay();           // Boden des Gangs von der Wiese in die Wurzelhalle und hinaus an die Flanke
void streamStone(Kit& k, const World& w, size_t i); AETHERIACORE_API std::vector<V3> streamStones();             // Trittsteine im Bergsee, sobald der Himmel offen ist
void buildIsles(World& w); void skyWorks(World& w, const Facts& f, Kit& k); void skyWater(V3 p, WaterHit& out); void skyDrafts(const Facts& f, std::vector<Updraft>& out);
} // namespace aether
