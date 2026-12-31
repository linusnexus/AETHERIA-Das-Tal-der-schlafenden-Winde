// Nachtwache: Schwert, Fertigkeiten, Nachtwesen und ihre Beute.
// Nachts kommen Wesen aus Schatten, die Licht gefressen haben. Ein Hieb schlaegt es wieder heraus, und was uebrig bleibt, laesst sich brauchen.
#pragma once
#include "Aether/Hurt.h"
#include "Aether/Mover.h"

namespace aether {

// ------------------------------------------------------------------ Hiebe
enum class Strike : uint8_t { None, Cut1, Cut2, Cut3, Thrust /* aus dem Windsprung */, Spin /* gehalten */, Plunge /* aus der Luft */, Wave /* voller Glanz */, Count };
constexpr int kBlowBase = 16; // ab hier die Zuege der Waffenarten: 16 + Art * 13 + Blow. Die alte Klinge behaelt ihre Hiebe und bekommt neue dazu
enum class Reach : uint8_t { Sweep /* Sektor */, Line /* schmal */, Slam /* Kreis vor der Figur */, Shot /* nur Geschosse und Felder */, Drop /* aus der Luft bis zum Boden */, Rush /* reisst die Figur mit */ };
enum class Motion : uint8_t { None, Right /* von rechts nach links */, Left, Over /* von oben */, Under /* von unten */, Stab, StabHigh, Spin, SpinBack, Cross /* beide zugleich */, Slam, Draw, DrawHigh /* in den Himmel */, Cast, Raise, Plant /* Stab in den Boden */, Drop, Reap /* weit ziehen */,
	Throw /* rechter Ring */, ThrowLeft, ThrowBoth, Aim /* Armbrust an der Schulter */, Hip /* aus der Huefte */, Bash /* Schild voran */, Fling /* Sichel an der Kette geradeaus */, Pounce /* Klauen voran */ };
struct StrikeDef {
	const char* key; const char* name; float windup, active, recover, reach, arc /* halber Winkel */, dmg, push, lunge;
	Reach kind = Reach::Sweep; uint8_t swings = 1 /* so oft trifft der Zug */; float off = 0 /* Mitte vor der Figur */, stam = 0 /* Ausdauer */, stagger = 1 /* Standschaden je Schaden */, stop = .05f /* Trefferpause */; Motion mot = Motion::None;
	int step(float t) const { return t < windup ? -1 : std::min(int(swings) - 1, int((t - windup) / active * float(swings))); }
};
AETHERIACORE_API const StrikeDef& strikeDef(Strike s); AETHERIACORE_API bool strikeValid(int k);
AETHERIACORE_API Strike blowOf(Arm a, Blow b); AETHERIACORE_API Arm armOf(Strike s); AETHERIACORE_API Blow blowKind(Strike s); // blowOf: None, wenn die Waffe den Zug nicht hat
inline bool dropping(Strike s) { return strikeDef(s).kind == Reach::Drop; }
struct FightKeys { bool light = false /* Druck */, lightHeld = false, heavy = false, heavyHeld = false, block = false /* gehalten */; int skill = 0; /* 1 bis 3 */ };
constexpr float kParry = .20f /* so lange nach dem Heben wird pariert */;
constexpr float kTaktVon = .36f, kTaktBis = .66f; // Armbrust: in diesem Teil des Nachladens gedrueckt, geht der naechste Bolzen im Takt (Blow::L5)
constexpr float kLights = 5, kSpinCharge = .42f, kWaveSpeed = 17;

struct FightState {
	Strike cur = Strike::None, last = Strike::None, next = Strike::None; float t = 0, chain = 0, wait = 0, charge = 0, idle = 99; // chain: so lange geht die Folge weiter; wait: vorgemerkter Hieb; charge: Ausholen zum Wirbel
	float light = kLights, glow = 0, calm = 99, safe = 0, hurt = 99, down = 0, freeze = 0; V3 dir{1, 0, 0}; uint8_t count = 0; bool landed = false, home = false, dodged = false; float missT = 0;
	uint32_t hit[16] = {}; int hits = 0; float guard = -1; /* Sekunden seit dem Heben der Waffe, < 0: keine Abwehr */ bool strong = false; /* Ausholen mit der schweren Taste */
	float riposte = 0 /* Schwert und Schild: so lange ist nach einer genauen Parade der Gegenschlag offen */; bool early = false /* Armbrust: beim Nachladen zu frueh gedrueckt, der Takt ist hin */;
	bool busy() const { const StrikeDef& d = strikeDef(cur); return cur != Strike::None && t < d.windup + d.active + d.recover * .55f; }
	bool swinging() const { const StrikeDef& d = strikeDef(cur); return cur != Strike::None && t >= d.windup && t <= d.windup + d.active; }
	bool drawn() const { return cur != Strike::None || charge > 0 || idle < 7; }
	float phase() const { const StrikeDef& d = strikeDef(cur); return t < d.windup ? t / d.windup : t < d.windup + d.active ? 1 + (t - d.windup) / d.active : 2 + std::min(1.f, (t - d.windup - d.active) / d.recover); } // 0..1 Ausholen, 1..2 Schlag, 2..3 Ausklang
	bool seen(uint32_t id) { for (int i = 0; i < hits; ++i) if (hit[i] == id) return true; if (hits < 16) hit[hits++] = id; return false; }
};
struct Crescent { V3 p, d{1, 0, 0}; float t = 0, w = 2.6f, reach = 18, dmg = 3; int pl = -1; bool done = false; uint32_t hit[16] = {}; int hits = 0; }; // Lichtwelle

// ------------------------------------------------------------------ Nachtwesen
enum class MobKind : uint8_t { Soot, Moth, Stone, Shade /* nur in Nyxars Halle */,
	// Nachtwesen der Gebiete, je zwei in der Reihenfolge der Gebiete (nebel, kueste, gras, dorn, glas, frost, asche, uhr, elysara, umbrael), siehe Nightfolk.h. Neue Arten nur hinten anhaengen
	Greifer, Irrschein, Schlurfer, Gischt, Halm, Sichel, Dorn, Ranke, Scherbe, Splitter, Huene, Reif, Schlacke, Glut, Zeiger, Unruh, Zehrer, Raeuber, Spore, Schlund,
	// je drei Arten hinter den Portalen: gerippe, archiv, mond (Fernland.h). Sie warten dort am Weg, auch am Tag
	Rippenlaeufer, Magenegel, Aasmotte, Letterling, Buecherwurm, Loseblatt, Kraterkrebs, Glasreiher, Versteinerter, Count };
constexpr MobKind kNightFirst = MobKind::Greifer;
constexpr MobKind kFernFirst = MobKind::Rippenlaeufer;
enum class MobSt : uint8_t { Rise, Roam, Chase, Windup, Strike, Recover, Stagger, Fade, Count };
enum class MobWay : uint8_t { Hop /* huepft und springt an */, Fly /* kreist und stoesst herab */, Heavy /* schwer, schlaegt auf den Boden */, Dash /* laeuft und schnellt vor */, Spit /* haelt Abstand und wirft */ };
struct MobDef { const char* key; const char* name; float hp, r, h, speed, sight, reach, windup, strike, recover; float bite; MobWay way; };
AETHERIACORE_API const MobDef& mobDef(MobKind k);
AETHERIACORE_API float mobFull(MobKind k, int level); AETHERIACORE_API float mobBite(MobKind k, int level); // Leben in Hieben und Biss in Lichtern: wachsen mit der Stufe; Stufe 0 (Tal) genau wie in der Tabelle
constexpr float kSpitFly = .62f, kSpitR = 1.9f; // so lange fliegt ein Wurf, so weit platzt er
enum MobMal : uint8_t { kMalTurm = 1 /* gehoert zum Turm der Winde: Tageslicht, Laternen und Entfernung vertreiben es nicht, sein Tod zaehlt dort */, kMalGross = 2 /* Gezeichneter: groesser, zaeher, trifft haerter */, kMalFlink = 4 /* Regel «schnelle Gegner» */, kMalZehrt = 8 /* geht auf ein Licht los (home), Figuren lenken es nur aus der Naehe ab */, kMalFern = 16 /* wohnt hinter einem Portal (Fernland.cpp): bleibt am Tag, bleibt in seinem Revier */, kMalRiss = 32 /* gehoert in einen Riss: wie im Turm, sein Tod zaehlt dort */, kMalSchatz = 64 /* Waechter einer vergrabenen Truhe (Schatz.cpp): bleibt, bis er faellt oder niemand mehr da ist */ };
constexpr float kMalMass = 1.8f, kMalLeben = 5.5f, kMalBiss = 1.35f; // Gezeichneter gegen seine Art
AETHERIACORE_API float markSize(uint8_t mark); AETHERIACORE_API float markFull(uint8_t mark, MobKind k, int level); AETHERIACORE_API float markBite(uint8_t mark); // Kopfgeld.cpp: Gesuchte und Anfuehrer sind groesser, zaeher und beissen haerter
struct Mob {
	uint8_t id = 0; MobKind kind = MobKind::Soot; MobSt st = MobSt::Rise; V3 p, v, aim, home; float yaw = 0, hp = 3, t = 0, slow = 0, flash = 9, phase = 0, cool = 0, stuck = 0, steer = 0; int target = -1; bool bit = false, ground = true, lured = false;
	uint8_t lvl = 0; // feste Stufe der Wesen draussen, nach dem Ort ihrer Geburt; 0: waechst mit den Figuren (Tal)
	uint8_t mal = 0; float kraft = 1, biss = 1; // MobMal; Risse ueber Stufe 100: Leben und Biss mal so viel (nur beim Gastgeber)
	uint8_t mark = 0 /* 0 gewoehnlich, sonst ein Gesuchter oder Anfuehrer, siehe Kopfgeld.h */, job = 0 /* Nummer des Auftrags: vergeht nicht am Morgen und nicht in der Ferne */, zug = 0 /* laufender eigener Zug plus 1 */, made = 0; float fest = 0 /* gesammelte Treffer bis zum Wanken */, zorn = 3; /* Sekunden bis zum naechsten eigenen Zug */
	V3 np, nv; float nyaw = 0, age = 0; // Gast: letzte Meldung
	bool gross() const { return mal & kMalGross; } float mass() const { return size(); }
	float size() const { return (mark ? markSize(mark) : 1.f) * (gross() ? kMalMass : 1.f); } float r() const { return mobDef(kind).r * size(); } float h() const { return mobDef(kind).h * size(); }
	float windup() const; /* so lange holt er gerade aus, auch zu einem eigenen Zug (Kopfgeld.cpp) */ MobWay way() const { return mobDef(kind).way; } bool flies() const { return way() == MobWay::Fly; } bool heavy() const { return way() == MobWay::Heavy; }
	V3 mid() const { return p + V3{0, 0, flies() ? 0.f : h() * .5f}; }
	float full() const { return mark ? markFull(mark, kind, lvl) : mobFull(kind, lvl) * kraft * (gross() ? kMalLeben : 1.f); } float harm() const { return mobBite(kind, lvl) * biss * (gross() ? kMalBiss : 1.f) * (mark ? markBite(mark) : 1.f); }
	float wound() const { return 1 - sat(hp / full()); }
	float soft() const { return (heavy() && st == MobSt::Recover) || (mark && st == MobSt::Stagger) ? 1.5f : 1.f; } // so viel geht durch
};
AETHERIACORE_API MobDef mobForm(const Mob& b); // Zeile der Art, fuer Gezeichnete und Flinke umgerechnet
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
