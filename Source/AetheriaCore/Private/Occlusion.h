// Kurze Strahlen gegen sehr viele Dreiecke: Wuerfelgitter mit 1 m Kante, nur besetzte Zellen. Fuer die Umgebungsschatten der Eckpunkte.
#pragma once
#include "Aether/Collision.h"
#include "Aether/Terrain.h"
#include <algorithm>
#include <vector>

namespace aether {
class ShortRays {
	struct Slot { uint64_t key = ~0ull; uint32_t a = 0, b = 0; }; struct Edge { V3 a, e1, e2; }; std::vector<Edge> tri; std::vector<uint32_t> items; std::vector<Slot> table; uint64_t mask = 0;
	static uint64_t key(int x, int y, int z) { return (uint64_t(uint32_t(x + 4096)) << 32) | (uint64_t(uint32_t(y + 4096)) << 16) | uint64_t(uint32_t(z + 4096)); }
	static uint64_t mix64(uint64_t k) { k ^= k >> 31; k *= 0x9e3779b97f4a7c15ull; return k ^ (k >> 29); }
	const Slot* find(uint64_t k) const { for (uint64_t i = mix64(k) & mask;; i = (i + 1) & mask) { if (table[i].key == k) return &table[i]; if (table[i].key == ~0ull) return nullptr; } }
public:
	// near: Punkte, in deren Umkreis (r) das Gelaende mitzaehlt
	void build(const std::vector<Tri>& t, const Terrain& terr, const std::vector<V3>& near, float r) {
		tri.clear(); tri.reserve(t.size()); for (const Tri& q : t) tri.push_back({q.a, q.b - q.a, q.c - q.a});
		constexpr int N = Terrain::N; std::vector<uint8_t> use(size_t(N) * N, 0); for (V3 p : near) { const int x0 = int(std::floor((p.x - r + Terrain::kHalf) / Terrain::kCell)), x1 = int(std::floor((p.x + r + Terrain::kHalf) / Terrain::kCell)), y0 = int(std::floor((p.y - r + Terrain::kHalf) / Terrain::kCell)), y1 = int(std::floor((p.y + r + Terrain::kHalf) / Terrain::kCell)); if (p.z > 230 || p.z < -40) continue; for (int y = std::max(0, y0); y <= std::min(N - 1, y1); ++y) for (int x = std::max(0, x0); x <= std::min(N - 1, x1); ++x) use[size_t(y) * N + size_t(x)] = 1; }
		for (int y = 0; y < N; ++y) for (int x = 0; x < N; ++x) if (use[size_t(y) * N + size_t(x)] && terr.cellVisible(x, y)) { constexpr float C = Terrain::kCell; const float X = float(x) * C - Terrain::kHalf, Y = float(y) * C - Terrain::kHalf; const V3 a{X, Y, terr.at(x, y)}, b{X + C, Y, terr.at(x + 1, y)}, c{X + C, Y + C, terr.at(x + 1, y + 1)}, d{X, Y + C, terr.at(x, y + 1)}; tri.push_back({a, b - a, c - a}); tri.push_back({a, c - a, d - a}); }
		std::vector<std::pair<uint64_t, uint32_t>> all; all.reserve(tri.size() * 6);
		for (uint32_t i = 0; i < tri.size(); ++i) { const V3 a = tri[i].a, b = a + tri[i].e1, c = a + tri[i].e2, lo = vmin(a, vmin(b, c)) - V3{.01f, .01f, .01f}, hi = vmax(a, vmax(b, c)) + V3{.01f, .01f, .01f}, n = cross(tri[i].e1, tri[i].e2); const float reach = .5f * (std::fabs(n.x) + std::fabs(n.y) + std::fabs(n.z)) * 1.02f + 1e-6f;
			for (int z = int(std::floor(lo.z)); z <= int(std::floor(hi.z)); ++z) for (int y = int(std::floor(lo.y)); y <= int(std::floor(hi.y)); ++y) for (int x = int(std::floor(lo.x)); x <= int(std::floor(hi.x)); ++x) if (std::fabs(dot(n, V3{float(x) + .5f, float(y) + .5f, float(z) + .5f} - a)) <= reach) all.push_back({key(x, y, z), i}); }
		std::sort(all.begin(), all.end()); size_t cells = 0; for (size_t i = 0; i < all.size(); ++i) cells += !i || all[i].first != all[i - 1].first; uint64_t cap = 16; while (cap < cells * 2) cap *= 2; table.assign(cap, {}); mask = cap - 1; items.resize(all.size());
		for (size_t i = 0; i < all.size();) { size_t j = i; while (j < all.size() && all[j].first == all[i].first) { items[j] = all[j].second; ++j; } uint64_t s = mix64(all[i].first) & mask; while (table[s].key != ~0ull) s = (s + 1) & mask; table[s] = {all[i].first, uint32_t(i), uint32_t(j)}; i = j; }
	}
	// Abstand bis zum naechsten Treffer, sonst maxT
	float cast(V3 o, V3 d, float maxT) const {
		float best = maxT; int c[3] = {int(std::floor(o.x)), int(std::floor(o.y)), int(std::floor(o.z))}; const float O[3] = {o.x, o.y, o.z}, D[3] = {d.x, d.y, d.z}; int s[3]; float t[3], dt[3]; for (int k = 0; k < 3; ++k) { s[k] = D[k] > 0 ? 1 : -1; dt[k] = std::fabs(D[k]) > 1e-8f ? 1.f / std::fabs(D[k]) : 1e9f; t[k] = std::fabs(D[k]) > 1e-8f ? (D[k] > 0 ? float(c[k] + 1) - O[k] : O[k] - float(c[k])) * dt[k] : 1e9f; }
		for (;;) { const int ax = t[0] < t[1] ? (t[0] < t[2] ? 0 : 2) : (t[1] < t[2] ? 1 : 2); if (const Slot* q = find(key(c[0], c[1], c[2]))) for (uint32_t i = q->a; i < q->b; ++i) { const Edge& e = tri[items[i]]; const V3 p = cross(d, e.e2); const float det = dot(e.e1, p); if (std::fabs(det) < 1e-9f) continue; const float inv = 1.f / det; const V3 r = o - e.a; const float u = dot(r, p) * inv; if (u < -1e-4f || u > 1.0001f) continue; const V3 w = cross(r, e.e1); const float v = dot(d, w) * inv; if (v < -1e-4f || u + v > 1.0001f) continue; const float h = dot(e.e2, w) * inv; if (h > 1e-5f && h < best) best = h; }
			if (t[ax] >= best) return best; c[ax] += s[ax]; t[ax] += dt[ax]; }
	}
};
} // namespace aether
