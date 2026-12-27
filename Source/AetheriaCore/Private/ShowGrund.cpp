// Grundstuecke im Bild: das Netz entsteht erst, wenn man in die Naehe kommt, und wird danach wieder fallen gelassen. So kostet das Land beim Start und aus der Ferne nichts.
#include "Aether/Realm.h"
#include "Aether/Show.h"
#include "GrundBau.h"

namespace aether {
static int key(int stage, const std::vector<LotGap>& gaps) { uint32_t h = 0; for (const LotGap& q : gaps) for (float v : {q.c.x, q.c.y, q.yaw, q.h.x}) h = h * 31 + uint32_t(int(v * 20) + 9000); return gaps.empty() ? stage : stage + 8 * int(1 + (h & 0xffffff)); } // Stufe und was der Spieler selbst hingestellt hat
void Show::lotParts(const Game& g) {
	const auto& L = lots(); if (landAt.empty()) { landAt.assign(L.size(), -9); landPart = int(parts.size()); for (const LotDef& l : L) { Part p; p.id = l.id; parts.push_back(std::move(p)); } }
	const V3 e = cam.out.p; int nearest = -1; float best = kLotSeen;
	for (size_t i = 0; i < L.size(); ++i) { Part& p = parts[size_t(landPart) + i]; const float d = L[i].realm == realmAt(e) ? len(e.xy() - L[i].p) : 1e9f; const Holding* h = g.mod.grund.of(int(i)); const int st = h ? key(h->stage, d < kLotSeen + 40 ? lotGaps(g, int(i)) : std::vector<LotGap>{}) : -1; p.at.clear();
		if (d > kLotSeen + 40) { if (landAt[i] != -9) { p.geo = Geo{}; ++p.rev; landAt[i] = -9; } continue; } if (landAt[i] == st) p.at.push_back(lotFrame(g.world, L[i])); else if (d < best) { best = d; nearest = int(i); } }
	if (nearest < 0) return; const size_t i = size_t(nearest); Part& p = parts[size_t(landPart) + i]; const Holding* h = g.mod.grund.of(nearest); p.geo = Geo{}; p.geo.id = p.id; const std::vector<LotGap> gaps = h ? lotGaps(g, nearest) : std::vector<LotGap>{}; landAt[i] = h ? key(h->stage, gaps) : -1; lotGeo(g.world, nearest, h ? h->stage : -1, p.geo, gaps); p.geo.col.clear(); ++p.rev; p.at.push_back(lotFrame(g.world, L[i])); // hoechstens eines je Bild
}
} // namespace aether
