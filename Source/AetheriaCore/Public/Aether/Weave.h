// Entwicklungszweig Weberei. Drei Meisterschaften schliessen sich aus, jede fuehrt zu einem eigenen Bau:
// a.seile -> Seilerbahn, dann a.haengebruecke quer durchs Wasserfallbecken.
#pragma once
#include "Aether/Quest.h"
#include "Aether/World.h"

namespace aether {
struct Kit;
// Haengebruecke: kurzer Weg zwischen dem Steg am Wasserfall und dem Stollenweg
constexpr V3 kSpanN{87.39f, 15.60f, 28.55f}, kSpanS{79.20f, -12.90f, 26.50f}; // Kanten der beiden Brueckenkoepfe
constexpr float kSpanSag = 1.15f, kSpanHalf = .72f, kHeadL = 1.3f, kHeadW = 1.35f; // Durchhang, halbe Breite, halbe Laenge und Breite der Koepfe
AETHERIACORE_API V3 spanAt(float t);                   // Gehlinie, 0 am Nordkopf, 1 am Suedkopf
// Seilerbahn: Kurbelschuppen im Osten, Schlitten im Westen, dazwischen laeuft der Seilkopf auf einer Schiene
constexpr V3 kWalkE{19.f, 28.6f, 22.64f}, kWalkW{9.1f, 28.6f, 21.92f}; // Bodenplatte des Schuppens (Mitte oben), Boden unter dem Schlitten
constexpr V3 kHookE{17.95f, 28.6f, 23.62f}, kHookW{9.55f, 28.6f, 22.92f}; constexpr V3 kCrankC{18.34f, 28.6f, 23.62f}; constexpr float kCrankR = .22f; // Haken der Litzen und des Seils, Kurbelachse
AETHERIACORE_API V3 crankGrip(float spin, int hand);   // Kurbelgriff bei Drehwinkel spin
AETHERIACORE_API bool onRopeWalk(float x, float y, float m);
void ropeGeo(Kit& k, float u); void strandGeo(Kit& k, float u); void headGeo(Kit& k); void crankGeo(Kit& k); AETHERIACORE_API Xf ropeHead(float u); // bewegte Teile; u = fertiger Anteil
void weaveStock(const Facts& f, Kit& k);               // fertige Seile haengen im Schuppen
AETHERIACORE_API float spanDist(float x, float y);     // waagrechter Abstand zur Bruecke samt Koepfen und Treppe, fuer Bewuchs und Bauplaetze
void weaveWorks(World& w, const Facts& f, Kit& k); void buildWeave(World& w); // was die Ausbaustufen hinstellen; Wegpunkte, die erst mit ihnen begehbar werden
} // namespace aether
