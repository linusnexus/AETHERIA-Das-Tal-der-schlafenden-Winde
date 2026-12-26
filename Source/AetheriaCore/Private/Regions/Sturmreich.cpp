// Sturmreich, hoch ueber Elysara: Dauergewitter, Kupfer in den Wolkenraendern. Die Inseln baut eine spaetere Welle.
#include "Regions.h"

namespace aether {
static Weather2 sturmreichWeather(const Clime& c) { Weather2 w; const float k = patches(c, 200, {9, 4}, 101); w.thunder = .65f + .35f * k; w.rain = .35f + .4f * k; w.gust = .7f + .3f * k; w.fog = .10f; w.cloud = .9f; return w; }
const RegionBook& regionSturmreich() {
	static const RegionBook b = [] {
		RegionBook r{{"sturmreich", "Sturmreich", "Ein Ring aus Inseln, und in der Mitte streitet das Gewitter mit sich selbst.", Land::Count, 60, 68, "vharok.besiegt orun.besiegt", "Das Portal schläft. Solange Vharok schmiedet und Orun die Stunde hält, weiss es nicht, wann es aufwachen soll."}, {}, sturmreichWeather, {{"kaelis", "Der Sattelring", "Hufspuren gibt es hier keine. Nur versengte Luft.", 64}, {"astrolab", "Der Rand des Himmels", "Hier hört der Himmel auf und fängt das Uhrwerk an.", 68}}};
		for (int k = 0; k < 4; ++k) { RegionAir& a = r.air[k]; const bool nacht = k == 3; a.sun = nacht ? Col{.80f, .90f, 1.1f, 1} : Col{1.55f, 1.12f, .78f, 1}; a.zenith = nacht ? Col{.60f, .66f, .84f, 1} : Col{.60f, .72f, .96f, 1}; a.horizon = nacht ? Col{1.1f, .82f, .70f, 1} : Col{2.05f, 1.22f, .74f, 1}; a.ground = {.86f, .90f, 1.f, 1}; a.haze = .55f; a.wind = 2.3f; a.sat = 1.24f; a.contrast = 1.16f; a.stars = .3f; a.dark = nacht ? .12f : .03f; a.mistC = {.60f, .48f, .42f, 1}; a.grade = {1.03f, 1.f, .97f, .2f}; } r.air[2].horizon = {2.6f, 1.25f, .62f, 1}; /* unter den Wolken brennt der Himmel kupfern, darueber steht das Blau */ return r; }();
	return b;
}
} // namespace aether
