// Das Gerippe: Eintrag des Gebiets, Wetter und Luft. Die Welt baut Gerippe.cpp
#include "Regions.h"

namespace aether {
const RegionBook& regionGerippe() {
	static const RegionBook b = [] {
		RegionBook r{{"gerippe", "Das Gerippe", "Es hat einmal gesungen. Jetzt atmet es nur noch, und auch das aus Gewohnheit.", Land::Count, 32, 38, "halmar.besiegt", "Zwischen den Knochen steht ein Rahmen, und die Steppe drückt das Gras darüber. Solange Halmar jagt, bleibt er zu."}, {}, [](const Clime&) { Weather2 w; w.spores = .5f; w.fog = .12f; return w; }, {{"gallrich", "Der Magen", "Der Tisch ist gedeckt. Für einen, und der eine ist gross.", 34}, {"rippmeister", "Die Werkstatt der Rippen", "Vier Schläge, eine Pause. Er baut noch.", 38}}};
		for (RegionAir& a : r.air) { a.sun = {1.15f, .82f, .58f, 1}; a.zenith = {1.5f, .86f, .60f, 1}; a.horizon = {1.7f, 1.05f, .66f, 1}; a.ground = {1.5f, 1.0f, .7f, 1}; a.haze = .55f; a.wind = .5f; a.sat = 1.04f; a.contrast = 1.08f; a.stars = 0; a.dark = .30f; a.mistC = {.46f, .27f, .17f, 1}; } return r; }();
	return b;
}
} // namespace aether
