// Aschelande: Schwefel und Glut. Die Sonne ist eine matte Scheibe, nachts leuchtet der Horizont von unten.
#include "Regions.h"

namespace aether {
static Weather2 ascheWeather(const Clime& c) {
	Weather2 w; const Spell s = spell(c, 81, 520, 140, 20, 45); w.ash = sat(.26f + .22f * patches(c, 180, {1.6f, .6f}, 82) + .60f * s.now); w.warn = s.warn; w.gust = .14f + .30f * s.now; w.fog = .20f * s.now; w.spores = .10f + .16f * (1 - c.day) + .12f * s.now; w.cloud = .62f + .3f * s.now; return w; // spores: Glutfunken
}
const RegionBook& regionAsche() {
	static const RegionBook b = [] {
		RegionBook r{{"asche", "Aschelande", "Der Boden ist noch warm. Niemand weiss wovon, und niemand bückt sich, um zu fragen.", Land::Asche, 44, 54, "skerrin.besiegt firnvater.besiegt", "Zwei halten diese Glut im Zaum, ohne es zu wissen: Skerrin auf dem Grat und der Firnvater im Eis. Erst wenn beide ruhen, legt sich der Sturm."}, {}, ascheWeather,
			{{"dorf.asche", "Aschbrunn", "", 44}, {"schlacke", "Die Glutsee", "Etwas zieht unter der Kruste seine Bahnen. Man sieht es am Leuchten.", 49}, {"aschenbraut", "Die verbrannte Kapelle", "Gedeckt für hundert Gäste. Alle Teller sind voller Asche.", 52}, {"vharok", "Der Krater", "Unten schlägt jemand auf Eisen. Er hat keine Kundschaft.", 55},
			 {"asche.lager1", "Lager auf der Schlackenstufe", "", 44}, {"asche.lager2", "Lager an der Südrinne", "", 46}, {"asche.lager3", "Lager im Basaltwald", "", 50}, {"asche.lager4", "Lager am Schwefelloch", "", 53}, {"asche.riss", "Der Riss im Schlot", "Es zieht nach unten. Rauch macht das sonst nie.", 52},
			 {"asche.rast1", "Rastlicht am Glutufer", "", 0}, {"asche.rast2", "Rastlicht am Kirchweg", "", 0}, {"asche.rast3", "Rastlicht am Kraterrand", "", 0}, {"asche.rast4", "Rastlicht auf kaltem Stein", "", 0}, {"asche.rast5", "Rastlicht im Aschenregen", "", 0}}};
		r.air[0] = over(0, {.165f, .150f, .165f}, {.70f, .49f, .34f}, {1.60f, .92f, .50f}, 2.2f, .36f, {.52f, .42f, .36f}); r.air[1] = over(1, {.200f, .185f, .190f}, {.60f, .48f, .38f}, {1.55f, 1.20f, .80f}, 2.0f, .16f, {.52f, .46f, .42f});
		r.air[2] = over(2, {.125f, .085f, .110f}, {1.04f, .50f, .22f}, {1.98f, .84f, .34f}, 2.1f, .30f, {.72f, .42f, .28f}); r.air[3] = over(3, {.013f, .011f, .016f}, {.170f, .062f, .030f}, {.17f, .155f, .175f}, 1.8f, .40f, {.13f, .075f, .060f});
		for (int k = 0; k < 4; ++k) { r.air[k].sat = .92f; r.air[k].contrast = 1.05f; r.air[k].wind = .85f; r.air[k].stars = .2f; r.air[k].ground = {1.30f, .92f, .74f, 1}; r.air[k].mistTop = 6; } r.air[3].ground = {2.4f, 1.05f, .62f, 1}; r.air[1].grade = {1.05f, .99f, .92f, .35f}; r.air[3].grade = {1.08f, .96f, .92f, .35f}; return r; }();
	return b;
}
} // namespace aether
