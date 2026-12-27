// Die Leere: Faeden im Nichts, eine Sonne, die keine ist. Den Ort baut eine spaetere Welle.
#include "Regions.h"

namespace aether {
const RegionBook& regionLeere() {
	static const RegionBook b = [] {
		RegionBook r{{"leere", "Die Leere", "Hier ist nichts. Es hat sehr viele Fäden.", Land::Count, 90, 100, "doppel.besiegt", "Hier riss der Faden. Die Stelle ist wund, aber geschlossen. Sie öffnet sich nur jemandem, der sich selbst begegnet ist."}, {}, [](const Clime&) { Weather2 w; w.spores = .6f; return w; }, {{"eclipse", "Über dem Riss", "Es ist gleichzeitig Tag und Nacht. Beide schauen dich an.", 92}, {"riss", "Der Schnitt", "Ein gerader, sauberer Schnitt. Ylvas Schere war gut.", 100}}};
		for (RegionAir& a : r.air) { a.sun = {.55f, .58f, .66f, 1}; a.zenith = {1.5f, 1.45f, 1.35f, 1}; a.horizon = {1.8f, 1.7f, 1.5f, 1}; a.ground = {2.2f, 2.0f, 1.7f, 1}; a.haze = .3f; a.wind = .4f; a.sat = .92f; a.contrast = 1.12f; a.stars = .6f; a.dark = .12f; a.mistC = {.10f, .10f, .13f, 1}; } return r; }();
	return b;
}
} // namespace aether
