#include "Aether/Nearby.h"
#include "Aether/World.h"

namespace aether {
void TriBins::build(const std::vector<Tri>& t) {
	tris = &t; V2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f}; for (const Tri& q : t) for (const V3* p : {&q.a, &q.b, &q.c}) { lo.x = std::min(lo.x, p->x); lo.y = std::min(lo.y, p->y); hi.x = std::max(hi.x, p->x); hi.y = std::max(hi.y, p->y); }
	if (t.empty()) lo = hi = {}; x0 = lo.x - .01f; y0 = lo.y - .01f; nx = int((hi.x - x0) / Cell) + 1; ny = int((hi.y - y0) / Cell) + 1; first.assign(size_t(nx) * size_t(ny) + 1, 0);
	auto over = [&](const Tri& q, auto&& f) { const int ax = int((std::min({q.a.x, q.b.x, q.c.x}) - x0) / Cell), bx = int((std::max({q.a.x, q.b.x, q.c.x}) - x0) / Cell), ay = int((std::min({q.a.y, q.b.y, q.c.y}) - y0) / Cell), by = int((std::max({q.a.y, q.b.y, q.c.y}) - y0) / Cell); for (int y = ay; y <= by; ++y) for (int x = ax; x <= bx; ++x) f(size_t(y) * size_t(nx) + size_t(x)); };
	for (const Tri& q : t) over(q, [&](size_t c) { ++first[c + 1]; }); for (size_t i = 1; i < first.size(); ++i) first[i] += first[i - 1]; id.resize(first.back()); std::vector<uint32_t> at(first.begin(), first.end() - 1); for (uint32_t i = 0; i < t.size(); ++i) over(t[i], [&](size_t c) { id[at[c]++] = i; });
}

void Nearby::build(const TriBins& b, const Terrain* terrain, V3 at, float reach) {
	const float r = reach + .5f; cell = 2 * r / N; lo = at - V3{r, r, r}; const V3 hi = at + V3{r, r, r}; tri.clear(); std::vector<const Tri*> seen; b.each(lo, hi, [&](const Tri& t) { seen.push_back(&t); }); std::sort(seen.begin(), seen.end()); seen.erase(std::unique(seen.begin(), seen.end()), seen.end()); tri.reserve(seen.size()); for (const Tri* t : seen) tri.push_back(*t);
	first.assign(size_t(N) * N * N + 1, 0); auto clampI = [](float v) { return std::clamp(int(v), 0, N - 1); };
	auto over = [&](const Tri& q, auto&& f) { const V3 a = (V3{std::min({q.a.x, q.b.x, q.c.x}), std::min({q.a.y, q.b.y, q.c.y}), std::min({q.a.z, q.b.z, q.c.z})} - lo) * (1 / cell), c = (V3{std::max({q.a.x, q.b.x, q.c.x}), std::max({q.a.y, q.b.y, q.c.y}), std::max({q.a.z, q.b.z, q.c.z})} - lo) * (1 / cell); const V3 n = norm(cross(q.b - q.a, q.c - q.a)); const float w = .87f; const V3 a0 = (q.a - lo) * (1 / cell); const int bx = clampI(c.x), by = clampI(c.y), bz = clampI(c.z);
		for (int z = clampI(a.z); z <= bz; ++z) for (int y = clampI(a.y); y <= by; ++y) for (int x = clampI(a.x); x <= bx; ++x) if (std::fabs(dot(V3{float(x) + .5f, float(y) + .5f, float(z) + .5f} - a0, n)) <= w) f(size_t(z) * N * N + size_t(y) * N + size_t(x)); };
	for (const Tri& q : tri) over(q, [&](size_t c) { ++first[c + 1]; }); for (size_t i = 1; i < first.size(); ++i) first[i] += first[i - 1]; id.resize(first.back()); std::vector<uint32_t> put(first.begin(), first.end() - 1); for (uint32_t i = 0; i < tri.size(); ++i) over(tri[i], [&](size_t c) { id[put[c]++] = i; });
	top = -1e9f; gn = 0; if (terrain && at.z > -60 && at.z < 230) { gn = N + 1; ground.resize(size_t(gn) * size_t(gn)); for (int y = 0; y < gn; ++y) for (int x = 0; x < gn; ++x) top = std::max(top, ground[size_t(y * gn + x)] = terrain->height(lo.x + float(x) * cell, lo.y + float(y) * cell)); }
}

