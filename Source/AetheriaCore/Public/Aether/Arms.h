// Die Waffenarten: Zuege als Zahlen, Geschosse, Felder, Abwehr, gefuehrte Waffe je Figur. Docs/Ausbau.md Abschnitt 5.
// Jeder Rechner laesst Geschosse und Felder selbst entstehen, sobald ein Zug sein Schlagfenster erreicht. Schaden rechnet nur der Gastgeber.
#pragma once
#include "Aether/Modul.h"

namespace aether {
struct StrikeDef; enum class Strike : uint8_t; enum class Rarity : uint8_t; enum class Relik : uint8_t;
AETHERIACORE_API const StrikeDef& blowDef(Strike s);      // Zuege ab kBlowBase
AETHERIACORE_API float glowCost(Strike s);                // Glanz einer Fertigkeit, sonst 0
AETHERIACORE_API float chargeTime(Arm a);                 // so lange halten bis zum geladenen Zug
AETHERIACORE_API float armTip(Arm a);                     // Griffmitte bis Spitze
AETHERIACORE_API V3 armAt(Arm a, float k);                // Ort auf der Waffe, 0 Griff bis 1 Spitze. Ringe und Klauen stehen quer zur Faust: ihre Spitze liegt in +Z
constexpr bool armPair(Arm a) { return a == Arm::Twin || a == Arm::Rings || a == Arm::Claws || a == Arm::Shield; } // auch die linke Hand fuehrt ein eigenes Stueck
constexpr bool armFar(Arm a) { return a == Arm::Bow || a == Arm::Staff || a == Arm::Rings || a == Arm::Crossbow; }   // zielt mit dem Fadenkreuz
AETHERIACORE_API float chainOut(const StrikeDef& d, float phase); // Kettensichel: so weit fliegt die Sichel aus der Hand
struct Kit; struct Figure; struct FightState; // Gestalt: ArmBody.cpp
void armGeo(Kit& k, Arm a); void armGlowGeo(Kit& k, Arm a, Rarity r); void armLive(Kit& k, const Figure& f, const FightState& F, Rarity r, float t); V3 bowLimb(float t); void armOffGeo(Kit& k, Arm a); V3 crossLimb(float t); /* Bogenarm der Armbrust, -1 bis 1 */ void armGeoNeu(Kit& k, Arm a); void armGlowGeoNeu(Kit& k, Arm a, Rarity r); void armLiveNeu(Kit& k, const Figure& f, const FightState& F, Rarity r, float t); /* die Arten ab der Streitaxt, ArmBodyNeu.cpp */ void armOffGlowGeo(Kit& k, Arm a, Rarity r); // das Stueck der linken Hand, wo es ein anderes ist (Schild). Leib, Licht je Seltenheit, Bewegliches; Punkt am Bogen, t -1 bis 1
// Boss-Waffen (Items.h RelicDef), Gestalt in RelicBody.cpp. piece: 0 Fuehrungshand, 1 zweite Klinge der Doppelklingen, 2 bewegliches Stueck (dreht, pendelt, schwebt), dessen Lage relicMove relativ zur Waffe liefert
void werkGeo(Kit& k, Relik r, int piece); bool werkMove(Relik r, const FightState& F, float t, Xf& x); /* benannte Einzelwaffen, Werk.cpp */ void relicGeo(Kit& k, Relik r, int piece); bool relicMove(Relik r, const FightState& F, float t, Xf& x); void relicLive(Kit& k, const Figure& f, const FightState& F, Relik r, float t);
constexpr int kSkillLevel[3] = {1, 6, 12};                // Fertigkeiten kommen mit der Stufe

enum class ShotKind : uint8_t { Arrow, Star /* Sternpfeil */, Lance, Orb, Moon /* kehrt zurueck */, Fissure /* laeuft am Boden */, Rock, Light /* Sichel der Klinge */,
	Bolt, Ring /* Bogen hinaus und zurueck */, Hook /* Sichel an der Kette */, Rend /* drei Krallen */, Disc /* geworfener Schild */, Count };
struct ArmShot {
	uint32_t id = 0; ShotKind kind = ShotKind::Arrow; int pl = -1; Arm arm = Arm::Bow; Blow blow = Blow::L1; V3 p, v, from; float t = 0, life = 1.6f, r = .22f, dmg = 1, stagger = 1, push = 3, grav = 0, blast = 0 /* Umkreis beim Aufschlag */, turn = 0 /* sucht das Ziel, rad/s */;
	int left = 0 /* so viele Ziele durchschlaegt es noch */, hops = 0 /* so oft springt es zum naechsten Ziel, dann kehrt es zurueck */; float bend = 0 /* Bogen der Ringe, rad/s */, out = 0 /* so lange fliegt es hinaus, dann kehrt es zurueck */; bool back = false, done = false; uint32_t want = 0; std::vector<uint32_t> hit; uint8_t sig = 0 /* Relik + 1: gehoert zur Signatur einer Boss-Waffe, die Buehne zeichnet es */, part = 0 /* welches Stueck der Signatur */;
};
struct ArmField { // bleibt am Ort und trifft im Takt
	uint32_t id = 0; int pl = -1; Arm arm = Arm::Staff; Blow blow = Blow::F1; V3 p; float r = 3, t = 0, life = 2, every = .25f, next = 0, dmg = .5f, last = 0 /* Schlussschlag */, push = 0 /* < 0 zieht zur Mitte */, wait = 0 /* erst danach */; bool follow = false; int n = 0;
	// Signaturen der Boss-Waffen (Relics.cpp): wandernde, wachsende und drehende Felder
	uint8_t sig = 0, part = 0, mode = 0 /* 0 Scheibe im Takt, 1 Ring: trifft einmal, wen der Rand ueberstreicht, 2 Speichen: trifft, wen eine Speiche ueberstreicht, 3 Schleier, 4 Zeiger, 5 Kegel, 6 Falle, 7 Chor: am Ende um so staerker, je mehr darin stehen, 8 Linie, 9 Kern: am Ende um so staerker, je naeher der Mitte */; V3 v /* wandert am Boden, stoesst in Fahrtrichtung */; float grow = 0 /* Radius je Sekunde */, band = 0 /* Breite des Rings */, ang = 0, spin = 0 /* Speichen, rad/s */, turn = 0 /* > 0: kehrt nach so vielen Sekunden um */, shardDmg = 0; int spokes = 0, shards = 0 /* so viele Splitter fliegen am Ende vom Rand nach aussen */; std::vector<uint32_t> had; float reach = 0 /* Laenge der Linie ab p in Richtung ang (mode 8) */; uint32_t want = 0 /* folgt, solange es wartet, diesem Ziel */;
};
enum class ArmNote : uint8_t { Fire, Impact, Burst, Tick, Final, Chain, Block, Parry, Break, Scar /* eine Kerbe oder Wunde mehr, k: wie viele */, Rend /* sie brechen auf */, Pull /* die Kette zieht, d: zum Ziel */, Ready /* Armbrust gespannt */, Catch /* Ring oder Schild wieder in der Hand */ };
struct ArmScar { uint32_t key = 0; int pl = -1; Arm arm = Arm::Axe; int n = 0; float t = 0; }; // Kerben der Streitaxt und Wunden der Klauen, je Ziel und Figur. Nur der Gastgeber zaehlt sie
constexpr int kNotches = 4, kWounds = 12; constexpr float kScarTime = 6;
struct ArmCue { uint32_t n = 0; ArmNote note = ArmNote::Fire; int pl = -1; Arm arm = Arm::Sword; Blow blow = Blow::L1; V3 p, d; float k = 1; uint8_t sig = 0, part = 0; }; // nur fuer die Anzeige, nummeriert

struct AETHERIACORE_API Arms : Modul {
	static constexpr const char* key = "waffen"; std::vector<ArmShot> shots; std::vector<ArmField> fields; std::vector<ArmCue> cues; std::vector<ArmScar> scars; uint32_t serial = 0, noted = 0; // cues: die letzten 48
	Arm arm(const Game& g, int pl) const; Elem elem(const Game& g, int pl) const;                           // gefuehrte Art und ihr Element
	Relik relic(const Game& g, int pl) const;                                                               // gefuehrte Boss-Waffe mit eigener Signatur, sonst Relik::None
	const char* skillName(const Game& g, int pl, Strike s) const;                                           // Name der Fertigkeit, bei einer Boss-Waffe die Signatur
	const char* why(const Game& g, int pl, Strike s) const;                                                // nullptr: Fertigkeit geht, sonst der Grund
	Took guard(Game& g, int pl, const Bite& b);                                                             // Block und Parade vor dem Treffer; None: nichts abgewehrt
	void release(Game& g, int pl, int step);                                                                // ein Schlagfenster beginnt: Geschosse, Felder
	bool reach(Game& g, int pl, float radius, V3 at, const StrikeDef& d, float mul);                        // Hieb gegen Hueter, Lager und Puppen
	float scar(Game& g, int pl, uint32_t key, Arm a, Blow b, V3 at, float& stagger);                        // Kerben und Wunden: zaehlt weiter, gibt den Zuschlag auf den Schaden
	bool away(int pl, int hand) const;                                                                      // der Ring oder Schild dieser Hand (0 links, 1 rechts) fliegt gerade
	bool walled(const Game& g, int pl) const;                                                               // steht hinter einem Bollwerk
	void landed(Game& g, int pl, float dmg);                                                                // ein Zug sass (Sense: Ernte)
	void assist(const Game& g, int pl, bool shot, const StrikeDef& d, V3& dir, float& lunge, bool rush) const; // sanfte Zielhilfe
	V3 aimAt(const Game& g, int pl, float range, uint32_t* who = nullptr) const;                            // Punkt unter dem Zielkreuz, Gegner nahe daran gehen vor
	void tick(Game& g, float dt); void feel(Game& g, const GameEvent& e, int local);
	void take(Arms&) {}                                                                                     // Abbild des Gastgebers: Geschosse, Felder und Meldungen laufen auf jedem Rechner selbst und bleiben stehen
	void note(ArmNote k, int pl, Arm a, Blow b, V3 p, V3 d, float strength = 1, uint8_t sig = 0, uint8_t part = 0);
private:
	float hurt(Game& g, int pl, const Foe& t, float raw, float stagger, float push, Arm a, Blow b, V3 at, V3 dir, bool far); bool leap(const Game& g, ArmShot& s, uint32_t from, const std::vector<Foe>& list); void burst(Game& g, const ArmShot& s, V3 at, float r, float dmg); ArmShot& shot(ShotKind k, int pl, Arm a, Blow b, V3 p, V3 v, float dmg); ArmField& field(int pl, Arm a, Blow b, V3 p, float r, float life, float every, float dmg); void signature(Game& g, int pl, Relik r, int step); // Relics.cpp
};
} // namespace aether
