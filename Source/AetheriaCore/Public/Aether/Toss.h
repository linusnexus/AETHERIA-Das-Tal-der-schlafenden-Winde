// Lichtkruege und Wurfbahn: gebrannte Kruege mit einem Splitter darin. Wo sie zerspringen, schlaegt das Licht Nachtwesen zurueck und bleibt ein paar Atemzuege lang als Zuflucht liegen.
// Fakten: lichtkrug (gefuellt auf dem Bord), p.<id>.licht (in der Tasche), wurfbahn.best, wurfbahn.mal, wurfbahn.tag und wurfbahn.lohn (heute schon verdient).
#pragma once
#include "Aether/World.h"

namespace aether {
struct Facts; struct Kit;
constexpr float kPotSpeed = 18, kPotFall = 12, kTossWind = .16f, kTossLen = .62f, kBurstR = 3.4f, kPoolR = 3.1f, kPoolTime = 8;
constexpr int kBag = 5, kRackCap = 9, kDiscs = 8; constexpr float kRangeTime = 45, kDiscR = .27f, kDiscArm = 2.25f;

struct TossState { bool aim = false, out = true; float t = 99, cool = 0; V3 target; bool busy() const { return t < kTossLen; } }; // t seit dem Ausholen; out: der Krug hat die Hand verlassen
struct Pot { uint8_t id = 0; int pl = -1; V3 p, v; float t = 0; bool practice = false, done = false; };
struct Pool { V3 p; float t = 0; bool water = false; float k() const { return smooth(0, .25f, t) * smooth(kPoolTime, kPoolTime - 1.8f, t); } }; // liegen gebliebener Schein
struct RangeState { float t = -1, ang = 0, om = .25f, away = 0; int pts = 0, streak = 0, hits = 0; uint8_t seed = 0; bool down[kDiscs] = {}; float ago[kDiscs] = {9, 9, 9, 9, 9, 9, 9, 9}; bool quiet() const { if (t >= 0) return false; for (bool d : down) if (d) return false; return true; } };

AETHERIACORE_API V3 potLaunch(V3 from, V3 to);                 // flache Wurfbahn zum Ziel; ausser Reichweite so weit wie moeglich
AETHERIACORE_API V3 throwStand(); AETHERIACORE_API V3 throwGong(); // Standplatz und Klangscheibe auf dem Steg am Weiher
AETHERIACORE_API Xf wheelPose(const World& w, float ang);      // +X zum Steg, Drehung um +X
AETHERIACORE_API V3 discAt(const World& w, float ang, int i);
AETHERIACORE_API bool wheelCross(const World& w, V3 a, V3 b, V3& at); // geht die Strecke durch die Ebene des Rads?
AETHERIACORE_API bool discGlows(const RangeState& r, int i);   // zwei Scheiben leuchten und zaehlen dreifach
AETHERIACORE_API int rangeTier(int pts);                       // 0..3
AETHERIACORE_API bool tossFoot(float x, float y, float m); // Standplatz des Rads und freie Wurfbahn davor
void buildTossDyn(World& w); void tossWorks(World& w, const Facts& f, Kit& k); void tossStock(const Facts& f, Kit& k);
void lightJug(Kit& k, const Xf& at, float s, float lit); void discGeo(Kit& k, const Xf& at, int i, bool glows, float fresh);
} // namespace aether
