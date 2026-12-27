// Spiegelreich: das Tal seitenverkehrt, silbern und still. Den Ort baut eine spaetere Welle.
#include "Regions.h"

namespace aether {
const RegionBook& regionSpiegel() {
	static const RegionBook b = [] {
		RegionBook r{{"spiegel", "Spiegelreich", "Alles wie daheim, nur andersherum. Auch du.", Land::Count, 74, 82, "koenig.besiegt kaelis.besiegt", "Der Spiegel zeigt den See, die Berge, den Himmel. Dich zeigt er nicht. Noch nicht: Der kopflose König und Kaelis fehlen."}, {}, calm, {{"silber", "Die Werkstatt", "Alle Rahmen sind leer. Bis auf den hinter dir.", 77}, {"doppel", "Der gespiegelte Dorfplatz", "Jemand steht da, wo du immer stehst.", 80}}};
		for (RegionAir& a : r.air) { a.sun = {.44f, .52f, .70f, 1}; a.zenith = {.62f, .58f, .56f, 1}; a.horizon = {.62f, .64f, .70f, 1}; a.ground = {.60f, .62f, .68f, 1}; a.haze = .5f; a.wind = 0; a.sat = .50f; a.contrast = 1.22f; a.mist = .22f; a.mistTop = 1.5f; a.mistC = {.40f, .45f, .52f, 1}; a.grade = {.96f, 1.f, 1.06f, .3f}; } return r; }();
	return b;
}
} // namespace aether
