// Wueste der Uhren: Sandgold am Tag, Lapis bei Nacht. Der Sandsturm steht lange als Wand am Horizont, bevor er da ist.
#include "Regions.h"

namespace aether {
static Weather2 uhrWeather(const Clime& c) {
	Weather2 w; const Spell s = spell(c, 91, 720, 130, 14, 80); w.sand = sat(.07f + .10f * patches(c, 110, {5, 2}, 92) * c.day + .95f * s.now); w.warn = s.warn; w.gust = sat(.12f + .22f * patches(c, 90, {6, 2}, 93) + .80f * s.now); w.cloud = .16f; return w;
}
const RegionBook& regionUhr() {
	static const RegionBook b = [] {
		RegionBook r{{"uhr", "Wüste der Uhren", "Halb vergraben zeigen tausend Zeiger tausend Zeiten. Eine davon stimmt sicher.", Land::Uhr, 50, 62, "skerrin.besiegt firnvater.besiegt", "Die Wüste rechnet noch. Skerrin und der Firnvater müssen zuerst zur Ruhe kommen, vorher lässt sie niemanden ein."}, {}, uhrWeather,
			{{"dorf.uhr", "Stundenbrunn", "", 50}, {"zeigerstich", "Die Sonnenuhr", "Der Schatten zeigt halb vier. Er bewegt sich, wenn man wegsieht.", 57}, {"sandmann", "Die Oase", "Alle hier haben sich nur kurz hingelegt.", 59}, {"orun", "Der Stundentempel", "Über dem Tor steht: Bitte warten.", 62},
			 {"uhr.lager1", "Lager am Zahnradfeld", "", 51}, {"uhr.lager2", "Lager hinter der Düne", "", 53}, {"uhr.lager3", "Lager im Zeugenberg", "", 57}, {"uhr.lager4", "Lager am leeren Zisternengrund", "", 60}, {"uhr.riss", "Der Riss im Uhrkasten", "Das Pendel schwingt. Es hängt an nichts.", 59},
			 {"uhr.rast1", "Rastlicht zur halben Stunde", "", 0}, {"uhr.rast2", "Rastlicht am Dattelschatten", "", 0}, {"uhr.rast3", "Rastlicht fünf vor zwölf", "", 0}, {"uhr.rast4", "Rastlicht im Dünental", "", 0}, {"uhr.rast5", "Rastlicht am Zifferblatt", "", 0}}};
		r.air[0] = over(0, {.25f, .41f, .60f}, {1.06f, .84f, .62f}, {2.66f, 1.72f, 1.02f}, 1.15f, .10f, {.98f, .86f, .70f}); r.air[1] = over(1, {.098f, .295f, .53f}, {.96f, .88f, .70f}, {2.92f, 2.46f, 1.76f}, 1.35f, 0, {.96f, .88f, .72f});
		r.air[2] = over(2, {.185f, .165f, .41f}, {1.18f, .64f, .38f}, {2.82f, 1.24f, .54f}, 1.20f, .06f, {1.f, .72f, .50f}); r.air[3] = over(3, {.008f, .014f, .088f}, {.050f, .062f, .185f}, {.22f, .28f, .50f}, .75f, .05f, {.12f, .13f, .22f});
		for (int k = 0; k < 4; ++k) { r.air[k].sat = 1.02f; r.air[k].contrast = 1.06f; r.air[k].wind = .9f; r.air[k].stars = 1.9f; r.air[k].ground = {1.32f, 1.10f, .78f, 1}; r.air[k].mistTop = 2; } r.air[1].grade = {1.05f, 1.01f, .92f, .30f}; r.air[3].grade = {.92f, .96f, 1.12f, .35f}; return r; }();
	return b;
}
} // namespace aether
