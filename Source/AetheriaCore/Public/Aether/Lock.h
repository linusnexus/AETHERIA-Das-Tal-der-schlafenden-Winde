// Zielerfassung: haelt ein Ziel aus Game::foes im Blick. Kamera, Schlaghilfe und Anzeige fragen nur hier.
// Oertlich je Figur: weder im Spielstand noch im Netz.
#pragma once
#include "Aether/Hurt.h"
#include <string>

namespace aether {
struct Game;
struct Lock { bool held = false; FoeKind kind = FoeKind::Mob; uint16_t id = 0; uint8_t part = 0; float lost = 0 /* so lange schon verdeckt */; bool on() const { return held; } };
struct LockView {
	V3 p, aim;                                  // Fusspunkt; Punkt fuer Marke, Blick und Schlag
	float r = .5f, h = 1.6f, hp = 1; int level = 0; bool boss = false, bare = true /* jetzt zu treffen */; const char* name = "";
	float arm = 0 /* Mindestabstand der Kamera */, share = .55f /* so viel der Hoehe geht in die Neigung */, lift = 0, back = 4 /* gegen das Kreiseln aus der Naehe */, lo = -.05f, hi = .42f, follow = 1 /* rasche Zuege: weniger, sonst reisst der Blick mit */;
};
constexpr float kLockRange = 26, kLockLose = 32, kLockBoss = 60, kLockBossLose = 80, kLockCone = 40 * kPi / 180, kLockBlind = .9f, kLockHop = 14; // kLockHop: so nah springt das Ziel nach einem Sieg weiter
AETHERIACORE_API bool lockView(const Game& g, const Lock& l, LockView& out);                          // falsch: fort, besiegt oder verborgen
AETHERIACORE_API Lock lockPick(const Game& g, int pl, V3 eye, V3 look, int side = 0, float far = 0);   // side 0: was der Blickmitte am naechsten liegt, -1/+1: das naechste links oder rechts vom jetzigen Ziel
AETHERIACORE_API bool lockTick(Game& g, int pl, float dt, V3 eye, V3 look);                            // haelt, solange es lebt, nah genug und zu sehen ist; faellt es, springt der Blick zum naechsten in der Naehe
} // namespace aether
