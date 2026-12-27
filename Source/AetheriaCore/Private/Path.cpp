// Fussweg im Gelaende: vom Eingang eines Anbaus nach aussen, bis ein bestehender Weg erreicht ist.
#include "Aether/Game.h"
#include "Aether/Layout.h"
#include "Aether/Outer.h"
#include <queue>

namespace aether {

static constexpr int kN = 101; static constexpr float kCell = .9f; // Suchfeld 90 m
bool FootSearch::free(const World& w, V3 p) {
	const bool vale = realmAt(p) == Realm::Valley; if (vale && (!inLand(p.x, p.y, 8) || Terrain::inVolume(p.x, p.y))) return false; for (const Box& b : keep) { const V3 l = b.x.toLocal(p); if (l.x > b.lo.x && l.x < b.hi.x && l.y > b.lo.y && l.y < b.hi.y) return false; }
	if (vale ? w.terrain.normal(p.x, p.y).z < .78f : std::fabs(soilAt(w, p, p.x + .4f, p.y) - soilAt(w, p, p.x - .4f, p.y)) + std::fabs(soilAt(w, p, p.x, p.y + .4f) - soilAt(w, p, p.x, p.y - .4f)) > .9f) return false; const WaterHit h = w.waterAt(p); if (h.in && h.z - p.z > .45f) return false; { const RayHit g = w.col.ray(p + V3{0, 0, 3.f}, {0, 0, -1}, 3.2f); if (g.hit && g.mat == uint8_t(Mat::Terrain) && g.p.z > p.z + .25f) return false; } /* aufgeschuetteter Huegel ueber dem Gelaende (Erdkeller) */
	cs.clear(); w.col.capsule(p + V3{0, 0, .62f}, p + V3{0, 0, 1.45f}, .40f, cs); for (const Contact& c : cs) if (c.mat != uint8_t(Mat::Terrain)) return false; return true;
}
V3 FootSearch::at(const World& w, int i) const { const float x = from.x + float(i % kN - kN / 2) * kCell, y = from.y + float(i / kN - kN / 2) * kCell; return {x, y, soilAt(w, from, x, y)}; }
void FootSearch::start(const World& w, V3 door, size_t nodes, std::vector<Box> boxes) {
	from = door; keep = std::move(boxes); done = ok = false; path.clear(); via = -1; stuck = door; near_ = 1e9f; cost.assign(size_t(kN * kN), 1e9f); prev.assign(size_t(kN * kN), -1); seen.assign(size_t(kN * kN), 0); open.clear(); goals.clear();
	for (size_t i = 0; i < nodes; ++i) if (!w.nav.n[i].to.empty() && distXY(w.nav.n[i].p, door) < kN * kCell * .5f) goals.push_back(int(i));
	const int c = (kN / 2) * kN + kN / 2; if (goals.empty() || !free(w, {from.x, from.y, soilAt(w, from, from.x, from.y)})) { done = true; return; } cost[size_t(c)] = 0; open.push_back({0, c});
}
bool FootSearch::step(const World& w, int cells) {
	auto more = [](const std::pair<float, int>& a, const std::pair<float, int>& b) { return a.first > b.first; };
	for (; cells > 0 && !done; --cells) {
		if (open.empty()) { done = true; break; } std::pop_heap(open.begin(), open.end(), more); const auto [k, i] = open.back(); open.pop_back(); if (seen[size_t(i)] == 2) continue; seen[size_t(i)] = 2; const V3 p = at(w, i);
		for (int g : goals) { const V3 q = w.nav.n[size_t(g)].p; const float d = distXY(p, q); if (d < near_) { near_ = d; stuck = p; } if (d > kCell * 1.1f || std::fabs(p.z - q.z) > .8f || w.col.ray(p + V3{0, 0, 1}, q - p, 1, true).hit) continue; via = g; break; }
		if (via >= 0) { std::vector<V3> raw; for (int c = i; c >= 0; c = prev[size_t(c)]) raw.push_back(at(w, c)); std::reverse(raw.begin(), raw.end()); path.push_back(raw[0]); // Ecken abkuerzen, wo der gerade Weg ebenso frei ist
			auto clear = [&](V3 a, V3 b) { const int n = 1 + int(distXY(a, b) / .45f); for (int s = 1; s < n; ++s) { V3 q = mix(a, b, float(s) / float(n)); q.z = soilAt(w, from, q.x, q.y); if (!free(w, q)) return false; } return true; };
			for (size_t a = 0; a + 1 < raw.size();) { size_t b = a + 1; while (b + 1 < raw.size() && distXY(raw[a], raw[b + 1]) < 6 && clear(raw[a], raw[b + 1])) ++b; path.push_back(raw[b]); a = b; } ok = done = true; break; }
		for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) { const int x = i % kN + dx, y = i / kN + dy; if ((!dx && !dy) || x < 0 || y < 0 || x >= kN || y >= kN) continue; const size_t j = size_t(y * kN + x); if (seen[j]) { if (seen[j] != 1) continue; } else { seen[j] = free(w, at(w, int(j))) ? 1 : 3; if (seen[j] == 3) continue; }
			const V3 q = at(w, int(j)); const float l = kCell * (dx && dy ? 1.4142f : 1.f), c = cost[size_t(i)] + l + 2.f * std::fabs(q.z - p.z); if (c < cost[j] - 1e-4f) { V3 m = mix(p, q, .5f); m.z = soilAt(w, from, m.x, m.y); if (!free(w, m)) continue; /* duenne Zaeune liegen zwischen zwei Feldern */ cost[j] = c; prev[j] = i; open.push_back({c, int(j)}); std::push_heap(open.begin(), open.end(), more); } }
		(void)k;
	}
	return done;
}

void Game::seekWay(FootSearch& s, int v, V3 p, float yaw) const {
	const HouseSpec h = annexSpec(v); const Xf x{p, qYaw(yaw)}; const float dx = h.floors[0].op[0].pos; const V3 d = x.at({dx, -h.hy - .9f, 0}); const float drop = std::max(0.f, p.z - soilAt(world, p, d.x, d.y)), front = -h.hy - 1.f - drop * 1.35f;
	s.start(world, x.at({dx, front, 0}), baseNav, {{x, {-h.hx - .35f, -h.hy - .35f, 0}, {h.hx + .35f, h.hy + .35f, 0}}, {x, {dx - .95f, front + .1f, 0}, {dx + .95f, -h.hy, 0}}});
}

} // namespace aether
