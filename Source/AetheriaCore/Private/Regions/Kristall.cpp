// Kristallabgrund unter Umbrael: kaltes, gebrochenes Licht. Den Ort baut eine spaetere Welle.
#include "Regions.h"

namespace aether {
const RegionBook& regionKristall() {
	static const RegionBook b = [] {
		RegionBook r{{"kristall", "Kristallabgrund", "Jedes Licht, das hier hineinfällt, kommt in sieben Teilen zurück.", Land::Count, 64, 70, "vharok.besiegt orun.besiegt", "Der Rahmen ist blind. Erst wenn Vharok und Orun ruhen, fällt wieder Licht hinein."}, {}, [](const Clime& c) { Weather2 w; w.spores = .35f + .3f * patches(c, 60, {.4f, .3f}, 111); return w; }, {{"prismahydra", "Der Prismengrund", "Fünf Schatten, ein Leib. Zählen hilft nicht.", 70}}};
		for (RegionAir& a : r.air) { a.zenith = {.70f, 1.20f, 1.55f, 1}; a.horizon = {.80f, 1.35f, 1.50f, 1}; a.ground = {.80f, 1.25f, 1.40f, 1}; a.haze = .55f; a.contrast = 1.12f; a.sat = 1.12f; a.mistC = {.10f, .22f, .30f, 1}; a.mist = .2f; a.grade = {.92f, 1.04f, 1.10f, .35f}; } return r; }();
	return b;
}
} // namespace aether
