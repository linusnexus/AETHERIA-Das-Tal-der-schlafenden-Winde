// Frostgipfel: blasses Licht, blaue Schatten, Nordlicht. Es rieselt immer ein wenig; ein Schneetreiben kuendigt sich mit Wind an.
#include "Regions.h"

namespace aether {
static Weather2 frostWeather(const Clime& c) {
	Weather2 w; const Spell s = spell(c, 71, 590, 150, 22, 50); w.snow = sat(.20f + .16f * patches(c, 160, {2, 1}, 72) + .80f * s.now); w.warn = s.warn; w.gust = sat(.18f + .20f * s.warn + .72f * s.now); w.fog = .55f * s.now; w.cloud = .34f + .2f * s.warn + .5f * s.now; return w;
}
const RegionBook& regionFrost() {
	static const RegionBook b = [] {
		RegionBook r{{"frost", "Frostgipfel", "Hier oben friert sogar das Echo. Im Frühling kommt alles auf einmal zurück.", Land::Frost, 36, 46, "faden.ende", "Der Norden wartet. Erst muss der Faden seine Antwort haben."}, {}, frostWeather,
			{{"dorf.frost", "Winterruh", "", 36}, {"reif", "Der gefrorene See", "Zwei Spuren im Schnee, immer gleich weit voneinander.", 42}, {"frostine", "Das Eistheater", "Alle Plätze sind frei. Die Vorstellung läuft seit neunzig Wintern.", 44}, {"firnvater", "Der Gletscherkessel", "Der Gletscher atmet. Langsam, aber er atmet.", 47},
			 {"frost.lager1", "Lager am Aufstieg", "", 36}, {"frost.lager2", "Lager im Lawinenschutz", "", 38}, {"frost.lager3", "Lager auf der Moräne", "", 42}, {"frost.lager4", "Lager an der Eisachquelle", "", 41}, {"frost.riss", "Der Riss in der Gletscherspalte", "Unten ist es wärmer als oben. Das ist kein gutes Zeichen.", 44},
			 {"frost.rast1", "Rastlicht am Seeufer", "", 0}, {"frost.rast2", "Rastlicht am Bühneneingang", "", 0}, {"frost.rast3", "Rastlicht unter dem Firn", "", 0}, {"frost.rast4", "Rastlicht im Schneeloch", "", 0}, {"frost.rast5", "Rastlicht am kalten Stein", "", 0}, {"dorf.zwerge", "Hallgrund", "", 42}}};
		r.air[0] = over(0, {.29f, .44f, .65f}, {1.00f, .89f, .88f}, {2.35f, 1.64f, 1.18f}, 1.25f, .26f, {.92f, .94f, .98f}); r.air[1] = over(1, {.155f, .36f, .64f}, {.82f, .92f, .98f}, {2.24f, 2.12f, 1.98f}, 1.1f, .06f, {.92f, .96f, 1.f});
		r.air[2] = over(2, {.155f, .205f, .46f}, {.98f, .69f, .72f}, {2.34f, 1.22f, .88f}, 1.15f, .14f, {.90f, .76f, .82f}); r.air[3] = over(3, {.006f, .023f, .062f}, {.034f, .112f, .165f}, {.24f, .36f, .56f}, 1.0f, .24f, {.13f, .22f, .30f});
		for (int k = 0; k < 4; ++k) { r.air[k].sat = .92f; r.air[k].contrast = 1.03f; r.air[k].wind = 1.1f; r.air[k].stars = 1.7f; r.air[k].ground = {1.06f, 1.12f, 1.22f, 1}; r.air[k].mistTop = 3; } r.air[1].grade = {.96f, 1.f, 1.06f, .30f}; r.air[3].grade = {.90f, 1.02f, 1.10f, .35f}; return r; }();
	return b;
}
} // namespace aether
