#include "Aether/Heroes.h"
#include "Aether/Game.h"
#include "Aether/Hero.h"

namespace aether {
float heroEdge(const Facts& f, const std::string& id, Trait t) { const float v = f.get("p." + id + ".wert." + traitDef(t).id); return v >= 1 ? clampf(v, kTraitMin, kTraitMax) - 3 : 0.f; }
const Gabe& gabeDef(int folk) {
	static const std::vector<Gabe> G = [] { std::vector<Gabe> v(size_t(Volk::Count) + 1); auto set = [&](Volk k, const char* name, const char* text) -> Gabe& { Gabe& q = v[size_t(k)]; q.name = name; q.text = text; return q; }; for (Gabe& q : v) q.name = q.text = "";
		set(Volk::Talleute, "Gute Nachbarn", "Funken aus Beute und Arbeit fallen sechs Prozent reichlicher aus.").spark = .06f;
		set(Volk::Himmelsgeborene, "Leichter Fuss", "Rennen, Klettern und Windsprünge kosten ein Achtel weniger Ausdauer.").ease = .875f;
		set(Volk::Tiefenvolk, "Stilles Glimmen", "Nach einem Kampf kehrt das Licht um ein Drittel schneller zurück.").mend = 1.35f;
		set(Volk::Saeumer, "Alte Wege", "Wer viel unterwegs ist, lernt schneller: fünf Prozent mehr Erfahrung.").lore = .05f;
		Gabe& elf = set(Volk::Elfen, "Leiser Schritt", "Tiere und Nachtwesen bemerken dich ein Fünftel später, und der Gleiter sinkt etwas langsamer."); elf.still = .8f; elf.sail = .25f;
		set(Volk::Orks, "Fester Stand", "Wer deine Abwehr trifft, trifft einen Felsen: ein Viertel weniger Ausdauer je Hieb.").hold = .75f;
		Gabe& zwerg = set(Volk::Zwerge, "Gutes Auge für Erz", "Du findest öfter einen Rohstoff mehr, und Härten kostet ein Zwölftel weniger Funken."); zwerg.ore = .15f; zwerg.forge = 11.f / 12; return v; }();
	return G[size_t(folk < 0 || folk >= int(Volk::Count) ? int(Volk::Count) : folk)];
}
const Gabe& gabeOf(const Facts& f, const std::string& id) { const float v = f.get("p." + id + ".aus.volk"); return gabeDef(v >= 1 ? int(v) - 1 : heroKnown(f, id) ? 0 : -1); }
const Gabe& gabe(const Game& g, int pl) { return pl < 0 || pl >= int(g.players.size()) ? gabeDef(-1) : gabeOf(g.f, g.players[size_t(pl)].id); }
Forge forgeFor(const Game& g, int pl, const Gear& q) { Forge c = forgeCost(q); c.funken = std::floor(c.funken * double(gabe(g, pl).forge)); return c; }
bool Heroes::order(Game& g, int pl, const std::string& what, int n, V3, float) {
	if (!g.authority || what.rfind("bild.", 0) != 0) return false; HeroLook l; HeroStart s; if (!readHero(what.substr(5), l) || !readStart(n, s)) return false; // Netzdaten: alles pruefen
	const std::string id = g.players[size_t(pl)].id; if (g.mod.rpg.level(g, pl) <= 0) g.mod.rpg.settle(g, pl); const bool fresh = !heroKnown(g.f, id) && !g.f.has("p." + id + ".klinge") && g.mod.rpg.level(g, pl) <= 1; if (!fresh) s = startOf(g.f, id);
	heroKeep(g.f, id, l, s); if (fresh) { Pack& p = g.mod.tasche.grant(g, pl); if (p.next == 6 && !p.all.empty() && p.all[0].def == "arm.sword") p.all[0].def = std::string("arm.") + armKey(s.arm); } return true;
}
} // namespace aether
