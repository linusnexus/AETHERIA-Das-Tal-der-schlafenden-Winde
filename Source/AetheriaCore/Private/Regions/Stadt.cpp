// Vergessene Stadt in Umbrael: Kerzenlicht, Staub, Tinte. Den Ort baut eine spaetere Welle.
#include "Regions.h"

namespace aether {
const RegionBook& regionStadt() {
	static const RegionBook b = [] {
		RegionBook r{{"stadt", "Vergessene Stadt", "Die Strassen sind gefegt. Nur die Leute fehlen.", Land::Count, 64, 74, "vharok.besiegt orun.besiegt", "Hinter diesem Tor schläft eine ganze Stadt. Vharok und Orun halten den Schlüssel, jeder die Hälfte."}, {}, [](const Clime& c) { Weather2 w; w.ash = .14f + .12f * patches(c, 80, {.3f, .2f}, 121); return w; }, {{"kantor", "Die Hohle Kathedrale", "Zwölfhundert Pfeifen. Eine davon atmet.", 66}, {"koenig", "Der Thronplatz", "Der Thron ist leer. Der König auch.", 74}}};
		for (RegionAir& a : r.air) { a.zenith = {1.15f, 1.0f, .85f, 1}; a.horizon = {1.75f, 1.35f, .82f, 1}; a.ground = {1.45f, 1.18f, .80f, 1}; a.haze = 1.25f; a.sat = .85f; a.contrast = 1.06f; a.mistC = {.24f, .19f, .13f, 1}; a.mist = .35f; a.grade = {1.07f, 1.f, .90f, .35f}; } return r; }();
	return b;
}
} // namespace aether
