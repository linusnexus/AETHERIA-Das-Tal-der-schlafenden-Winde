// Nebelwald: milchiges Gruen, Bernstein am Abend. Nebelbaenke ziehen langsam durch die Mulden, nachts dichter.
#include "Regions.h"

namespace aether {
static Weather2 nebelWeather(const Clime& c) {
	Weather2 w; const float moist = mix(1.f, .62f, c.day); w.fog = sat(.16f + .95f * smooth(.40f, .78f, patches(c, 135, {1.1f, .5f}, 21))) * moist; // Baenke von gut hundert Metern, ein Schritt schneller als ein Gespraech
	const Spell s = spell(c, 22, 610, 150, 24, 40); w.rain = .42f * s.now * (.5f + .5f * patches(c, 220, {2.2f, .8f}, 23)); w.warn = s.warn; w.spores = .16f + .20f * (1 - c.day); w.gust = .10f; w.cloud = .52f + .4f * s.now; return w;
}
const RegionBook& regionNebel() {
	static const RegionBook b = [] {
		RegionBook r{{"nebel", "Nebelwald", "Hier hat der Nebel Wurzeln. Wer ruft, bekommt manchmal Antwort, selten vom Richtigen.", Land::Nebel, 6, 14, "mahlgast.besiegt", "Vor dem Nebelwald steht der Sturm. Er legt sich, wenn der Mühlstein unten am Bach zur Ruhe kommt."}, {}, nebelWeather,
			{{"dorf.nebel", "Heimholz", "", 6}, {"saeumer", "Die alte Wechselstation", "Zwölf Haken für zwölf Maultiere. An einem hängt noch ein Strick.", 85}, {"eldorn", "Die Lichtung", "Der Wald macht hier Platz für jemanden.", 100}, {"velune", "Der erloschene Leuchtturm", "Er leuchtete für Schiffe, die nie so weit in den Wald kamen.", 92}, {"heimweh", "Das leere Moor", "Im Schlamm sind Abdrücke, jeder so gross wie eine Stube.", 88},
			 {"nebel.lager1", "Lager am Passfuss", "", 6}, {"nebel.lager2", "Lager in der Farnmulde", "", 8}, {"nebel.lager3", "Lager unter den Wurzelbögen", "", 11}, {"nebel.lager4", "Lager am Schwarzwasser", "", 13}, {"nebel.riss", "Der Riss im Hohlstamm", "Innen ist der Baum grösser als aussen. Er riecht nach gestern.", 12},
			 {"nebel.rast1", "Rastlicht am Moorsteg", "", 0}, {"nebel.rast2", "Rastlicht unter der Schirmtanne", "", 0}, {"nebel.rast3", "Rastlicht am Leuchtturmweg", "", 0}, {"nebel.rast4", "Rastlicht am letzten Trockenen", "", 0}, {"nebel.rast5", "Rastlicht im Farn", "", 0}, {"dorf.elfen", "Hochlaub", "", 12}}};
		r.air[0] = over(0, {.34f, .42f, .46f}, {.76f, .82f, .78f}, {1.62f, 1.34f, .92f}, 2.5f, .75f, {.80f, .85f, .82f}); r.air[1] = over(1, {.28f, .41f, .50f}, {.66f, .76f, .73f}, {1.62f, 1.52f, 1.20f}, 2.2f, .60f, {.76f, .82f, .80f});
		r.air[2] = over(2, {.25f, .29f, .40f}, {1.02f, .74f, .44f}, {2.15f, 1.16f, .50f}, 2.3f, .62f, {.92f, .72f, .48f}); r.air[3] = over(3, {.008f, .021f, .038f}, {.034f, .078f, .086f}, {.12f, .22f, .29f}, 2.2f, .85f, {.095f, .155f, .175f});
		for (int k = 0; k < 4; ++k) { r.air[k].sat = .90f; r.air[k].wind = .55f; r.air[k].stars = .4f; r.air[k].ground = {.92f, 1.08f, .92f, 1}; r.air[k].mistTop = 8.5f; } r.air[0].contrast = r.air[3].contrast = .95f; r.air[2].sat = 1.f; r.air[2].grade = {1.05f, .99f, .90f, .30f}; r.air[1].grade = {.95f, 1.03f, .97f, .30f}; return r; }();
	return b;
}
} // namespace aether
