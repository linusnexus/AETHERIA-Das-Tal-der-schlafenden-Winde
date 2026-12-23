// Acht Faehigkeiten: gemeinsame Daten, ein Ablauf (Ausholen -> Wirken -> Ausklang), Wirkung ueber Welteigenschaften.
#pragma once
#include "Aether/Mover.h"

namespace aether {

enum class Power : uint8_t { Wind, Water, Root, Frost, Thread, Stone, Ember, Echo, Count };
struct PowerDef {
	Power id; const char* key; const char* name; const char* hint; const char* learn;
	float range, windup, active, recover; bool hold; float stamina; Col col;
};
AETHERIACORE_API const PowerDef& powerDef(Power p);

struct Root { V3 a, b, n; float t = 0; };          // lebende Bruecke / Kletterpflanze, t = Alter
struct Ice { V3 p; Quat q; float r = 1, life = 14, age = 0; bool cracked = false; };
struct StoneUp { V3 p; float yaw = 0, h = 0, top = 2.2f; float t = 0; };
struct Wet { V3 p; float r = 1, k = 1; };           // nasse Stelle: k trocknet ab
struct Moths { V3 home; int player = -1; float t = 0; std::string lamp; };
struct Echo { V3 p; float t = 0; };

enum class Cast : uint8_t { Idle, Windup, Active, Recover };
struct CastState {
	Power sel = Power::Water; Power cur = Power::Water; Cast st = Cast::Idle; float t = 0;
	V3 target, tn{0, 0, 1}, source; bool valid = false; std::string why;
	float water = 0;                                 // gehaltene Wassermenge 0..1
	V3 stream[14]; bool streamOn = false;            // Wasserband Quelle -> Hand -> Ziel
	V3 anchor; float rope = 0; bool swinging = false; int hook = -1; V3 hookAt; /* Anker an etwas Beweglichem: 0/1 Gondel, 2 Schlitten, 3 + Strecke Himmelsband */ V3 lastFrost; int moths = 0;
	V3 arc[10]; double arcTime = -99;                // letzter Wasserbogen: kann zur Eisrampe gefrieren
};

AETHERIACORE_API void waterStream(CastState& c, const Mover& m, bool source); // Form des Wasserbands aus Quelle, Hand und Ziel

} // namespace aether
