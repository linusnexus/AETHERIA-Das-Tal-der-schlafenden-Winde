// Nyxar, Herrscher der Schatten: Halle der versunkenen Krone, Regeln des Kampfs und Gestalt. Geruest fuer weitere grosse Gegner.
#pragma once
#include "Aether/Hollow.h"
#include "Aether/Mesh.h"
#include <array>
#include <string>
#include <vector>

namespace aether {
struct Game; struct DynBox;
// ------------------------------------------------------------------ Halle (Throne.cpp)
constexpr V3 kThrone{152.f, 284.f, -404.f};                 // Mitte des Platzes, Oberkante der Pfeiler
constexpr V3 kThroneFore{152.f, 243.f, -404.f};             // Vorplatz: hier kommt man wieder zu sich
constexpr V3 kRingC{152.f, 324.f, -385.f};                  // Mitte der zerbrochenen Ringe hinter dem Thron
constexpr float kHexS = 4.9f, kHexW = 8.4870f, kHallR = 58; // Pfeiler: Umkreis, Schluesselweite; Halbmesser der Halle
constexpr int kHexes = 19;
AETHERIACORE_API V2 hexC(int i);                            // Mitte je Pfeiler, bezogen auf kThrone: 0 Mitte, 1..6 innen, 7..18 aussen
AETHERIACORE_API int hexAt(V2 q);                           // Pfeiler unter q (bezogen auf kThrone), -1 ausserhalb
AETHERIACORE_API float throneField(V3 p);                   // < 0 Hohlraum: Gang und Halle
AETHERIACORE_API float throneWayDist(V2 q);                 // Abstand zum Gang ab dem Rosenfeld
AETHERIACORE_API bool inThrone(V3 p);
void buildThrone(World& w); void throneWorks(World& w, const Facts& f, Kit& k);
void hexGeo(Kit& k, int kind); int hexKind(int i, float& yaw); // drei Bauarten, je Ring gedreht: 0 Mitte, 1 innen, 2 aussen Kante, 3 aussen Ecke
void haloGeo(Kit& k, int which);                            // zerbrochene Ringe, drehen sich um die eigene Achse

// ------------------------------------------------------------------ Regeln (Boss.cpp)
enum class NyxSt : uint8_t { Sleep, Wake, Hover, Act, Reel /* Kern offen */, Break /* naechste Phase */, Fade, Gone, Count };
enum class NyxMove : uint8_t { Sweep, Back /* Rueckhand */, Slam, Blades, Grasp /* sein Schatten greift */, Step, Mirror, Eclipse, Pillar, Beam, Stomp /* Tritt */, Count };
struct NyxDef { const char* key; const char* name; float windup, active, recover, reach, bite; int from /* ab Phase */; float weight; };
AETHERIACORE_API const NyxDef& nyxDef(NyxMove m);
constexpr float kNyxZ = 6.6f /* Koerpermass: Scheitel bei rund 12 m */, kNyxDeep = 2.1f /* so tief steckt er vor dem Erwachen, in Koerpermass */;
constexpr float kNyxHp = 180, kNyxPoise = 26, kNyxWake = 7.4f, kNyxReel = 6.6f, kNyxBreak = 4.6f, kNyxFade = 8.f, kNyxR = 2.3f /* Beine und Fuesse */, kNyxRoam = 12.5f /* so weit geht er vom Mittelpunkt */;
constexpr float kSpikeWarn = .78f, kSpikeLife = 2.1f, kSpikeR = 1.7f, kRingV = 11.5f, kRingMax = 25.f, kNyxBladeV = 21.f, kHexWarn = 1.25f, kHexDown = 6.5f, kHexUp = 1.8f, kLitR = 3.6f;
struct NyxBlade { uint8_t id = 0; V3 p, v; float t = 0; bool back = false; /* zurueckgeschlagen */ };
struct NyxSpike { V3 p; float t = 0; }; struct NyxRing { V3 p; float t = 0; };
struct NyxHex { uint8_t st = 0; /* 0 steht, 1 bebt, 2 faellt, 3 kehrt zurueck, 4 bleibt fort */ float t = 0; };
struct AETHERIACORE_API NyxState {
	NyxSt st = NyxSt::Sleep; NyxMove mv = NyxMove::Sweep; int phase = 1, target = -1, n = 0; /* schon ausgeloest in diesem Zug */ std::array<uint8_t, size_t(NyxMove::Count)> wait{}; /* Zuege seit dem letzten Mal */ float t = 0, hp = kNyxHp, poise = 0, yaw = -kPi * .5f, rest = 1.5f, lift = 0 /* Pfeiler verschoben */, scale = 1 /* Leben je Mitspieler */, flash = 9, empty = 0; V3 p = kThrone, v, aim = kThrone; uint8_t seq = 0; bool left = false, lifted = false; // left: Strahl und Hieb von der anderen Seite
	std::vector<NyxBlade> blades; std::vector<NyxSpike> spikes; std::vector<NyxRing> rings; std::array<NyxHex, kHexes> hex{}; std::array<int8_t, 3> lit{{-1, -1, -1}}; // lit: Pfeiler, auf denen das Licht bleibt
	uint32_t hitMask = 0; V3 np, nv; float nyaw = 0, age = 0; uint8_t bladeId = 0;
	bool on() const { return st != NyxSt::Sleep && st != NyxSt::Gone; } bool fighting() const { return st == NyxSt::Hover || st == NyxSt::Act || st == NyxSt::Reel || st == NyxSt::Break; }
	bool hittable() const { return st == NyxSt::Hover || st == NyxSt::Act || st == NyxSt::Reel; }
	bool act(NyxMove m) const { return st == NyxSt::Act && mv == m; }
	float phaseT() const; // 0..1 Ausholen, 1..2 Schlag, 2..3 Ausklang
	float dark() const;   // 0..1: Finsternis
	float soft() const { return !hittable() ? 0.f : (st == NyxSt::Reel ? 2.2f : 1.f) * (dark() > .5f ? .4f : 1.f); } // so viel geht durch
	float hexZ(int i, double time) const; bool hexOn(int i, double time) const { return hexZ(i, time) > -7.f; } // Oberkante gegen kThrone.z
	float floorAt(V3 p, double time) const; // Oberkante unter p oder -1e9
	V3 core() const; // Kern in der Brust: im Knien tief und weit vorn
	 float beamYaw() const; float gravity() const; float share() const { return hp / (kNyxHp * scale); }
};
void nyxBoxes(const NyxState& s, double time, std::vector<DynBox>& out);

// ------------------------------------------------------------------ Gestalt (NyxarGeo.cpp)
struct NyxPose { // Haltung in Koerpermass: Haende, Schaft der Sense, Rumpf. rise, side, fwd: Becken; air: beide Fuesse in der Luft; blade: Blatt um den Schaft gedreht
	V3 rh{.15f, .37f, 1.09f}, lh{.33f, -.45f, .97f}, shaft{-.52f, .36f, .78f}; float pitch = .15f, twist = 0, head = 0, jaw = 0, rise = -.05f, fan = 1, both = 0, curl = 0, blade = 0, lean = 0, side = 0, fwd = 0, kneel = 0, air = 0, fast = 9; static NyxPose blend(const NyxPose& a, const NyxPose& b, float t);
};
struct NyxFoot { V3 p, a, b; float t = 1, dur = .5f, lift = 0, yaw = 0, ya = 0, pitch = 0; };
struct NyxStomp { V3 p; float k = 1; }; // Auftritt in diesem Bild: Ort und Wucht
struct NyxView { NyxPose pose, shadow; float vel[22] = {}; V3 p, sway; float yaw = 0, open = 0, thin = 0, veer = 0, flash = 9, bob = 0, roll = 0, air = 0, drop = 0; NyxFoot foot[2]; V3 tail[4], tailV[4]; std::vector<NyxStomp> stomps; int trod = -1; bool on = false, flew = false, down = false; };
float nyxRise(float t); // 0..1: aus dem Boden gestiegen
void nyxShow(NyxView& v, const NyxState& s, float dt, double time); struct Mob;
AETHERIACORE_API void nyxGeo(const NyxView& v, const NyxState& s, double time, V3 look, float far, Geo& out, Mesh& shell);
struct Handed; AETHERIACORE_API void nyxBody(const NyxView& v, const NyxState& s, double time, V3 look, float far, Handed& out); AETHERIACORE_API void nyxProps(const NyxState& s, Handed& out); // dieselbe Gestalt als Koerper mit Knochen fuer die Buehne
void nyxBladeGeo(Kit& k, V3 p, V3 d, float L, float glow); void shadeGeo(const Mob& b, float time, Geo& out, Mesh& shell);
} // namespace aether
