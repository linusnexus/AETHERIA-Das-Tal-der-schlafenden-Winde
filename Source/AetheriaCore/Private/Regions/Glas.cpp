// Glasgrat: duenne, klare Luft, fast schwarzblauer Mittag, Morgenrosa auf den Kanten. Gewitter bauen sich sichtbar auf, der Blitz sucht die Gipfel.
#include "Regions.h"

namespace aether {
static Weather2 glasWeather(const Clime& c) {
	Weather2 w; const Spell s = spell(c, 61, 680, 180, 26, 70); w.thunder = s.now; w.rain = .7f * s.now * (.45f + .55f * patches(c, 240, {5, -2}, 62)); w.warn = s.warn; w.gust = sat(.30f + .25f * patches(c, 120, {7, -3}, 63) + .45f * s.now); w.fog = .30f * s.now; w.spores = .10f * (1 - s.now); w.cloud = .22f + .45f * s.warn + .75f * s.now; return w; // spores: Glasstaub, der im Licht blinkt
}
const RegionBook& regionGlas() {
	static const RegionBook b = [] {
		RegionBook r{{"glas", "Glasgrat", "Der Berg klingt, wenn man ihn falsch anfasst. Man fasst ihn immer falsch an.", Land::Glas, 30, 40, "faden.ende", "Zum Glasgrat reisst der Sturm erst auf, wenn entschieden ist, was mit dem Faden geschieht."}, {}, glasWeather,
			{{"dorf.glas", "Siebenwimpel", "", 30}, {"trommler", "Der Trommelpass", "Der Boden schlägt im Takt. Vier Viertel, etwas zu schnell.", 36}, {"siebenschnur", "Der Schnurplatz", "Sieben Pflöcke im Fels. Die Schnüre daran führen senkrecht nach oben.", 38}, {"skerrin", "Das Gipfelnest", "Ein Nest aus Scherben. Jede ist auf Hochglanz geputzt.", 40},
			 {"glas.lager1", "Lager an der Kerbe", "", 30}, {"glas.lager2", "Lager auf der Schieferplatte", "", 32}, {"glas.lager3", "Lager am klingenden Kamin", "", 36}, {"glas.lager4", "Lager unter dem Überhang", "", 35}, {"glas.riss", "Der Riss im Spiegelfels", "Dein Spiegelbild steht einen Schritt weiter drin als du.", 38},
			 {"glas.rast1", "Rastlicht vor dem Pass", "", 0}, {"glas.rast2", "Rastlicht am ersten Pflock", "", 0}, {"glas.rast3", "Rastlicht unter dem Nest", "", 0}, {"glas.rast4", "Rastlicht an der Kante", "", 0}, {"glas.rast5", "Rastlicht mit Aussicht", "", 0}}};
		r.air[0] = over(0, {.095f, .215f, .52f}, {1.00f, .74f, .78f}, {2.52f, 1.52f, 1.16f}, .68f, .10f, {.92f, .82f, .88f}); r.air[1] = over(1, {.042f, .155f, .47f}, {.50f, .71f, .88f}, {2.62f, 2.36f, 1.98f}, .50f, 0, {.8f, .88f, .96f});
		r.air[2] = over(2, {.115f, .125f, .41f}, {1.04f, .62f, .55f}, {2.72f, 1.32f, .82f}, .62f, .06f, {.92f, .68f, .68f}); r.air[3] = over(3, {.007f, .012f, .058f}, {.044f, .070f, .165f}, {.20f, .28f, .48f}, .55f, .08f, {.10f, .14f, .22f});
		for (int k = 0; k < 4; ++k) { r.air[k].sat = 1.02f; r.air[k].contrast = 1.08f; r.air[k].wind = 1.4f; r.air[k].stars = 1.8f; r.air[k].ground = {.90f, .98f, 1.10f, 1}; r.air[k].mistTop = 4; } r.air[0].grade = {1.05f, .97f, 1.02f, .30f}; r.air[1].grade = {.95f, 1.f, 1.06f, .25f}; return r; }();
	return b;
}
} // namespace aether
