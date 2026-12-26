// Aschelande: Schwefel und Glut. Die Sonne ist eine matte Scheibe, nachts leuchtet der Horizont von unten.
#include "Regions.h"

namespace aether {
static Weather2 ascheWeather(const Clime& c) {
	Weather2 w; const Spell s = spell(c, 81, 520, 140, 20, 45); w.ash = sat(.34f + .24f * patches(c, 180, {1.6f, .6f}, 82) + .60f * s.now); w.warn = s.warn; w.gust = .14f + .30f * s.now; w.fog = .20f * s.now; w.spores = .26f + .18f * (1 - c.day) + .16f * s.now; w.cloud = 1.9f + .3f * s.now; /* ueber 1: die Rauchdecke schliesst sich, siehe airAt */ return w; // spores: Glutfunken
}
const RegionBook& regionAsche() {
	static const RegionBook b = [] {
		RegionBook r{{"asche", "Aschelande", "Der Boden ist noch warm. Niemand weiss wovon, und niemand bückt sich, um zu fragen.", Land::Asche, 44, 54, "skerrin.besiegt firnvater.besiegt", "Zwei halten diese Glut im Zaum, ohne es zu wissen: Skerrin auf dem Grat und der Firnvater im Eis. Erst wenn beide ruhen, legt sich der Sturm."}, {}, ascheWeather,
			{{"dorf.asche", "Aschbrunn", "", 44}, {"schlacke", "Die Glutsee", "Etwas zieht unter der Kruste seine Bahnen. Man sieht es am Leuchten.", 49}, {"aschenbraut", "Die verbrannte Kapelle", "Gedeckt für hundert Gäste. Alle Teller sind voller Asche.", 52}, {"vharok", "Der Krater", "Unten schlägt jemand auf Eisen. Er hat keine Kundschaft.", 55},
			 {"asche.lager1", "Lager auf der Schlackenstufe", "", 44}, {"asche.lager2", "Lager an der Südrinne", "", 46}, {"asche.lager3", "Lager im Basaltwald", "", 50}, {"asche.lager4", "Lager am Schwefelloch", "", 53}, {"asche.riss", "Der Riss im Schlot", "Es zieht nach unten. Rauch macht das sonst nie.", 52},
			 {"asche.rast1", "Rastlicht am Glutufer", "", 0}, {"asche.rast2", "Rastlicht am Kirchweg", "", 0}, {"asche.rast3", "Rastlicht am Kraterrand", "", 0}, {"asche.rast4", "Rastlicht auf kaltem Stein", "", 0}, {"asche.rast5", "Rastlicht im Aschenregen", "", 0}}};
		// Rauch statt Wolken: oben russig, am Saum der Schein der Glut. Der Dunst bleibt duenn genug, dass man den Berg von weitem brennen sieht
		r.air[0] = over(0, {.21f, .165f, .15f}, {.72f, .40f, .20f}, {2.1f, 1.10f, .52f}, 1.15f, .30f, {.30f, .21f, .16f}); r.air[1] = over(1, {.20f, .165f, .15f}, {.47f, .325f, .225f}, {2.1f, 1.45f, .92f}, 1.05f, .14f, {.30f, .235f, .20f});
		r.air[2] = over(2, {.20f, .125f, .11f}, {1.10f, .45f, .15f}, {2.7f, 1.10f, .40f}, 1.1f, .28f, {.42f, .21f, .12f}); r.air[3] = over(3, {.10f, .066f, .062f}, {1.25f, .42f, .125f}, {.34f, .24f, .20f}, 1.05f, .36f, {.12f, .062f, .042f});
		for (int k = 0; k < 4; ++k) { r.air[k].sat = .94f; r.air[k].contrast = 1.12f; r.air[k].wind = .85f; r.air[k].stars = .06f; r.air[k].ground = {1.30f, .92f, .74f, 1}; r.air[k].mistTop = 6; } r.air[3].ground = {2.4f, 1.05f, .62f, 1}; r.air[1].grade = {1.07f, .98f, .88f, .45f}; r.air[3].grade = {1.08f, .96f, .92f, .35f}; return r; }();
	return b;
}
} // namespace aether
