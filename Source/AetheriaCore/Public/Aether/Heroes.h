// Der Held als Regelmodul: nimmt Aussehen und Startwahl entgegen (auch von Gaesten), prueft sie und legt sie als Fakten ab.
// Auftrag «held.bild.<Text aus packHero>», n = packStart. Waffe und Werte zaehlen nur, solange die Figur ganz am Anfang steht.
#pragma once
#include "Aether/Rpg.h"

namespace aether {
AETHERIACORE_API float heroEdge(const Facts& f, const std::string& id, Trait t); // Startwert minus drei: -2 .. 3, ohne Wahl 0
struct AETHERIACORE_API Heroes : Modul {
	static constexpr const char* key = "held";
	bool order(Game& g, int pl, const std::string& what, int n, V3 at, float yaw);
};
} // namespace aether
