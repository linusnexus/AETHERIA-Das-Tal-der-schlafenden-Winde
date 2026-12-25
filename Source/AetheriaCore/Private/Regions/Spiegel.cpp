// Spiegelreich: das Tal seitenverkehrt, silbern und still. Den Ort baut eine spaetere Welle.
#include "Regions.h"

namespace aether {
const RegionBook& regionSpiegel() {
	static const RegionBook b = [] {
		RegionBook r{{"spiegel", "Spiegelreich", "Alles wie daheim, nur andersherum. Auch du.", Land::Count, 74, 82, "koenig.besiegt kaelis.besiegt", "Der Spiegel zeigt den See, die Berge, den Himmel. Dich zeigt er nicht. Noch nicht: Der kopflose König und Kaelis fehlen."}, {}, calm, {{"silber", "Die Werkstatt", "Alle Rahmen sind leer. Bis auf den hinter dir.", 77}, {"doppel", "Der gespiegelte Dorfplatz", "Jemand steht da, wo du immer stehst.", 80}}};
		for (RegionAir& a : r.air) { a.sun = {.82f, .95f, 1.25f, 1}; a.zenith = {1.5f, 1.05f, .80f, 1}; a.horizon = {1.08f, 1.02f, 1.02f, 1}; a.ground = {1.05f, 1.05f, 1.1f, 1}; a.haze = .5f; a.wind = 0; a.sat = .22f; a.contrast = 1.14f; a.mist = .5f; a.mistTop = 1.5f; a.mistC = {.78f, .82f, .88f, 1}; a.grade = {.96f, 1.f, 1.06f, .3f}; } return r; }();
	return b;
}
} // namespace aether