RayHit Nearby::cast(V3 o, V3 d, float maxT) const {
	RayHit r; r.t = maxT; const float ic = 1 / cell; const float O[3] = {(o.x - lo.x) * ic, (o.y - lo.y) * ic, (o.z - lo.z) * ic}, D[3] = {d.x, d.y, d.z}; int c[3], s[3]; float tn[3], dt[3]; for (int k = 0; k < 3; ++k) { c[k] = int(std::floor(O[k])); if (c[k] < 0 || c[k] >= N) { r.p = o + d * maxT; return r; } s[k] = D[k] > 0 ? 1 : -1; dt[k] = std::fabs(D[k]) > 1e-8f ? cell / std::fabs(D[k]) : 1e9f; tn[k] = std::fabs(D[k]) > 1e-8f ? (D[k] > 0 ? float(c[k] + 1) - O[k] : O[k] - float(c[k])) * dt[k] : 1e9f; }
	float t0 = 0; while (t0 <= r.t) {
		const int k = tn[0] < tn[1] ? (tn[0] < tn[2] ? 0 : 2) : tn[1] < tn[2] ? 1 : 2; const float t1 = tn[k]; const size_t cc = size_t(c[2]) * N * N + size_t(c[1]) * N + size_t(c[0]);
		for (uint32_t i = first[cc]; i < first[cc + 1]; ++i) { const Tri& q = tri[id[i]]; const V3 e1 = q.b - q.a, e2 = q.c - q.a, h = cross(d, e2); const float a = dot(e1, h); if (std::fabs(a) < 1e-9f) continue; const float f = 1 / a; const V3 w = o - q.a; const float u = f * dot(w, h); if (u < -1e-5f || u > 1.00001f) continue; const V3 g = cross(w, e1); const float v = f * dot(d, g); if (v < -1e-5f || u + v > 1.00001f) continue; const float t = f * dot(e2, g); if (t > 1e-4f && t < r.t) { r.hit = true; r.t = t; r.n = cross(e1, e2); r.mat = q.mat; r.flags = q.flags; } }
		if (gn && std::min(o.z + d.z * t0, o.z + d.z * std::min(t1, r.t)) < top) { const float tb = std::min(t1, r.t); auto above = [&](float t) { const float x = (o.x + d.x * t - lo.x) * ic, y = (o.y + d.y * t - lo.y) * ic; const int ix = std::clamp(int(x), 0, N - 1), iy = std::clamp(int(y), 0, N - 1); const float fx = x - float(ix), fy = y - float(iy); const float* g = &ground[size_t(iy * gn + ix)]; return o.z + d.z * t - mix(mix(g[0], g[1], fx), mix(g[gn], g[gn + 1], fx), fy); }; const float a = above(t0), b = above(tb); if (a > -.2f && b < 0) { const float t = t0 + (tb - t0) * sat(a / std::max(1e-5f, a - b)); if (t < r.t) { const V3 q = o + d * t; const float x = (q.x - lo.x) * ic, y = (q.y - lo.y) * ic; const int ix = std::clamp(int(x), 0, N - 1), iy = std::clamp(int(y), 0, N - 1); const float* g = &ground[size_t(iy * gn + ix)]; r.hit = true; r.t = t; r.n = V3{(g[0] - g[1]) * ic, (g[0] - g[gn]) * ic, 1}; r.mat = 0; r.flags = 0; } } }
		if (t1 >= r.t) break; t0 = t1; tn[k] += dt[k]; c[k] += s[k]; if (c[k] < 0 || c[k] >= N) break; }
	r.p = o + d * r.t; if (r.hit) { r.n = norm(r.n); if (dot(r.n, d) > 0) r.n = -r.n; } return r;
}
} // namespace aether
