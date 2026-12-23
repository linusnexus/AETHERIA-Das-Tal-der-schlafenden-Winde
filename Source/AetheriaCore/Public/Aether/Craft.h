// Toepferei, Garten, Erdkeller und Fest: Mengen, Zeiten und Bedingungen des zweiten Handwerkszweigs.
// Fakten: ton.vorrat (Grube) -> ton (Trog) -> nass.krug/nass.ziegel -> trocken.* -> ofen.krug/ofen.ziegel -> krug/ziegel.
// ofen: 0 kalt, 0..1 brennt, 1..2 kuehlt; danach ofen.gebrannt. garten 0..1 -> gemuese -> vorrat -> fest.
#pragma once
#include "Aether/Quest.h"

namespace aether {
struct Npc; struct Spot;
constexpr float kFireHours = 3.f, kCoolHours = 1.5f, kDryHours = 5.f, kIceHours = 48.f, kPitHours = 3.f;
constexpr int kPitMax = 4, kClayCap = 12, kLoftCap = 16, kKilnCap = 12, kJugCap = 16, kTileCap = 16, kCropCap = 8, kJarCap = 12, kFeastJars = 3, kFeastEvery = 7;

AETHERIACORE_API const std::vector<QuestAct>& craftActs();
AETHERIACORE_API int loftUsed(const Facts& f);           // nass und trocken zusammen
AETHERIACORE_API int tileYield(const Facts& f);   // Ziegel aus einem Klumpen Lehm
AETHERIACORE_API int kilnLoad(const Facts& f);
AETHERIACORE_API bool cellarCold(const Facts& f);
AETHERIACORE_API bool kilnHot(const Facts& f);           // brennt oder kuehlt: Setztuer zu
AETHERIACORE_API QuestStep craftStep(const Facts& f);    // naechster sinnvoller Schritt, id "frei" am Ende
AETHERIACORE_API uint64_t structKey(const Facts& f);     // aendert sich, wenn sich Gebautes aendert (mit Kollision)
AETHERIACORE_API uint64_t stockKey(const Facts& f);      // aendert sich, wenn sichtbare Ware oder Beete sich aendern
const Spot& npcSpot(const std::string& name, const Facts& f, float hour); // Tagesplan
struct Kit; struct World; void craftStock(const World& w, const Facts& f, Kit& k); void craftWorks(const World& w, const Facts& f, Kit& k); // Ware und Ausbauten (Pottery.cpp)
} // namespace aether
