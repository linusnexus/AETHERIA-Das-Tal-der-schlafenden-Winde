#include "Aether/Heroes.h"
#include "Aether/Game.h"
#include "Aether/Hero.h"

namespace aether {
float heroEdge(const Facts& f, const std::string& id, Trait t) { const float v = f.get("p." + id + ".wert." + traitDef(t).id); return v >= 1 ? clampf(v, kTraitMin, kTraitMax) - 3 : 0.f; }
bool Heroes::order(Game& g, int pl, const std::string& what, int n, V3, float) {
	if (!g.authority || what.rfind("bild.", 0) != 0) return false; HeroLook l; HeroStart s; if (!readHero(what.substr(5), l) || !readStart(n, s)) return false; // Netzdaten: alles pruefen
	const std::string id = g.players[size_t(pl)].id; if (g.mod.rpg.level(g, pl) <= 0) g.mod.rpg.settle(g, pl); const bool fresh = !heroKnown(g.f, id) && !g.f.has("p." + id + ".klinge") && g.mod.rpg.level(g, pl) <= 1; if (!fresh) s = startOf(g.f, id);
	heroKeep(g.f, id, l, s); if (fresh) { Pack& p = g.mod.tasche.grant(g, pl); if (p.next == 6 && !p.all.empty() && p.all[0].def == "arm.sword") p.all[0].def = std::string("arm.") + armKey(s.arm); } return true;
}
} // namespace aether
