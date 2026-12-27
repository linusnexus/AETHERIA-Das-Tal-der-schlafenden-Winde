// Baumodus und Musterwahl fuer die HTML-Oberflaeche (Web/ui/bauleiste.js, muster.js). Gerechnet wird in Hud::buildBar, hier steht nur, was zu sehen ist
#include "Aether/Session.h"
#include "ViewJson.h"

namespace aether {
// Im Bild, solange der Baumodus offen ist: {w Auswahl, ok, s Satz zur Stelle, v [Bretter, Garn], haus, sicht 0 oben 1 Tuer 2 Raum, weg?, liste [{n, p Preis, k reicht der Vorrat, l im Lager}]}
bool viewBuild(Session& s, Json& j) {
	const Game& g = s.g; const Hud& h = s.hud; j.open('{').put("w", h.pick).put("ok", h.ghost.ok).put("s", h.planText).put("haus", h.pick < kAnnexKinds).put("sicht", h.eyeSpot); if (!h.planDrop.empty()) j.put("weg", h.planDrop);
	j.key("v").open('[').num(double(g.f.get("bretter")), 0).num(double(g.f.get("garn")), 0).close(']').key("liste").open('['); const auto& F = furnDefs();
	for (int i = 0; i < kAnnexKinds + int(F.size()); ++i) { const bool a = i < kAnnexKinds; const std::string cost = a ? annexCost(i) : F[size_t(i - kAnnexKinds)].cost; const int stock = a ? 0 : int(g.f.get(std::string("lager.") + F[size_t(i - kAnnexKinds)].kind)); Facts c = g.f;
		j.open('{').put("n", a ? annexName(i) : F[size_t(i - kAnnexKinds)].name).put("p", cost.empty() ? std::string("kostet nichts") : costText(cost)).put("k", stock > 0 || payCost(c, cost, true, nullptr)); if (stock > 0) j.put("l", stock); j.close('}'); }
	j.close(']').close('}'); return true;
}
bool viewPattern(Session& s, Json& j) { j.open('{').put("jetzt", int(s.g.f.get("muster")) - 1).key("liste").open('['); for (int i = 0; i < kPatterns; ++i) j.text(patternName(i)); j.close(']').close('}'); return true; }
} // namespace aether
