// Aurelion, Gott des Himmels: das Sonnenrad oestlich der Gaerten, Regeln des Kampfs und Gestalt. Aufbau wie bei Nyxar (Boss.h).
#pragma once
#include "Aether/Isles.h"
#include "Aether/Mesh.h"
#include <array>
#include <string>
#include <vector>

namespace aether {
struct Game; struct DynBox;
// ------------------------------------------------------------------ Sonnenrad (Crown.cpp)
constexpr V3 kCrown{536.f, 142.f, 352.f};                    // Mitte der Scheibe, Oberkante
constexpr V3 kCrownFore{494.f, 142.f, 352.f};                // Vorplatz am Ende der Stiege: hier kommt man wieder zu sich
constexpr int kShards = 19, kSeals = 3, kCrownSlabs = 5;     // Bruchstuecke: 0 Mitte, 1..6 innen, 7..18 aussen; Platten der Bruecke
constexpr float kCrownR = 26.f, kSealUp = 4.6f;              // Halbmesser der ganzen Scheibe; so hoch steigen die Siegel in der letzten Stufe
AETHERIACORE_API const std::vector<V2>& shardRim(int i);     // Umriss je Bruchstueck, gewoelbt, gegen den Uhrzeigersinn, bezogen auf seine Mitte
AETHERIACORE_API V2 shardC(int i);                           // Mitte je Bruchstueck bezogen auf kCrown, solange die Scheibe ganz ist
constexpr int sealShard(int i) { return 9 + 4 * i; }         // auf diesen aeusseren Stuecken stehen die Siegel
AETHERIACORE_API bool inCrown(V3 p); AETHERIACORE_API bool crownSite(float x, float y, float m); // frei halten von Pflanzen
constexpr V3 kCrownStep{420.8f, 142.f, 339.f};               // hier beginnt die Stiege, in der Achse des Tempeltors
void buildCrown(World& w); void crownWorks(World& w, const Facts& f, Kit& k);
void shardGeo(Kit& k, int i); void slabGeo(Kit& k); void armillaGeo(Kit& k, int which); // which: drei goldene Ringe um die ganze Scheibe

// ------------------------------------------------------------------ Regeln (Aurelion.cpp)
enum class AurSt : uint8_t { Sleep, Wake, Hover, Act, Reel /* liegt am Boden */, Break /* naechste Stufe */, Bound /* gefesselt, ein Siegel wartet */, Free, Gone, Count };
enum class AurMove : uint8_t { Claw, Tail, Dive, Beam, Gust, Bolt, Feather, Crown, Wheel, Count };
struct AurDef { const char* key; const char* name; float windup, active, recover, reach, bite; int from; float weight; };
AETHERIACORE_API const AurDef& aurDef(AurMove m);
constexpr float kAurHp = 210, kAurPoise = 28, kAurWake = 8.6f, kAurReel = 7.4f, kAurBreak = 5.2f, kAurBound = 17.f, kAurFree = 10.f, kAurHigh = 5.0f /* Leib ueber dem Boden im Schweben */, kAurR = 2.5f, kAurHeadR = 1.7f;
constexpr float kBoltWarn = 1.05f, kBoltLife = 1.6f, kBoltR = 2.3f, kGustV = 12.5f, kGustMax = 34.f, kFeatherV = 19.f, kHaloR = 4.3f, kWheelV = .95f /* rad/s */, kDiveL = 66.f, kBeamR = 1.35f;
constexpr int kSpokes = 3;
struct AurFeather { uint8_t id = 0; V3 p, v; float t = 0; bool back = false; };
struct AurBolt { V3 p; float t = 0; }; struct AurRing { V3 p; float t = 0; };
struct AETHERIACORE_API AurState {
	AurSt st = AurSt::Sleep; AurMove mv = AurMove::Claw; int phase = 1, target = -1, n = 0, seals = 0 /* geweckte Siegel */; std::array<uint8_t, size_t(AurMove::Count)> wait{};
	float t = 0, hp = kAurHp, poise = 0, yaw = kPi, rest = 1.5f, open = 0 /* Scheibe zerbrochen */, rise = 0 /* Siegel gestiegen */, scale = 1, flash = 9, empty = 0, seal = 0 /* 0..1: wie weit das wartende Siegel geweckt ist */, storm = 4;
	V3 p = kCrown + V3{0, 0, kAurHigh}, v, aim = kCrown, from = kCrown; uint8_t seq = 0, featherId = 0; bool left = false; std::vector<AurFeather> feathers; std::vector<AurBolt> bolts; std::vector<AurRing> rings; uint32_t hitMask = 0; V3 np, nv; float nyaw = 0, age = 0;
	bool on() const { return st != AurSt::Sleep && st != AurSt::Gone; } bool fighting() const { return st == AurSt::Hover || st == AurSt::Act || st == AurSt::Reel || st == AurSt::Break || st == AurSt::Bound; }
	bool hittable() const { return st == AurSt::Hover || st == AurSt::Act || st == AurSt::Reel; } bool act(AurMove m) const { return st == AurSt::Act && mv == m; }
	float phaseT() const;  // 0..1 Ausholen, 1..2 Schlag, 2..3 Ausklang
	float dusk() const;    // 0..1: Sonnenfinsternis
	float soft() const { return !hittable() ? 0.f : st == AurSt::Reel ? 2.1f : 1.f; } // so viel geht durch
	float share() const { return hp / (kAurHp * scale); }
	Xf shard(int i, double time) const; int shardAt(V3 p, double time) const; float floorAt(V3 p, double time) const; // -1e9: nichts darunter
	Xf slab(int i) const; V3 sealAt(int i, double time) const; // Fuss des Siegelsteins
	V3 head() const; V3 heart() const; float headLow() const; // 0..1: Kopf am Boden
	float wheelYaw() const; V3 crownAt() const;               // Speichen aus Licht; schwebende Krone
};
void aurBoxes(const AurState& s, double time, std::vector<DynBox>& out);

// ------------------------------------------------------------------ Gestalt (AurelionGeo.cpp)
struct AurPose { // Haltung in Metern um den Leib: x vor, y rechts, z hoch
	V3 head, claw[2]; float pitch = 0, roll = 0, twist = 0, fwd = 0, rise = 0, nod = 0, jaw = 0, up[3] = {}, fold[3] = {}, amp = 0 /* Fluegelschlag */, sweep = 0, tailUp = 0, tailSide = 0, legs = 0, lie = 0, curl = 0, gaze = .8f, glow = 0, tilt = 0 /* folgt der Flugbahn */, fast = 6, beat = .6f;
};
struct AurView { AurPose pose; float vel[32] = {}; V3 p, v, sway, tail[10], tailV[10], mouth, gaze, heart; float yaw = 0, spin = 0, bank = 0, climb = 0, beat = 0, wave = 0, bob = 0, open = 0, murk = 1, nest[3] = {}, flash = 9, tm = 0; std::vector<V3> tips; bool on = false, pure = false, stroke = false; };
AETHERIACORE_API void aurShow(AurView& v, const AurState& s, float dt, double time);
AETHERIACORE_API void aurGeo(AurView& v, const AurState& s, V3 look, float far, Geo& out, Mesh& shell);
struct Handed; AETHERIACORE_API void aurBody(AurView& v, const AurState& s, V3 look, Handed& out); // dieselbe Gestalt als Koerper mit Knochen: Leib, sechs Fluegel, Dornen
void aurCrownBody(V3 c, Quat q, float r, float spin, float glow, Handed& out); void aurQuillProp(V3 p, V3 d, float l, float roll, uint32_t key, Handed& out);
void aurCrownGeo(Kit& k, V3 c, Quat q, float r, float spin, float glow); float aurCrownR(const AurState& s);
void aurQuill(Mesh& m, V3 p, V3 d, float l, float roll, float glow);
} // namespace aether
