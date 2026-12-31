// Das Gerippe: was dort lebt und geschieht. Rohbau: je Art ein Revier am Rundweg. Schaetze, Person, Regel, Klang kommen hier dazu, siehe Aether/Fernland.h
#include "Aether/Combat.h"
#include "Aether/Fernland.h"
#include "Aether/Game.h"
#include "Aether/Gerippe.h"

namespace aether {
const FernLeben& gerippeLeben() {
	static const FernLeben l = [] { FernLeben L; L.f = Fern::Gerippe; L.holz = hex(0xd8ccae); L.metall = hex(0xe0a848); const auto p = [](float x, float y) { return kGerippeMitte + V3{x, y, 0}; };
		L.reviere = {{p(-78, 4), 5, MobKind::Rippenlaeufer, 2, 33}, {p(66, 12), 5, MobKind::Magenegel, 2, 36}, {p(20, -48), 5, MobKind::Aasmotte, 2, 34}}; return L; }(); return l;
}
} // namespace aether
