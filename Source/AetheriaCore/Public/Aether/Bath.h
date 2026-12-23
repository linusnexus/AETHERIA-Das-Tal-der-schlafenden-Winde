// Kacheln und Badehaus: der Kachelofen auf dem Trockenboden und das Warmbad am Suedweg, gespeist durch ein Tonrohr von der Ofenschulter.
// Fakten: bad.warm (Stunden, bis das Wasser kalt ist), p.<id>.warm (Stunden, die eine durchgewaermte Figur noch etwas davon hat).
#pragma once
#include "Aether/World.h"
#include <array>

namespace aether {
struct Facts; struct Kit;
constexpr float kBathKeep = 14.f, kBathWood = 7.f, kWarmMax = 12.f, kWarmRate = .5f; // Stunden warm nach einem Brand und nach einem Brett; so lange haelt die Waerme in den Knochen; Zuwachs je Sekunde im Wasser
constexpr float kPoolX0 = -3.1f, kPoolX1 = .5f, kPoolY0 = -1.5f, kPoolY1 = 1.5f, kPoolDeep = .45f, kPoolLow = .10f; // Becken im Haus: Grundriss, Tiefe, Wasserstand unter dem Rand

AETHERIACORE_API bool bathFoot(float x, float y, float m);   // Grundriss, Weg und Boecke der Rohrleitung: hier baut niemand und waechst kein Baum
AETHERIACORE_API bool bathWarm(const Facts& f);
AETHERIACORE_API std::array<V3, 2> bathPipe();                // Mitte der Leitung am Ofen und am Giebel
AETHERIACORE_API V3 bathSpout();                             // hier faellt das warme Wasser ins Becken
void buildBath(World& w); void bathWorks(World& w, const Facts& f, Kit& k); void loftStove(const World& w, const Facts& f, Kit& k);
} // namespace aether
