// Das Tintenarchiv: was dort lebt und geschieht. Rohbau: je Art ein Revier am Rundweg. Schaetze, Person, Regel, Klang kommen hier dazu, siehe Aether/Fernland.h
#include "Aether/Combat.h"
#include "Aether/Fernland.h"
#include "Aether/Game.h"
#include "Aether/Archiv.h"

namespace aether {
const FernLeben& archivLeben() {
	static const FernLeben l = [] { FernLeben L; L.f = Fern::Archiv; L.holz = hex(0x5a3a26); L.metall = hex(0xd0a848); const auto p = [](float x, float y) { return kArchivMitte + V3{x, y, 0}; };
		L.reviere = {{p(-78, 4), 5, MobKind::Letterling, 2, 53}, {p(66, 12), 5, MobKind::Buecherwurm, 2, 56}, {p(20, -48), 5, MobKind::Loseblatt, 2, 54}}; return L; }(); return l;
}
} // namespace aether
