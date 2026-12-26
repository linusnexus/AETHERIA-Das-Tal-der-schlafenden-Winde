// Versunkene Kueste: weite helle Seeluft, Muschelrosa am Morgen, Tuerkis bei Nacht. Gischt am Wasser, Schauer ziehen vom Meer herein.
#include "Regions.h"

namespace aether {
static Weather2 kuesteWeather(const Clime& c) {
	Weather2 w; w.spray = smooth(15.f, 2.f, c.p.z - kSeaZ) * smooth(-500.f, -680.f, c.p.x) * (.55f + .45f * patches(c, 60, {4, 1}, 31)); // nah am Spiegel und nah am Westmeer
	const Spell s = spell(c, 32, 540, 120, 16, 38); w.rain = .85f * s.now * smooth(.22f, .55f, patches(c, 260, {6, 2}, 33)); w.warn = s.warn; w.gust = .22f + .22f * c.day + .35f * s.now; w.fog = .35f * smooth(.55f, .85f, patches(c, 170, {1.6f, .3f}, 34)) * (1 - .8f * c.day); w.cloud = .30f + .55f * s.now + .15f * s.warn; return w;
}
const RegionBook& regionKueste() {
	static const RegionBook b = [] {
		RegionBook r{{"kueste", "Versunkene Küste", "Bei Ebbe sieht man die Dächer. Bei Flut grüssen nur die Schornsteine.", Land::Kueste, 10, 20, "glocke.1", "Dieser Sturm hört auf keinen Ruf, nur auf Glocken. Die im ersten Turm hat lange geschwiegen."}, {}, kuesteWeather,
			{{"dorf.kueste", "Ebbe", "", 10}, {"ormund", "Die Glockenbank", "Eine Sandbank, die zur vollen Stunde schlägt.", 96}, {"glimmrachen", "Die Nebelbucht", "Draussen auf dem Wasser brennt ein Licht. Es kommt näher, wenn man winkt.", 18}, {"thalassa", "Der Gezeitentempel", "Zweimal am Tag wäscht das Meer die Stufen. Es ist gründlich.", 20},
			 {"kueste.lager1", "Lager hinter dem Tor", "", 10}, {"kueste.lager2", "Lager an der Südrampe", "", 12}, {"kueste.lager3", "Lager auf den Salzwiesen", "", 14}, {"kueste.lager4", "Lager im Strandhafer", "", 17}, {"kueste.riss", "Der Riss im Schiffsbauch", "Das Schiff liegt auf dem Trockenen. Innen rauscht es.", 18},
			 {"kueste.rast1", "Rastlicht an der Glockenbank", "", 0}, {"kueste.rast2", "Rastlicht über der Bucht", "", 0}, {"kueste.rast3", "Rastlicht am Tempelweg", "", 0}, {"kueste.rast4", "Rastlicht bei den Reusen", "", 0}, {"kueste.rast5", "Rastlicht im Windschatten", "", 0}}};
		r.air[0] = over(0, {.27f, .43f, .63f}, {1.00f, .78f, .72f}, {2.35f, 1.54f, 1.08f}, 1.35f, .32f, {.94f, .86f, .84f}); r.air[1] = over(1, {.075f, .32f, .60f}, {.70f, .89f, .92f}, {2.36f, 2.06f, 1.64f}, 1.0f, .06f, {.86f, .92f, .94f});
		r.air[2] = over(2, {.16f, .23f, .50f}, {1.12f, .66f, .48f}, {2.60f, 1.28f, .66f}, 1.25f, .16f, {.98f, .74f, .62f}); r.air[3] = over(3, {.007f, .026f, .068f}, {.040f, .108f, .155f}, {.20f, .32f, .46f}, 1.2f, .30f, {.12f, .19f, .24f});
		for (int k = 0; k < 4; ++k) { r.air[k].sat = 1.05f; r.air[k].wind = 1.25f; r.air[k].stars = 1.15f; r.air[k].ground = {.98f, 1.02f, 1.06f, 1}; r.air[k].mistTop = 5; } r.air[0].grade = {1.05f, .98f, .99f, .30f}; r.air[3].grade = {.90f, 1.03f, 1.05f, .30f}; return r; }();
	return b;
}
} // namespace aether
