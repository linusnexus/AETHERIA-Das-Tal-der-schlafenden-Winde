// Fertigkeiten: je Waffenart ein Webmuster aus Knoten und Faeden. Ein Faden leuchtet, wenn beide Enden gelernt sind; er glimmt, wenn der naechste Knoten bereitliegt.
#include "Aether/ViewBag.h"
#include "ViewJson.h"

namespace aether::view {

std::string skillsJson(const Skills& s) {
	Json j; j.open('{').put("seite", "fertigkeiten").put("punkte", s.points).put("hand", s.hand).key("tasten").open('['); for (const std::string& t : s.slot) j.text(t); j.close(']');
	j.list("arten", s.crafts, [&](const Craft& c) {
		j.open('{').put("id", c.id).put("name", c.name).put("text", c.text).put("offen", c.open); if (!c.why.empty()) j.put("grund", c.why); if (c.level) j.put("uebung", c.level).put("ep", sat(c.xp), 3); int have = 0, all = 0; for (const Node& n : c.nodes) { have += n.rank; all += n.ranks; } j.put("hat", have).put("von", all);
		j.list("knoten", c.nodes, [&](const Node& n) {
			bool near = n.from.empty(); for (int f : n.from) if (f >= 0 && f < int(c.nodes.size()) && c.nodes[size_t(f)].rank > 0) near = true; const bool full = n.rank >= n.ranks, can = c.open && near && !full && n.why.empty() && s.points >= n.cost;
			j.open('{').put("id", n.id).put("name", n.name).put("text", n.text).put("x", sat(n.x), 3).put("y", sat(n.y), 3).put("rang", n.rank).put("raenge", n.ranks).put("kosten", n.cost).put("taste", n.active).put("nah", near).put("geht", can);
			if (!n.next.empty() && !full) j.put("dann", n.next); if (!full && !can) j.put("grund", !c.open ? c.why : !n.why.empty() ? n.why : !near ? std::string("Zuerst einen Knoten lernen, dessen Faden hierher führt.") : s.points < n.cost ? std::string(n.cost - s.points == 1 ? "Dir fehlt ein Punkt." : "Dir fehlen " + std::to_string(n.cost - s.points) + " Punkte.") : std::string());
			if (n.cool > 0) j.put("abkling", n.cool, 1); if (n.shine > 0) j.put("glanz", sat(n.shine) * 100); if (!n.demo.empty()) j.put("schau", n.demo);
			j.list("von", n.from, [&](int f) { j.num(f); }).close('}');
		}).close('}');
	}).close('}'); return j.s;
}

} // namespace aether::view
