// Aschelande: Schwefel und Glut. Die Sonne ist eine matte Scheibe, nachts leuchtet der Horizont von unten.
#include "Regions.h"

namespace aether {
static Weather2 ascheWeather(const Clime& c) {
	Weather2 w; const Spell s = spell(c, 81, 520, 140, 20, 45); w.ash = sat(.34f + .24f * patches(c, 180, {1.6f, .6f}, 82) + .60f * s.now); w.warn = s.warn; w.gust = .14f + .30f * s.now; w.fog = .20f * s.now; /* keine Pollen: hier schwebt nur Asche */ w.cloud = 1.9f + .3f * s.now; /* ueber 1: die Rauchdecke schliesst sich, siehe airAt */ return w;
}
const RegionBook& regionAsche() {
	static const RegionBook b = [] {
		RegionBook r{{"asche", "Aschelande", "Der Boden ist noch warm. Niemand weiss wovon, und niemand bückt sich, um zu fragen.", Land::Asche, 44, 54, "skerrin.besiegt firnvater.besiegt", "Zwei halten diese Glut im Zaum, ohne es zu wissen: Skerrin auf dem Grat und der Firnvater im Eis. Erst wenn beide ruhen, legt sich der Sturm."}, {}, ascheWeather,
			{{"dorf.asche", "Aschbrunn", "", 44}, {"schlacke", "Die Glutsee", "Etwas zieht unter der Kruste seine Bahnen. Man sieht es am Leuchten.", 49}, {"aschenbraut", "Die verbrannte Kapelle", "Gedeckt für hundert Gäste. Alle Teller sind voller Asche.", 52}, {"vharok", "Der Krater", "Unten schlägt jemand auf Eisen. Er hat keine Kundschaft.", 55},
			 {"asche.lager1", "Lager auf der Schlackenstufe", "", 44}, {"asche.lager2", "Lager an der Südrinne", "", 46}, {"asche.lager3", "Lager im Basaltwald", "", 50}, {"asche.lager4", "Lager am Schwefelloch", "", 53}, {"asche.riss", "Der Riss im Schlot", "Es zieht nach unten. Rauch macht das sonst nie.", 52},
			 {"asche.rast1", "Rastlicht am Glutufer", "", 0}, {"asche.rast2", "Rastlicht am Kirchweg", "", 0}, {"asche.rast3", "Rastlicht am Kraterrand", "", 0}, {"asche.rast4", "Rastlicht auf kaltem Stein", "", 0}, {"asche.rast5", "Rastlicht im Aschenregen", "", 0}, {"dorf.orks", "Hauerfels", "", 46}}};
		// Rauch statt Wolken: oben russig, am Saum der Schein der Glut. Der Dunst bleibt duenn genug, dass man den Berg von weitem brennen sieht
		r.air[0] = over(0, {.115f, .086f, .078f}, {.40f, .215f, .105f}, {1.9f, .98f, .46f}, 3.0f, .30f, {.20f, .135f, .10f}); r.air[1] = over(1, {.115f, .092f, .084f}, {.27f, .180f, .122f}, {1.9f, 1.30f, .82f}, 3.3f, .16f, {.19f, .145f, .12f});
		r.air[2] = over(2, {.110f, .066f, .058f}, {.62f, .245f, .080f}, {2.4f, .98f, .35f}, 2.9f, .28f, {.28f, .135f, .075f}); r.air[3] = over(3, {.060f, .038f, .036f}, {.60f, .195f, .055f}, {.34f, .24f, .20f}, 2.3f, .36f, {.085f, .042f, .028f});
		for (int k = 0; k < 4; ++k) { r.air[k].sat = .80f; r.air[k].contrast = 1.12f; r.air[k].wind = .85f; r.air[k].stars = .06f; r.air[k].ground = {1.30f, .92f, .74f, 1}; r.air[k].mistTop = 6; } r.air[3].ground = {2.4f, 1.05f, .62f, 1}; r.air[1].grade = {1.07f, .98f, .88f, .45f}; r.air[3].grade = {1.08f, .96f, .92f, .35f}; return r; }();
	return b;
}
} // namespace aether
