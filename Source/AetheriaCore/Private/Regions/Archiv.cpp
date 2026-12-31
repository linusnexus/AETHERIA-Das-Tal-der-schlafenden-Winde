// Das Tintenarchiv: Eintrag des Gebiets, Wetter und Luft. Die Welt baut Archiv.cpp
#include "Regions.h"

namespace aether {
const RegionBook& regionArchiv() {
	static const RegionBook b = [] {
		RegionBook r{{"archiv", "Das Tintenarchiv", "Hier liegt jeder Satz, den jemand weggelegt hat. Manche warten nicht mehr still.", Land::Count, 52, 58, "aschenbraut.besiegt", "Das Buch im Sand ist zugeschlagen und noch warm. Erst muss die Asche sich legen, die aus dem Norden kommt."}, {}, [](const Clime&) { Weather2 w; w.fog = .10f; return w; }, {{"zensor", "Der gestrichene Saal", "An den Wänden fehlen Wörter. Es zieht durch die Lücken.", 54}, {"tintenmaul", "Das Tintenmeer", "Das Meer ist ganz glatt. Es holt Luft.", 58}}};
		for (RegionAir& a : r.air) { a.sun = {1.05f, .92f, .72f, 1}; a.zenith = {.80f, .74f, .80f, 1}; a.horizon = {1.25f, 1.1f, .86f, 1}; a.ground = {1.1f, 1.0f, .85f, 1}; a.haze = .45f; a.wind = .6f; a.sat = .96f; a.contrast = 1.10f; a.stars = 0; a.dark = .30f; a.mistC = {.34f, .30f, .26f, 1}; } return r; }();
	return b;
}
} // namespace aether
