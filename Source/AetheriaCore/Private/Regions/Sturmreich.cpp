// Sturmreich, hoch ueber Elysara: Dauergewitter, Kupfer in den Wolkenraendern. Die Inseln baut eine spaetere Welle.
#include "Regions.h"

namespace aether {
static Weather2 sturmreichWeather(const Clime& c) { Weather2 w; const float k = patches(c, 200, {9, 4}, 101); w.thunder = .65f + .35f * k; w.rain = .35f + .4f * k; w.gust = .7f + .3f * k; w.fog = .25f; w.cloud = .9f; return w; }
const RegionBook& regionSturmreich() {
	static const RegionBook b = [] {
		RegionBook r{{"sturmreich", "Sturmreich", "Ein Ring aus Inseln, und in der Mitte streitet das Gewitter mit sich selbst.", Land::Count, 60, 68, "vharok.besiegt orun.besiegt", "Das Portal schläft. Solange Vharok schmiedet und Orun die Stunde hält, weiss es nicht, wann es aufwachen soll."}, {}, sturmreichWeather, {{"kaelis", "Der Sattelring", "Hufspuren gibt es hier keine. Nur versengte Luft.", 64}, {"astrolab", "Der Rand des Himmels", "Hier hört der Himmel auf und fängt das Uhrwerk an.", 68}}};
		for (int k = 0; k < 4; ++k) { RegionAir& a = r.air[k]; a.sun = {.40f, .46f, .58f, 1}; a.zenith = {.42f, .46f, .56f, 1}; a.horizon = {.40f, .42f, .48f, 1}; a.ground = {.70f, .82f, 1.f, 1}; a.haze = 2.4f; a.wind = 2.3f; a.sat = .95f; a.contrast = 1.08f; a.stars = .3f; a.dark = .18f; a.mistC = {.34f, .40f, .50f, 1}; a.grade = {.95f, 1.f, 1.08f, .35f}; } r.air[2].horizon = {.72f, .50f, .40f, 1}; return r; }();
	return b;
}
} // namespace aether
