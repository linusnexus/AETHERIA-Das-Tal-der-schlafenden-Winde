// Koerpersprache und Skelett der Figuren: was der Koerper ausser Laufen und Schlagen tut, seine Masse, die Bruecke zu den 53 Knochen,
// Waffen in der Hand oder am Koerper und die Spur ihrer Schneide. Reine Darstellung: Zeiten und Richtungen kommen von den Regeln.
#pragma once
#include "Aether/Arms.h"
#include "Aether/Body.h"
#include "Aether/Stage.h"

namespace aether {
struct Figure;

// ------------------------------------------------------------------ Koerpersprache
enum class Deed : uint8_t { None, Roll /* Ausweichrolle am Boden */, Thrown /* umgeworfen, bleibt liegen */, Rise /* steht wieder auf */, Daze /* betaeubt */, Drink /* Trank */, Rest /* rastet am Licht */, Take /* hebt auf */, Ride /* sitzt im Sattel */, Cheer /* Siegerhaltung */, Lounge /* ruht sich im Gras aus */, Dress /* Heldenbaukasten */, Count };
struct DeedDef { const char* key; float len /* Sekunden, 0: bis die Regel sie beendet */, leave /* so lange dauert das Ende, siehe Play::out */; bool whole /* ganzer Koerper; sonst laufen die Beine weiter */; };
AETHERIACORE_API const DeedDef& deedDef(Deed d);
enum class Piece : uint8_t { All, Head, Chest, Hands, Legs, Feet, Back, Weapon, Count }; // im Baukasten gezeigtes Teil
enum class Ride : uint8_t { Halt, Walk, Trot, Gallop, Glide /* fliegendes Tier */ };

struct Play { // alle Zeiten in Sekunden seit Beginn; 9 heisst lange vorbei
	Deed deed = Deed::None; float t = 0;
	float out = -1;                        // Dauerhaltungen: Sekunden seit dem Ende, < 0 laeuft noch. Erst nach deedDef(...).leave auf None stellen, dann steht die Figur schoen auf
	V3 dir{1, 0, 0};                       // Welt: wohin Rolle und Sturz gehen
	V3 at; bool atOn = false;              // Welt: Licht, Fundstueck, Sitzflaeche des Sattels
	// Abwehr
	bool guard = false; float block = 9; int blockK = 1; // Block gehalten; letzter Treffer auf den Block, 1 leicht 2 schwer
	float parry = 9, parried = 9;          // Parade begonnen, Parade gelungen
	// Treffer
	float hit = 9; int hitK = 1; V3 push{-1, 0, 0}; // letzter Treffer: 1 zuckt, 2 taumelt; push Welt: Richtung des Stosses
	float tired = 0;                       // 0..1 ausser Atem
	Piece piece = Piece::All; float pieceT = 9; // Umziehen: gezeigtes Teil und seit wann
	Ride ride = Ride::Halt; float gait = 0; // Reiten: Gang des Tiers, seine Schrittphase 0..1
};

// ------------------------------------------------------------------ Masse
struct Measure { // Skelett in Metern bei look.h = 1. Vorgabe ist die alte Figur
	bool fitted = false;                   // aus einem BodyFit: Wirbel, Schultern und Haende folgen dem neuen Koerper
	V3 up[5] = {{0, 0, .10f}, {0, 0, 0}, {0, 0, .13f}, {0, 0, .255f}, {0, 0, .08f}}; // Becken -> Wirbel 1 -> 2 -> 3 -> Hals -> Kopf, in Ruhe
	V3 shoulder{-.005f, .140f, .186f}, clav{0, .020f, .16f}, hipJ{0, .088f, -.02f}; // von Wirbel 3 zu Schulter und Schluesselbein, vom Becken zur Huefte; +y rechts
	float thigh = .415f, shin = .395f, ankle = .07f, upArm = .268f, foreArm = .238f, palm = .075f, ball = .105f, heel = .055f, toes = .075f;
	float hipUp() const { return thigh + shin + ankle - hipJ.z; }                   // Beckengelenk ueber dem Boden bei gestreckten Beinen
};
AETHERIACORE_API Measure measureOf(const BodyFit& f, float& h); // h: Groesse gegen die alte Figur, gehoert in Look::h

// ------------------------------------------------------------------ Bruecke zum neuen Koerper
AETHERIACORE_API void fitFigure(Figure& f, const BodyFit& fit);                                                  // einmal, wenn der Koerper gemischt ist: Glieder und Schritt passen sich an
AETHERIACORE_API void figureBones(const Figure& f, const BodyFit& fit, const Face& face, std::vector<Xf>& out);  // 53 Lagen in der Welt; danach bodyPose fuer Helfer und Gesicht
AETHERIACORE_API Face figureFace(const Figure& f);                                                               // Mimik dieses Bildes

// ------------------------------------------------------------------ Waffen an der Figur
AETHERIACORE_API void takeArm(Figure& f, Arm a);                                    // Waffenart wechseln: Griffe, Grundhaltung, Halteplaetze
AETHERIACORE_API Xf holsterAt(const Figure& f, const Grip& g);                      // Lage am Koerper
AETHERIACORE_API Xf weaponAt(const Figure& f, int hand);                            // Lage der Waffe dieser Hand: in der Faust, am Halteplatz oder dazwischen
AETHERIACORE_API bool bladeAt(const Figure& f, int hand, V3& root, V3& tip);        // Klinge in der Welt; false: leere Hand oder die Waffe steckt

struct AETHERIACORE_API BladeTrail { // Spur der echten Schneide: Fuss und Spitze je Bild, dazwischen auf der Schraubbahn fein unterteilt
	struct Cut { V3 root, tip; float t = 0 /* Alter */, u = 0 /* Weg der Spitze in Metern */; bool first = false; /* hier beginnt ein neuer Zug */ };
	std::vector<Cut> cuts; float life = .24f, step = .06f; // step: rad zwischen zwei Querschnitten
	void tick(const Figure& f, int hand, bool on, float dt, float still = 1); // on: die Schneide zieht; still: im Trefferstopp steht auch die Spur fast still
	std::vector<std::vector<StripV>> strips(Col head, Col tail, float inner = .15f, float outer = 0) const; // je Zug ein Band. inner: ab diesem Anteil der Klinge, outer: Meter ueber die Spitze hinaus
	void clear() { cuts.clear(); had = false; }
private:
	Xf last; float r0 = 0, r1 = 0; bool had = false; void add(V3 root, V3 tip, float age, bool first);
};
} // namespace aether
