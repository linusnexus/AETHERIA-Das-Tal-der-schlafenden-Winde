// Der Mondgarten: Eintrag des Gebiets, Wetter und Luft. Die Welt baut Mond.cpp
#include "Regions.h"

namespace aether {
const RegionBook& regionMond() {
	static const RegionBook b = [] {
		RegionBook r{{"mond", "Der Mondgarten", "Jemand hat hier oben Beete angelegt. Sie blühen, aber sehr langsam.", Land::Count, 78, 84, "silber.besiegt", "Im Wasser steht der Mond, aber er ist verkehrt herum. Solange Meister Silber poliert, bleibt er ein Bild."}, {}, [](const Clime&) { Weather2 w; w.spores = .12f; w.cloud = 0; return w; }, {{"selenar", "Der Steingarten", "Zwischen den Beeten kniet einer aus Stein und betet schneller, je näher du kommst.", 79}, {"hungermond", "Der grosse Krater", "Der Rand des Kraters ist nicht glatt. Er ist gezahnt.", 83}}};
		for (RegionAir& a : r.air) { a.sun = {1.0f, 1.05f, 1.2f, 1}; a.zenith = {.10f, .11f, .16f, 1}; a.horizon = {.16f, .18f, .26f, 1}; a.ground = {.9f, .95f, 1.1f, 1}; a.haze = .06f; a.wind = .1f; a.sat = .90f; a.contrast = 1.16f; a.stars = 1; a.dark = .22f; a.mistC = {.10f, .12f, .18f, 1}; } return r; }();
	return b;
}
} // namespace aether
