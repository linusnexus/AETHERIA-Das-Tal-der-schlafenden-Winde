// Der Held als Regelmodul: nimmt Aussehen und Startwahl entgegen (auch von Gaesten), prueft sie und legt sie als Fakten ab.
// Auftrag «held.bild.<Text aus packHero>», n = packStart. Waffe und Werte zaehlen nur, solange die Figur ganz am Anfang steht.
#pragma once
#include "Aether/Items.h"
#include "Aether/Rpg.h"

namespace aether {
AETHERIACORE_API float heroEdge(const Facts& f, const std::string& id, Trait t); // Startwert minus drei: -2 .. 3, ohne Wahl 0
// Gabe eines Volkes: jede wirkt auf genau einem Feld neben dem Kampf, Schaden und Treffer bleiben fuer alle gleich. Test: gabe_*
struct Gabe {
	const char *name, *text; float ease = 1 /* Verbrauch beim Rennen, Klettern, Windsprung */, still = 1 /* so weit hoeren und sehen einen Tiere und Nachtwesen */, sail = 0 /* wie MoveEnv::sail */, hold = 1 /* Ausdauer je abgewehrtem Hieb */;
	float mend = 1 /* Licht kehrt in Ruhe zurueck */, spark = 0 /* mehr Funken */, lore = 0 /* mehr Erfahrung */, ore = 0 /* Aussicht auf einen Rohstoff mehr je Fund */, forge = 1 /* Funken und Haerten */;
};
AETHERIACORE_API const Gabe& gabeDef(int folk); AETHERIACORE_API const Gabe& gabeOf(const Facts& f, const std::string& id); // ohne gewaehlte Figur eine leere
AETHERIACORE_API const Gabe& gabe(const Game& g, int pl); AETHERIACORE_API Forge forgeFor(const Game& g, int pl, const Gear& q); // Haerten samt Gabe
struct AETHERIACORE_API Heroes : Modul {
	static constexpr const char* key = "held";
	bool order(Game& g, int pl, const std::string& what, int n, V3 at, float yaw);
};
} // namespace aether
