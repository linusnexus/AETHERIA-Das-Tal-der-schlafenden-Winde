// Treffer in beide Richtungen. Waffen, Hueter und Wesen kennen einander nicht, sie reden nur in diesen Worten:
//   Foe  ein angreifbares Stueck eines Ziels     Hit   ein Treffer einer Figur darauf
//   Bite ein Treffer an einer Figur              Took  was sie daraus gemacht hat
// Wer angreifbar ist, meldet sich in Game::foes. Game::strike und Game::bite verrechnen Stufe, Schwachstelle, Ausweichen und Abwehr.
#pragma once
#include "Aether/Math.h"
#include <cstdint>

namespace aether {

enum class Elem : uint8_t { None, Light, Ember, Frost, Storm, Thorn, Tide, Count };                              // ohne, Licht, Glut, Frost, Sturm, Dorn, Flut
enum class Arm : uint8_t { Sword, Great, Twin, Spear, Hammer, Bow, Staff, Scythe, Axe /* Streitaxt */, Rings /* Mondringe */, Crossbow /* Armbrust */, Claws /* Klauen */, Chain /* Kettensichel */, Shield /* Schwert und Schild */, Count }; // die vierzehn Waffenarten. Nur hinten anhaengen: die Nummer steckt in Zuegen und Netztexten
enum class Blow : uint8_t { L1, L2, L3, L4, L5, Heavy, Charged, Sprint, Leap, Roll, F1, F2, F3, Count };        // Zuege einer Waffe; F1 bis F3: Fertigkeiten
enum class FoeKind : uint8_t { Mob, Nyxar, Aurelion, Beast, Warden, Camp, Puppet, Count };

struct Foe {
	FoeKind kind = FoeKind::Mob; uint16_t id = 0; // zusammen eindeutig je Ziel; grosse Gegner melden mehrere Stuecke mit derselben id
	uint8_t part = 0; int idx = 0;                // part: Stueck (0 Leib), idx: Platz in der Liste des Besitzers
	V3 a, b; float r = .4f;                       // Kapsel in Weltkoordinaten
	int level = 0;                                // 0: ohne Stufe, Treffer zaehlen roh wie frueher
	float mul = 1;                                // Faktor des Stuecks: Schwachstelle > 1, Panzer < 1
	bool big = false, lock = true;                // big: laesst sich nicht stossen; lock: Zielerfassung haelt dieses Stueck
	uint32_t key() const { return uint32_t(kind) << 16 | id; } V3 mid() const { return (a + b) * .5f; }
	V3 near(V3 q) const { const V3 d = b - a; const float l = dot(d, d); return a + d * (l > 1e-6f ? sat(dot(q - a, d) / l) : 0.f); } // naechster Punkt der Achse
	float gap(V3 q) const { return dist(near(q), q) - r; }                                                                             // Abstand zur Oberflaeche
};
struct Hit {
	int pl = -1; float raw = 1 /* Schaden, 1 = erster Hieb der alten Klinge */, stagger = 1 /* Standschaden */, push = 3.5f, build = 0 /* Aufbau des Elements */;
	Elem elem = Elem::None; Arm arm = Arm::Sword; Blow blow = Blow::L1; bool crit = false, far = false; /* Geschoss oder Welle */ V3 at, dir{1, 0, 0};
};
struct Bite {
	float n = 1 /* Lichter, gemessen an einer Figur gleicher Stufe */, push = 5, build = 0; int level = 0; /* 0: ohne Stufe */ Elem elem = Elem::None;
	V3 at, dir{1, 0, 0}; bool dodge = true, block = true, parry = true; /* false: diese Antwort hilft nicht */ FoeKind kind = FoeKind::Mob; uint16_t from = 0;
};
enum class Took : uint8_t { None /* liegt schon oder hat Schonzeit */, Dodged, Blocked, Parried, Hurt, Down };

} // namespace aether
