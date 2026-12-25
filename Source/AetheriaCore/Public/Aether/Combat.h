// Nachtwache: Schwert, Fertigkeiten, Nachtwesen und ihre Beute.
// Nachts kommen Wesen aus Schatten, die Licht gefressen haben. Ein Hieb schlaegt es wieder heraus, und was uebrig bleibt, laesst sich brauchen.
#pragma once
#include "Aether/Mover.h"

namespace aether {

// ------------------------------------------------------------------ Hiebe
enum class Strike : uint8_t { None, Cut1, Cut2, Cut3, Thrust /* aus dem Windsprung */, Spin /* gehalten */, Plunge /* aus der Luft */, Wave /* voller Glanz */, Count };
struct StrikeDef { const char* key; const char* name; float windup, active, recover, reach, arc /* halber Winkel */, dmg, push, lunge; };
AETHERIACORE_API const StrikeDef& strikeDef(Strike s);
constexpr float kLights = 5, kSpinCharge = .42f, kWaveSpeed = 17;

// Kampftasten eines Bildes. Die Sitzung fuellt sie vor fightInput, die Regeln lesen sie ueber Player::fin. Ohne Held am Ende: nur in dem Bild, in dem gedrueckt wurde.
struct FightIn { bool strike = false, strikeHeld = false, heavy = false, heavyHeld = false, block = false, blockHeld = false, wave = false, potion = false, swap = false; int8_t skill = -1 /* 0..3 */; uint8_t skillHeld = 0 /* Bits */; };
struct FightState {
	Strike cur = Strike::None, last = Strike::None, next = Strike::None; float t = 0, chain = 0, wait = 0, charge = 0, idle = 99; // chain: so lange geht die Folge weiter; wait: vorgemerkter Hieb; charge: Ausholen zum Wirbel
	float light = kLights, glow = 0, calm = 99, safe = 0, hurt = 99, down = 0, freeze = 0; V3 dir{1, 0, 0}; uint8_t count = 0; bool landed = false, home = false, again = false, dodged = false; float missT = 0;
	uint8_t hit[16] = {}; int hits = 0;
	bool busy() const { const StrikeDef& d = strikeDef(cur); return cur != Strike::None && t < d.windup + d.active + d.recover * .55f; }
	bool swinging() const { const StrikeDef& d = strikeDef(cur); return cur != Strike::None && t >= d.windup && t <= d.windup + d.active; }
	bool drawn() const { return cur != Strike::None || charge > 0 || idle < 7; }
	float phase() const { const StrikeDef& d = strikeDef(cur); return t < d.windup ? t / d.windup : t < d.windup + d.active ? 1 + (t - d.windup) / d.active : 2 + std::min(1.f, (t - d.windup - d.active) / d.recover); } // 0..1 Ausholen, 1..2 Schlag, 2..3 Ausklang
	bool seen(uint8_t id) { for (int i = 0; i < hits; ++i) if (hit[i] == id) return true; if (hits < 16) hit[hits++] = id; return false; }
};
struct Crescent { V3 p, d{1, 0, 0}; float t = 0, w = 2.6f, reach = 18, dmg = 3; int pl = -1; bool done = false; uint8_t hit[16] = {}; int hits = 0; }; // Lichtwelle

// ------------------------------------------------------------------ Nachtwesen
enum class MobKind : uint8_t { Soot, Moth, Stone, Shade /* nur in Nyxars Halle */, Count };
enum class MobSt : uint8_t { Rise, Roam, Chase, Windup, Strike, Recover, Stagger, Fade, Count };
struct MobDef { const char* key; const char* name; float hp, r, h, speed, sight, reach, windup, strike, recover; float bite; };
AETHERIACORE_API const MobDef& mobDef(MobKind k);
struct Mob {
	uint8_t id = 0; MobKind kind = MobKind::Soot; MobSt st = MobSt::Rise; V3 p, v, aim, home; float yaw = 0, hp = 3, t = 0, slow = 0, flash = 9, phase = 0, cool = 0, stuck = 0, steer = 0; int target = -1; bool bit = false, ground = true, lured = false;
	V3 np, nv; float nyaw = 0, age = 0; // Gast: letzte Meldung
	V3 mid() const { return p + V3{0, 0, kind == MobKind::Moth ? 0.f : mobDef(kind).h * .5f}; }
	float wound() const { return 1 - sat(hp / mobDef(kind).hp); }
};
struct Loot { uint8_t id = 0, kind = 0; V3 p, v; float t = 0; };
AETHERIACORE_API const char* lootItem(int kind); // Kennung im Vorrat: Lichtsplitter, Schattenseide, Nachteisen
constexpr int kLootKinds = 3;

// ------------------------------------------------------------------ Gestalt
struct Kit; struct Geo; struct Mesh; constexpr float kBladeTip = 1.03f; // Griffmitte bis Spitze
void bladeGeo(Kit& k, int level); void sheathGeo(Kit& k);
void beastGeo(const Mob& b, float time, V3 look, Geo& out, Mesh& shell); // haengt an; shell: Huelle fuer den Lichtsaum (Farbe je Wesen, uv.x = Zerfall)
void lootGeo(const Loot& l, float time, Geo& out); Col lootCol(int kind);
struct Facts; bool watchSite(float x, float y, float m); std::vector<V3> watchPosts(const World& w); void buildWatch(World& w); void watchWorks(World& w, const Facts& f, Kit& k); // Watch.cpp

} // namespace aether
