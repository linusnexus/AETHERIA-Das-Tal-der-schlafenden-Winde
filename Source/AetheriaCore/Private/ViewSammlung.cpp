// Sammlung: alles, was man je gefunden hat, samt uebertragenem Aussehen. Schnellwahl: der Kranz, der beim Halten aufgeht.
#include "Aether/ViewBag.h"
#include "ViewJson.h"

namespace aether::view {
void commonJson(Json& j);

std::string collectionJson(const Collection& c) {
	Json j; j.open('{').put("seite", "sammlung").put("preis", c.cost).put("funken", c.sparks); commonJson(j);
	j.key("zahl").open('{'); for (const KindDef& k : kindDefs()) { int has = 0, all = 0; for (const Find& f : c.finds) if (f.kind == k.id) { ++all; has += f.has; } if (all) j.key(k.id).open('[').num(has).num(all).close(']'); } j.close('}');
	j.key("getragen").open('['); for (const std::string& t : c.worn) j.text(t); j.close(']').key("gezeigt").open('['); for (const std::string& t : c.shown) j.text(t); j.close(']');
	j.list("funde", c.finds, [&](const Find& f) { j.open('{').put("bild", f.look).put("art", f.kind).put("selten", int(f.rare)).put("hat", f.has); if (f.has) j.put("name", f.name); if (!f.suit.empty() && f.has) j.put("satz", f.suit); if (!f.hint.empty()) j.put("wo", f.hint); j.close('}'); }); // Unbekanntes verraet nur, wo es zu suchen ist
	j.close('}'); return j.s;
}
std::string quickJson(const std::vector<Quick>& q) {
	Json j; j.open('{').put("seite", "schnellwahl").list("wahl", q, [&](const Quick& e) { j.open('{').put("gruppe", e.group).put("id", e.id).put("bild", e.look).put("name", e.name).put("text", e.text).put("selten", int(e.rare)); if (e.n >= 0) j.put("zahl", e.n); if (e.cool > 0) j.put("rest", sat(e.cool), 3); if (e.on) j.put("an", true); if (!e.why.empty()) j.put("grund", e.why); j.close('}'); }).close('}'); return j.s;
}

} // namespace aether::view
