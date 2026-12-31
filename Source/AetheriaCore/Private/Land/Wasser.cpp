// Wasser im Land um das Tal: Baender der drei Fluesse, vierzehn Seen, das Westmeer und sein Sturz ueber den Weltrand.
// Ecken wie World::buildWater: u Laufzeit, v quer in m, Farbe r Gefaelle und Gischt, g Naehe zum Rand, b Deckung (darueber die Art: 1.25 Glut, 1.4 Eis, 1.55 Salz)
#include "Land.h"
#include "Aether/World.h"

namespace aether::land {
static void rivers(Mesh& M) {
	for (const LandRiver& r : landRivers()) {
		const uint32_t base = uint32_t(M.v.size()); constexpr int K = 6; const size_t n = r.pts.size(); float run = 0, r0 = 0, s = 0; float L = 0; for (size_t i = 1; i < n; ++i) L += dist(r.pts[i], r.pts[i - 1]);
		std::vector<V3> P; std::vector<float> W; for (size_t i = 0; i + 1 < n; ++i) for (int q = 0; q < 2; ++q) { P.push_back(mix(r.pts[i], r.pts[i + 1], .5f * float(q))); W.push_back(mix(r.w[i], r.w[i + 1], .5f * float(q))); } P.push_back(r.pts[n - 1]); W.push_back(r.w[n - 1]);
		for (size_t i = 0; i < P.size(); ++i) {
			const V3 d = norm(flat(P[std::min(i + 1, P.size() - 1)] - P[i ? i - 1 : 0])), sd{-d.y, d.x, 0}; const float step = i ? dist(P[i], P[i - 1]) : 0, drop = i ? std::max(0.f, P[i - 1].z - P[i].z) / std::max(.1f, distXY(P[i], P[i - 1])) : 0, r1 = mix(r0, sat(drop * 2.4f), .6f); s += step; run += step / waterSpeed((r0 + r1) * .5f); r0 = r1;
			const float open = smooth(0, 3.f, s) * smooth(0, 14.f, L - s); for (int k = 0; k <= K; ++k) { const float t = float(k) / K * 2 - 1; const V3 q = P[i] + sd * (t * (W[i] + 1.1f)); M.add({q - V3{0, 0, .01f}, {0, 0, 1}, run, t * (W[i] + 1.1f), {r1, std::fabs(t), open, 1}}); }
		}
		for (uint32_t i = 0; i + 1 < uint32_t(P.size()); ++i) for (uint32_t k = 0; k < uint32_t(K); ++k) { const uint32_t q = base + i * uint32_t(K + 1) + k; M.quad(q, q + uint32_t(K) + 1, q + uint32_t(K) + 2, q + 1); }
	}
}
static void lake(const Lake& l, Mesh& M) { // Strahlen vom Mittelpunkt bis knapp unter das Ufer
	const int S = l.rx < 12 ? 28 : 64, R = l.rx < 12 ? 4 : 7; const uint32_t base = uint32_t(M.v.size()); const float over = 1.f + 1.6f / std::min(l.rx, l.ry);
	for (int i = 0; i <= S; ++i) { const float a = kTau * float(i % S) / S; const V2 d{std::cos(a), std::sin(a)}; float lo = 0, hi = std::max(l.rx, l.ry) * 1.8f; for (int k = 0; k < 18; ++k) { const float m = (lo + hi) * .5f; (lakeAt(l, l.p.x + d.x * m, l.p.y + d.y * m) < over ? lo : hi) = m; }
		for (int j = 0; j <= R; ++j) { const float t = float(j) / R, r = lo * (1.f - sqr(1.f - t)); M.add({{l.p.x + d.x * r, l.p.y + d.y * r, l.z - .01f}, {0, 0, 1}, d.x * r / waterSpeed(0), d.y * r, {0, sqr(t), 1, 1}}); } }
	for (uint32_t i = 0; i < uint32_t(S); ++i) for (uint32_t j = 0; j < uint32_t(R); ++j) { const uint32_t q = base + i * uint32_t(R + 1) + j; M.quad(q, q + 1, q + uint32_t(R) + 2, q + uint32_t(R) + 1); }
}
static float rimAt(float x, float y) { return landEdge(std::atan2(y, x)) + 3.f; }
static void sea(Mesh& M) { // Netz aus 12 m, am Weltrand auf die Kante gezogen
	constexpr float C = 12.f; const int n = int(kLandR / C) + 2; std::vector<uint32_t> id(size_t((2 * n + 1) * (2 * n + 1)), ~0u); auto at = [&](int i, int j) -> uint32_t& { return id[size_t((j + n) * (2 * n + 1) + i + n)]; };
	std::vector<float> in(id.size(), 99.f); for (int j = -n; j <= n; ++j) for (int i = -n; i <= n; ++i) { const float x = float(i) * C, y = float(j) * C, r = std::sqrt(x * x + y * y); if (r > 300.f && r < kLandR + C) in[size_t((j + n) * (2 * n + 1) + i + n)] = shore(x, y); }
	auto sh = [&](int i, int j) { return in[size_t((j + n) * (2 * n + 1) + i + n)]; }; auto inside = [&](int i, int j) { const float x = float(i) * C, y = float(j) * C; return std::sqrt(x * x + y * y) < rimAt(x, y); };
	auto v = [&](int i, int j) { uint32_t& k = at(i, j); if (k == ~0u) { float x = float(i) * C, y = float(j) * C; const float r = std::sqrt(x * x + y * y), e = rimAt(x, y); if (r > e) { x *= e / r; y *= e / r; } k = M.add({{x, y, kSeaZ - .01f}, {0, 0, 1}, x / waterSpeed(0), y, {.9f * smooth(e - 9.f, e, r), sat(1.f - std::fabs(sh(i, j)) / 26.f), 1, 1}}); } return k; };
	for (int j = -n; j < n; ++j) for (int i = -n; i < n; ++i) { if (std::min({sh(i, j), sh(i + 1, j), sh(i, j + 1), sh(i + 1, j + 1)}) > 5.f || !(inside(i, j) || inside(i + 1, j) || inside(i, j + 1) || inside(i + 1, j + 1))) continue; const uint32_t a = v(i, j), b = v(i + 1, j), c = v(i + 1, j + 1), d = v(i, j + 1); M.quad(a, b, c, d); }
}
static void brink(Mesh& M) { // das Meer stuerzt ueber den Rand ins Wolkenmeer
	constexpr int S = 720, NV = 14; for (int layer = 0; layer < 2; ++layer) { int run = 0; for (int i = 0; i <= S; ++i) {
		const float a = kTau * float(i) / S, e = landEdge(a) + 3.f; const V3 o{std::cos(a), std::sin(a), 0}; const bool wet = shore(o.x * (e - 3.f), o.y * (e - 3.f)) < 0; if (!wet) { run = 0; continue; } const uint32_t s = uint32_t(M.v.size());
		for (int j = 0; j <= NV; ++j) { const float v = float(j) / NV, T = 4.2f * v; M.add({o * (e - .4f * float(layer) + (2.1f + .3f * float(layer)) * T + .5f * std::sin(a * 260.f + 2.f * float(layer)) * v) + V3{0, 0, kSeaZ - 4.9f * T * T}, norm(o + V3{0, 0, .15f}), a * e, T, {float(layer) / 3.f, .3f, v, 1}}); }
		if (run++) for (uint32_t j = 0; j < uint32_t(NV); ++j) { const uint32_t q = s - uint32_t(NV) - 1 + j; M.quad(q, q + 1, q + uint32_t(NV) + 2, q + uint32_t(NV) + 1); } } }
}
void waters(World& w) { rivers(w.sheet("land.fluesse", false)); for (const Lake& l : lakes()) if (l.wann != 1) lake(l, w.sheet(l.rx < 12 && std::string(l.id) == "tuempel" ? "land.tuempel" : "land.see." + std::string(l.id), false)); sea(w.sheet("land.meer", false)); brink(w.sheet("land.meer.sturz", true)); }
} // namespace aether::land
