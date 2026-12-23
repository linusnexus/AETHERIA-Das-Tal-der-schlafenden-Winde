// Frachtpaket aus der Ferne: treibt einmal am Tag unter einem Kastendrachen ueber das Dorf. Hier Bahn, Inhalt und Aussehen, der Zustand steht in Game.
#pragma once
#include "Aether/Mesh.h"

namespace aether {

struct Facts;
struct ParcelState {
	V3 p{0, 0, -1e3f}, v; int who = -1; float t = 0;      // p: Ring, an dem das Paket haengt; who zieht seit t Sekunden
	bool loose = false; float block = 0;                  // loose: treibt nach dem Loslassen zu seiner Bahn zurueck; block: wie lange die Sicht schon verdeckt ist
};
struct ParcelGift { const char* from; const char* good; int n; const char* what; const char* letter; }; // from: «aus dem Nebelwald»
inline constexpr float kParcelFirst = 9.5f, kParcelLeave = 18.4f, kParcelIn = 1.3f, kParcelOut = 1.3f; // Stunden: frueheste Ankunft, Abflug, Dauer von An- und Abflug
inline constexpr float kParcelTug = .42f, kParcelLine = 56.f, kParcelKite = 3.1f, kParcelSize = .72f;                     // Sekunden bis zum Zug, laengster Faden, Hoehe des Drachens ueber dem Ring, Massstab des Buendels
AETHERIACORE_API const std::vector<ParcelGift>& parcelGifts();
AETHERIACORE_API const ParcelGift& parcelGift(int i);
AETHERIACORE_API float parcelNext(float now);                      // naechste Ankunft in Stunden seit Spielbeginn
AETHERIACORE_API bool parcelDue(float ab, float now);              // ist es zu dieser Stunde da?
AETHERIACORE_API V3 parcelPath(float ab, float now, double time);  // Lage des Rings auf seiner Bahn
AETHERIACORE_API void parcelGeo(Kit& k);                           // Buendel, Ring im Ursprung
AETHERIACORE_API void parcelKiteGeo(Kit& k);                       // Leinen, Waage und Kastendrachen, +Z vom Ring zum Drachen
AETHERIACORE_API void lettersGeo(Kit& k, int n);                   // Briefe an der Schnur im Lagerhaus, Mitte im Ursprung

} // namespace aether
