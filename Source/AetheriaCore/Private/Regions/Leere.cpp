// Die Leere: Faeden im Nichts, eine Sonne, die keine ist. Den Ort baut eine spaetere Welle.
#include "Regions.h"

namespace aether {
const RegionBook& regionLeere() {
	static const RegionBook b = [] {
		RegionBook r{{"leere", "Die Leere", "Hier ist nichts. Es hat sehr viele Fäden.", Land::Count, 90, 100, "doppel.besiegt", "Hier riss der Faden. Die Stelle ist wund, aber geschlossen. Sie öffnet sich nur jemandem, der sich selbst begegnet ist."}, {}, [](const Clime&) { Weather2 w; w.spores = .6f; return w; }, {{"eclipse", "Über dem Riss", "Es ist gleichzeitig Tag und Nacht. Beide schauen dich an.", 92}, {"riss", "Der Schnitt", "Ein gerader, sauberer Schnitt. Ylvas Schere war gut.", 100}}};
		for (RegionAir& a : r.air) { a.sun = {.55f, .58f, .66f, 1}; a.zenith = {.05f, .05f, .07f, 1}; a.horizon = {.20f, .20f, .24f, 1}; a.ground = {.6f, .6f, .7f, 1}; a.haze = .3f; a.wind = .4f; a.sat = .35f; a.contrast = 1.2f; a.stars = .6f; a.dark = .6f; a.mistC = {.10f, .10f, .13f, 1}; } return r; }();
	return b;
}
} // namespace aether
