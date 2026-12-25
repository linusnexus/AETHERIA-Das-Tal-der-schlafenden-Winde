// Dornenwald: schwuele, gruene Luft, am Abend Rosenholz. Bluetenstaub am Tag, nachts leuchtet er.
#include "Regions.h"

namespace aether {
static Weather2 dornWeather(const Clime& c) {
	Weather2 w; const float veil = smooth(.34f, .74f, patches(c, 90, {.9f, .7f}, 51)); w.spores = sat(.28f + .72f * veil); const Spell s = spell(c, 52, 660, 95, 12, 35); w.rain = .75f * s.now; w.warn = s.warn; w.fog = .22f * veil * (1 - .6f * c.day); w.gust = .08f + .25f * s.now; w.cloud = .36f + .5f * s.now; return w;
}
const RegionBook& regionDorn() {
	static const RegionBook b = [] {
		RegionBook r{{"dorn", "Dornenwald", "Alles blüht, und nichts davon ist für dich gemeint.", Land::Dorn, 20, 30, "glocke.3", "Der Felsweg nach Süden bleibt zu, bis die dritte Glocke spricht. Sie hängt im Klangturm und ziert sich."}, {}, dornWeather,
			{{"dorf.dorn", "Rosenried", "", 20}, {"unk", "Der Laternenteich", "Jemand zündet hier jeden Abend die Laternen an. Jemand Nasses.", 25}, {"hecke", "Der verwachsene Garten", "Die Kanten sind frisch geschnitten. Die Scheren auch.", 27}, {"ysra", "Der Rosenkessel", "Eine einzige Rose. Sie hat ein Tal für sich.", 29},
			 {"dorn.lager1", "Lager im Hohlweg", "", 20}, {"dorn.lager2", "Lager hinter der Schlehe", "", 22}, {"dorn.lager3", "Lager im Brombeerkessel", "", 25}, {"dorn.lager4", "Lager am Wurzeltor", "", 28}, {"dorn.riss", "Der Riss im Rosenstock", "Zwischen zwei Dornen klafft ein Spalt. Er zieht Luft.", 27},
			 {"dorn.rast1", "Rastlicht am Teichweg", "", 0}, {"dorn.rast2", "Rastlicht am Gartentor", "", 0}, {"dorn.rast3", "Rastlicht über dem Kessel", "", 0}, {"dorn.rast4", "Rastlicht unter dem Weissdorn", "", 0}, {"dorn.rast5", "Rastlicht ohne Dornen", "", 0}}};
		r.air[0] = over(0, {.24f, .36f, .43f}, {.90f, .75f, .68f}, {2.05f, 1.38f, .92f}, 1.7f, .42f, {.86f, .77f, .74f}); r.air[1] = over(1, {.125f, .305f, .43f}, {.62f, .75f, .60f}, {2.10f, 1.92f, 1.12f}, 1.5f, .10f, {.74f, .80f, .64f});
		r.air[2] = over(2, {.23f, .17f, .37f}, {1.06f, .52f, .50f}, {2.42f, 1.04f, .66f}, 1.6f, .28f, {.94f, .62f, .60f}); r.air[3] = over(3, {.013f, .020f, .047f}, {.062f, .066f, .112f}, {.17f, .21f, .33f}, 1.5f, .45f, {.13f, .13f, .17f});
		for (int k = 0; k < 4; ++k) { r.air[k].sat = 1.05f; r.air[k].wind = .6f; r.air[k].stars = .75f; r.air[k].ground = {.92f, 1.14f, .80f, 1}; r.air[k].mistTop = 5; } r.air[1].grade = {1.f, 1.04f, .92f, .30f}; r.air[2].grade = {1.06f, .96f, 1.f, .30f}; return r; }();
	return b;
}
} // namespace aether
