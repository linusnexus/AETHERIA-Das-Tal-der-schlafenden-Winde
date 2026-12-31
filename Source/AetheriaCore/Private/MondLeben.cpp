// Der Mondgarten: was dort lebt und geschieht. Rohbau: je Art ein Revier am Rundweg. Schaetze, Person, Regel, Klang kommen hier dazu, siehe Aether/Fernland.h
#include "Aether/Combat.h"
#include "Aether/Fernland.h"
#include "Aether/Game.h"
#include "Aether/Mond.h"

namespace aether {
const FernLeben& mondLeben() {
	static const FernLeben l = [] { FernLeben L; L.f = Fern::Mond; L.holz = hex(0x8c94a4); L.metall = hex(0xd8d0a4); const auto p = [](float x, float y) { return kMondMitte + V3{x, y, 0}; };
		L.reviere = {{p(-78, 4), 5, MobKind::Kraterkrebs, 2, 79}, {p(66, 12), 5, MobKind::Glasreiher, 2, 82}, {p(20, -48), 5, MobKind::Versteinerter, 2, 80}}; return L; }(); return l;
}
} // namespace aether
