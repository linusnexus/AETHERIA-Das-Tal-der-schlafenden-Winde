// Gegner auf einen Blick: Kennung und Ansicht fuer alles, was sich bekaempfen laesst.
// Zielerfassung, Kamera, Schlaghilfe und Anzeige fragen nur hier und wissen nicht, ob ein Schattenwesen oder ein Hueter vor ihnen steht.
#pragma once
#include "Aether/Math.h"
#include <vector>

namespace aether {

struct Game;
enum class FoeKind : uint8_t { None, Mob, Nyxar, Aurelion, Beast, Boss, Count }; // Boss: Hueter aus den Modulen; neue Arten vor Count anhaengen
struct FoeRef { // nicht speichern, nicht ins Netz: Kennungen werden wiederverwendet
	FoeKind k = FoeKind::None; uint8_t id = 0; bool on() const { return k != FoeKind::None; } bool operator==(const FoeRef& o) const { return k == o.k && id == o.id; } bool operator!=(const FoeRef& o) const { return !(*this == o); }
};
struct FoeCam { float dist = 0 /* Mindestabstand der Kamera */, air = 0 /* dazu im Gleitflug */, share = .55f /* so viel der Hoehe geht in die Neigung */, lift = 0, back = 4 /* gegen das Kreiseln aus der Naehe */, lo = -.05f, hi = .42f, follow = 1 /* rasche Zuege: weniger, sonst reisst der Blick mit */; };
struct FoeView {
	V3 p, aim;                                    // Fusspunkt; Punkt fuer Marke, Blick und Wurf
	float r = .5f, h = 1.6f, hp = 1, guard = 0;   // Halbmesser, Hoehe, Leben 0..1, Haltungsschaden 0..1
	int level = 0; bool boss = false, bare = true, over = false; // bare: gerade zu treffen; over: besiegt, aber noch im Raum (die Kamera bleibt weit, fuehrt aber nicht mehr)
	const char* name = ""; FoeCam cam;
};
struct FoeSeen { FoeRef ref; FoeView v; };

// Eine Zeile je System in Private/Foe.cpp. view: falsch, wenn es fort oder verborgen ist. arena: steht p dort, wo die Kamera diesem Gegner von selbst folgt?
struct FoeSource { FoeKind k; bool (*view)(const Game&, uint8_t id, FoeView& out); void (*list)(const Game&, std::vector<uint8_t>& ids); bool (*arena)(const Game&, uint8_t id, V3 p); };
const std::vector<FoeSource>& foeSources();

constexpr float kLockRange = 26, kLockLose = 32, kLockBoss = 60, kLockBossLose = 80, kLockCone = 40 * kPi / 180, kLockBlind = .9f, kLockHop = 14; // kLockHop: so nah springt das Ziel nach einem Sieg weiter

} // namespace aether
