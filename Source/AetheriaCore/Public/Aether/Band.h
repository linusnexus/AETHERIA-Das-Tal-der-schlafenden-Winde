// Das Himmelsband: begehbarer Weg aus geflochtenem Licht zwischen zwei Glockentuermen. Hier nur Lage und Zeitplan, der Zustand steht in Game.
#pragma once
#include "Aether/World.h"

namespace aether {

// Drei Strecken: 0 erster Turm - Laerchenturm, 1 erster Turm - Klangturm, 2 Laerchenturm - Klangturm
struct AETHERIACORE_API BandPath {
	int a = 0, b = 1; float L = 0, ds = 2; std::vector<V3> p; // gleichmaessig in ds Metern
	struct Hit { float s = 0, side = 0, up = 0, d = 1e9f; };  // Lage zum Band: entlang, quer (rechts +), ueber der Flaeche, Abstand
	void make(int from, int to);
	V3 at(float s) const; V3 dir(float s) const; V3 right(float s) const { const V3 d = dir(s); return norm(V3{-d.y, d.x, 0}); }
	float half(float s) const { return mix(.68f, 1.35f, smooth(0, 6.5f, std::min(s, L - s))); } // halbe Breite: schmal an der Webzunge
	Hit near(V3 q) const;
};
inline constexpr float kSledStop = 8.5f, kSledSide = .72f; // Haltestelle des Schlittens: so weit vor der Webzunge, auf der rechten Haelfte. Links bleibt der Weg frei.
AETHERIACORE_API const BandPath& bandPath(int route);
AETHERIACORE_API int bandRouteOf(int from, int to); // -1: gibt es nicht
AETHERIACORE_API int bandShared(int r0, int r1);    // gemeinsamer Turm zweier Strecken

// Zeitplan der Inszenierung in Sekunden. Beim ersten Mal rund sechs Sekunden, spaeter genuegt eine kurze Geste.
struct BandTimes { float grip, answer, pull, cast, meet, carry, end; };
inline BandTimes bandTimes(bool scene) { return scene ? BandTimes{.4f, 1.2f, 2.3f, 2.55f, 4.8f, 4.86f, 6.f} : BandTimes{.18f, .18f, .62f, .8f, 2.5f, 2.56f, 3.2f}; }
AETHERIACORE_API float bandGrow(float t, bool scene); // 0..1: wie weit das Gewebe von beiden Tuermen her reicht, 1 = geschlossen

struct BandState {
	float t = 1e3f; bool scene = false; int who = -1; // Zeit seit Beginn des Webens, erstes Mal, Weber
	float gone = -1;                                  // altes Band: -1 traegt noch, sonst Zeit seit dem Aufloesen
	float sled = 0, wait = 12; int dir = 1, route = -1; bool rolling = false; // Bandschlitten mit Fracht
};

} // namespace aether
