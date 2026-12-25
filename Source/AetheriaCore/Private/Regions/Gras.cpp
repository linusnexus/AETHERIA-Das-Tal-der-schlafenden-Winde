// Grasmeer: ein Himmel, der groesser ist als das Land. Boeenfronten laufen als Wellen durch das Gras und tragen den Gleiter.
#include "Regions.h"

namespace aether {
static Weather2 grasWeather(const Clime& c) {
	Weather2 w; const V2 d{.93f, .367f}; const double L = 420, s = double(c.p.x * d.x + c.p.y * d.y) + 26.0 * std::sin(double(c.p.x) * -.011 + double(c.p.y) * .023) - 15.0 * c.t; // Front mit gewellter Kante, 15 m/s, alle 28 s eine
	const double q = std::floor(s / L); const float ahead = float(s - q * L) /* so weit ist die naechste Front noch weg */, back = float(L) - ahead; /* so weit ist die letzte vorbei */ auto force = [&](double n) { return (.45f + .55f * hash2(int(std::fmod(n, 65536.0)), int(c.seed & 1023u), 41)) * mix(.55f, 1.f, c.day); };
	w.gust = sat(.16f + .9f * force(q + 1) * smooth(0.f, 18.f, back) * smooth(150.f, 24.f, back)); w.warn = force(q) * smooth(60.f, 14.f, ahead) * smooth(0.f, 6.f, ahead);
	w.spores = (.20f + .45f * w.gust) * mix(.35f, 1.f, c.day); const Spell r = spell(c, 42, 760, 110, 20, 45); w.rain = .6f * r.now; w.warn = std::max(w.warn, r.warn); w.cloud = .32f + .5f * r.now + .2f * r.warn; return w;
}
const RegionBook& regionGras() {
	static const RegionBook b = [] {
		RegionBook r{{"gras", "Grasmeer", "So weit, dass der Wind unterwegs müde wird und sich hinsetzt.", Land::Gras, 14, 24, "glocke.1", "Hinter dem Sturm liegt das Grasmeer. Läutet die Glocke im ersten Turm, macht er auf."}, {}, grasWeather,
			{{"dorf.gras", "Windhalm", "", 14}, {"halmar", "Die offene Steppe", "Das Gras ist im Kreis niedergetreten. Der Kreis ist sehr gross.", 19}, {"hortulan", "Die Kornkammer", "Drei Riegel aussen. Der vierte ist innen.", 21}, {"strohkoenig", "Der Galgenhügel", "Einen Galgen gab es hier nie. Nur den Namen und den Mann aus Stroh.", 24},
			 {"gras.lager1", "Lager am Grenzstein", "", 14}, {"gras.lager2", "Lager im Windschatten", "", 16}, {"gras.lager3", "Lager bei den Heuhaufen", "", 19}, {"gras.lager4", "Lager am trockenen Brunnen", "", 22}, {"gras.riss", "Der Riss im Hünengrab", "Der Stein davor wurde von innen verschoben.", 22},
			 {"gras.rast1", "Rastlicht am Feldrain", "", 0}, {"gras.rast2", "Rastlicht auf der Kuppe", "", 0}, {"gras.rast3", "Rastlicht unter den Krähen", "", 0}, {"gras.rast4", "Rastlicht am Windhöcker", "", 0}, {"gras.rast5", "Rastlicht im hohen Halm", "", 0}}};
		r.air[0] = over(0, {.22f, .39f, .63f}, {1.00f, .85f, .60f}, {2.48f, 1.70f, .96f}, .95f, .30f, {.96f, .88f, .70f}); r.air[1] = over(1, {.066f, .265f, .65f}, {.66f, .83f, .92f}, {2.42f, 2.02f, 1.42f}, .72f, 0, {.9f, .9f, .84f});
		r.air[2] = over(2, {.21f, .21f, .47f}, {1.22f, .70f, .32f}, {2.80f, 1.42f, .56f}, .90f, .08f, {1.f, .78f, .50f}); r.air[3] = over(3, {.010f, .018f, .082f}, {.050f, .072f, .175f}, {.17f, .25f, .46f}, .8f, .12f, {.12f, .15f, .22f});
		for (int k = 0; k < 4; ++k) { r.air[k].sat = 1.06f; r.air[k].wind = 1.55f; r.air[k].stars = 1.5f; r.air[k].contrast = 1.03f; r.air[k].ground = {1.10f, 1.03f, .84f, 1}; r.air[k].mistTop = 3; } r.air[2].grade = {1.06f, 1.f, .88f, .35f}; r.air[0].grade = {1.04f, 1.01f, .93f, .25f}; return r; }();
	return b;
}
} // namespace aether
