// Die acht Waffenarten: Zuege als Zahlen, Geschosse, Felder, Abwehr, gefuehrte Waffe je Figur. Docs/Ausbau.md Abschnitt 5.
// Jeder Rechner laesst Geschosse und Felder selbst entstehen, sobald ein Zug sein Schlagfenster erreicht. Schaden rechnet nur der Gastgeber.
#pragma once
#include "Aether/Modul.h"

namespace aether {
struct StrikeDef; enum class Strike : uint8_t; enum class Rarity : uint8_t;
AETHERIACORE_API const StrikeDef& blowDef(Strike s);      // Zuege ab kBlowBase
AETHERIACORE_API float glowCost(Strike s);                // Glanz einer Fertigkeit, sonst 0
AETHERIACORE_API float chargeTime(Arm a);                 // so lange halten bis zum geladenen Zug
AETHERIACORE_API float armTip(Arm a);                     // Griffmitte bis Spitze
struct Kit; struct Figure; struct FightState; // Gestalt: ArmBody.cpp
void armGeo(Kit& k, Arm a); void armGlowGeo(Kit& k, Arm a, Rarity r); void armLive(Kit& k, const Figure& f, const FightState& F, Rarity r, float t); V3 bowLimb(float t); // Leib, Licht je Seltenheit, Bewegliches; Punkt am Bogen, t -1 bis 1
constexpr int kSkillLevel[3] = {1, 6, 12};                // Fertigkeiten kommen mit der Stufe

enum class ShotKind : uint8_t { Arrow, Star /* Sternpfeil */, Lance, Orb, Moon /* kehrt zurueck */, Fissure /* laeuft am Boden */, Rock, Light /* Sichel der Klinge */, Count };
struct ArmShot {
	uint32_t id = 0; ShotKind kind = ShotKind::Arrow; int pl = -1; Arm arm = Arm::Bow; Blow blow = Blow::L1; V3 p, v, from; float t = 0, life = 1.6f, r = .22f, dmg = 1, stagger = 1, push = 3, grav = 0, blast = 0 /* Umkreis beim Aufschlag */, turn = 0 /* sucht das Ziel, rad/s */;
	int left = 0 /* so viele Ziele durchschlaegt es noch */; bool back = false, done = false; uint32_t want = 0; std::vector<uint32_t> hit;
};
struct ArmField { // bleibt am Ort und trifft im Takt
	uint32_t id = 0; int pl = -1; Arm arm = Arm::Staff; Blow blow = Blow::F1; V3 p; float r = 3, t = 0, life = 2, every = .25f, next = 0, dmg = .5f, last = 0 /* Schlussschlag */, push = 0 /* < 0 zieht zur Mitte */, wait = 0 /* erst danach */; bool follow = false; int n = 0;
};
enum class ArmNote : uint8_t { Fire, Impact, Burst, Tick, Final, Chain, Block, Parry, Break };
struct ArmCue { uint32_t n = 0; ArmNote note = ArmNote::Fire; int pl = -1; Arm arm = Arm::Sword; Blow blow = Blow::L1; V3 p, d; float k = 1; }; // nur fuer die Anzeige, nummeriert

struct AETHERIACORE_API Arms : Modul {
	static constexpr const char* key = "waffen"; std::vector<ArmShot> shots; std::vector<ArmField> fields; std::vector<ArmCue> cues; uint32_t serial = 0, noted = 0; // cues: die letzten 48
	Arm arm(const Game& g, int pl) const; Elem elem(const Game& g, int pl) const;                           // gefuehrte Art und ihr Element
	const char* why(const Game& g, int pl, Strike s) const;                                                // nullptr: Fertigkeit geht, sonst der Grund
	Took guard(Game& g, int pl, const Bite& b);                                                             // Block und Parade vor dem Treffer; None: nichts abgewehrt
	void release(Game& g, int pl, int step);                                                                // ein Schlagfenster beginnt: Geschosse, Felder
	bool reach(Game& g, int pl, float radius, V3 at, const StrikeDef& d, float mul);                        // Hieb gegen Hueter, Lager und Puppen
	void landed(Game& g, int pl, float dmg);                                                                // ein Zug sass (Sense: Ernte)
	void assist(const Game& g, int pl, bool shot, const StrikeDef& d, V3& dir, float& lunge, bool rush) const; // sanfte Zielhilfe
	V3 aimAt(const Game& g, int pl, float range, uint32_t* who = nullptr) const;                            // Punkt unter dem Zielkreuz, Gegner nahe daran gehen vor
	void tick(Game& g, float dt); void feel(Game& g, const GameEvent& e, int local);
	void note(ArmNote k, int pl, Arm a, Blow b, V3 p, V3 d, float strength = 1);
private:
	float hurt(Game& g, int pl, const Foe& t, float raw, float stagger, float push, Arm a, Blow b, V3 at, V3 dir, bool far); void burst(Game& g, const ArmShot& s, V3 at, float r, float dmg); ArmShot& shot(ShotKind k, int pl, Arm a, Blow b, V3 p, V3 v, float dmg); ArmField& field(int pl, Arm a, Blow b, V3 p, float r, float life, float every, float dmg);
};
} // namespace aether
