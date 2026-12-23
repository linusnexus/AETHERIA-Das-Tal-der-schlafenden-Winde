// Der schlafende Lichtbaum in den Himmlischen Gaerten: eine Linse im Tempel, drei Spiegel, drei verborgene Wachkristalle, das Erwachen
// und die begehbaren Lichtwege danach. Hier Orte und Zeitplan, die Regeln und Bauten stehen in Grove.cpp, das Licht in VfxGrove.cpp.
#pragma once
#include "Aether/Isles.h"
#include "Aether/Quest.h"
#include <vector>

namespace aether {
struct World; struct Kit; struct Collision;

constexpr int kMirrors = 3; constexpr float kMirrorR = .85f, kMirrorRate = .9f /* rad/s */, kMirrorCatch = .07f /* so nah am Ziel zieht der Spiegel von selbst hin */, kMirrorHold = 3.4f;
constexpr V3 kLens{kSkyTemple.x, kSkyTemple.y, kSkyTemple.z + 2.85f}, kLensRest{388.f, 90.f, 297.18f}; // Fassung im Tempel; Sockel in der Wurzelhalle
constexpr V3 kBlossom{kLightTree.x, kLightTree.y, kLightTree.z + 34.6f}, kBud{kBlossom.x, kBlossom.y, kBlossom.z + 3.0f}; // Ansatz der Bluete und Ziel des Lichts
struct MirrorDef { V3 c; float yaw0; V3 goal, wake; size_t isle, wakeIsle; const char* key; const char* lit; }; // Mitte der Scheibe, Anfangsstellung des Strahls, naechstes Ziel, Wachkristall; Fakten
AETHERIACORE_API const MirrorDef& mirrorDef(int i);
AETHERIACORE_API float mirrorYaw(const Facts& f, int i);      // Richtung, in die der Spiegel das Licht wirft
AETHERIACORE_API V3 mirrorDir(int i, float yaw);              // dazu die Steigung: auf die beiden Ziele genau, dazwischen weich
AETHERIACORE_API V3 mirrorNormal(int i, float yaw);           // echte Spiegelung: halbiert den Winkel zwischen ein- und ausfallendem Licht
struct BeamLeg { V3 a, b; int to; };                          // to: 0..2 Spiegel, 3 Bluete, 4..6 Wachkristall, -1 verliert sich, -2 endet am Stein
AETHERIACORE_API std::vector<BeamLeg> beamPath(const Collision& c, const Facts& f, const float yaw[kMirrors], float tol = .006f);

// Das Erwachen: Sekunden seit dem Moment, in dem das Licht die Knospe trifft
struct WakeTimes { float climb0 = .9f, climb1 = 4.4f, crown0 = 3.5f, crown1 = 8.f, petal0 = 6.6f, petal1 = 10.2f, bell = 9.4f, way0 = 10.6f, way1 = 14.8f, title = 15.4f, end = 19.f; };
inline constexpr WakeTimes kWake{}; constexpr float kWarm = 1.6f, kReach = 1.1f; // so lange muss Licht auf einem Kristall oder der Knospe stehen
AETHERIACORE_API float wakeBloom(float t);                    // 0..1: wie weit das Licht den Baum hinaufgestiegen ist
AETHERIACORE_API float wakeOpen(float t);                     // 0..1: wie weit die Bluete offen ist
struct GroveState { float t = 1e3f, reach = 0, warm[kMirrors] = {}; bool waking() const { return t < kWake.end; } };
AETHERIACORE_API float groveLamp(V3 p, float skyOpen);        // Lampen im schlafenden Baum brennen kaum

// Lichtwege: Bluetenblaetter in der Luft, begehbar
struct LightWay { std::vector<V3> pts; std::vector<float> s; float L = 0; const char* name = ""; V3 at(float d) const; };
struct PetalSpot { Xf x; float size, t0; };                   // Lage, Groesse, Sekunde des Losfliegens
AETHERIACORE_API const std::vector<LightWay>& lightWays(); AETHERIACORE_API const std::vector<PetalSpot>& wayPetals();
constexpr float kPetalFly = 2.6f, kWayHalf = 1.15f;
void petalGeo(Kit& k, const Xf& at, float size, uint32_t seed); void blossomGeo(Kit& k, float open); void mirrorForkGeo(Kit& k); void mirrorDiscGeo(Kit& k); void lensGeo(Kit& k, V3 c, V3 n);
AETHERIACORE_API V3 lensNormal(); AETHERIACORE_API Xf petalFlight(size_t i, float t); // Lage eines Blattes waehrend des Erwachens

void buildGrove(World& w); void groveWorks(World& w, const Facts& f, Kit& k); void groveDrafts(const Facts& f, std::vector<Updraft>& out); bool groveSite(size_t isle, float x, float y, float m);
AETHERIACORE_API std::vector<V3> lakeStones();                // Trittsteine zum Spiegel im Himmelssee
AETHERIACORE_API QuestStep groveStep(const Facts& f);
} // namespace aether
