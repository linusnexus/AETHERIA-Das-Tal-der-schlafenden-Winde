#include "BakeMesh.h"
#include <cstring>
#include <map>

namespace aether {

static uint8_t u8(float f) { return uint8_t(clampf(f * 255.f + .5f, 0, 255)); }
static int8_t i8(float f) { return int8_t(std::lround(clampf(f, -1, 1) * 127.f)); }

std::vector<uint32_t> bakeOrder(const std::vector<uint32_t>& I, size_t nv, int K) {
	const size_t nt = I.size() / 3; std::vector<uint32_t> off(nv + 1, 0), adj(I.size()), live(nv, 0), out; out.reserve(I.size()); for (const uint32_t v : I) ++live[v];
	for (size_t v = 0; v < nv; ++v) off[v + 1] = off[v] + live[v]; { std::vector<uint32_t> at(off.begin(), off.end() - 1); for (size_t i = 0; i < I.size(); ++i) adj[at[I[i]]++] = uint32_t(i / 3); }
	std::vector<int> when(nv, 0); std::vector<uint8_t> done(nt, 0); std::vector<uint32_t> back, ring; int now = K + 1; size_t scan = 0; int64_t f = nv ? int64_t(I.empty() ? 0 : I[0]) : -1;
	while (f >= 0) {
		ring.clear(); for (uint32_t k = off[size_t(f)]; k < off[size_t(f) + 1]; ++k) { const uint32_t t = adj[k]; if (done[t]) continue; done[t] = 1; for (int c = 0; c < 3; ++c) { const uint32_t v = I[size_t(t) * 3 + size_t(c)]; out.push_back(v); back.push_back(v); ring.push_back(v); --live[v]; if (now - when[v] > K) when[v] = now++; } }
		int best = -1; f = -1; for (const uint32_t v : ring) if (live[v]) { int p = 0; if (now - when[v] + 2 * int(live[v]) <= K) p = now - when[v]; if (p > best) { best = p; f = v; } }
		while (f < 0 && !back.empty()) { const uint32_t v = back.back(); back.pop_back(); if (live[v]) f = v; } // Sackgasse: zurueck zu einer eben benutzten Ecke
		while (f < 0 && scan < nv) { if (live[scan]) f = int64_t(scan); else ++scan; }
	}
	return out;
}

static Mesh pick(const Mesh& m, const std::vector<uint32_t>& tri, size_t a, size_t b) { // Dreiecke a..b als eigenes Netz
	Mesh o; std::vector<std::pair<uint32_t, uint32_t>> map; map.reserve((b - a) * 3); for (size_t k = a; k < b; ++k) for (int c = 0; c < 3; ++c) map.push_back({m.i[size_t(tri[k]) * 3 + size_t(c)], 0}); std::sort(map.begin(), map.end()); map.erase(std::unique(map.begin(), map.end()), map.end());
	o.v.reserve(map.size()); for (auto& q : map) { q.second = uint32_t(o.v.size()); o.v.push_back(m.v[q.first]); } o.i.reserve((b - a) * 3); for (size_t k = a; k < b; ++k) for (int c = 0; c < 3; ++c) o.i.push_back(std::lower_bound(map.begin(), map.end(), std::pair<uint32_t, uint32_t>{m.i[size_t(tri[k]) * 3 + size_t(c)], 0})->second);
	return o;
}
void bakeSplit(const Mesh& m, size_t most, float wide, std::vector<Mesh>& out) {
	const size_t n = m.i.size() / 3; if (!n) return; std::vector<uint32_t> tri(n); std::vector<V3> mid(n); for (size_t k = 0; k < n; ++k) { tri[k] = uint32_t(k); mid[k] = (m.v[m.i[k * 3]].p + m.v[m.i[k * 3 + 1]].p + m.v[m.i[k * 3 + 2]].p) * (1.f / 3); }
	std::vector<std::pair<size_t, size_t>> todo{{0, n}}; std::vector<std::pair<size_t, size_t>> leaf;
	while (!todo.empty()) {
		const auto [a, b] = todo.back(); todo.pop_back(); V3 lo = mid[tri[a]], hi = lo; for (size_t k = a; k < b; ++k) { lo = vmin(lo, mid[tri[k]]); hi = vmax(hi, mid[tri[k]]); } const V3 e = hi - lo; const float w = std::max(e.x, std::max(e.y, e.z));
		if (b - a <= most && (w <= wide || b - a <= 500)) { leaf.push_back({a, b}); continue; }
		const int ax = e.x >= e.y && e.x >= e.z ? 0 : e.y >= e.z ? 1 : 2; auto at = [&](uint32_t t) { const V3& p = mid[t]; return ax == 0 ? p.x : ax == 1 ? p.y : p.z; }; const size_t h = a + (b - a) / 2;
		std::nth_element(tri.begin() + ptrdiff_t(a), tri.begin() + ptrdiff_t(h), tri.begin() + ptrdiff_t(b), [&](uint32_t p, uint32_t q) { const float x = at(p), y = at(q); return x < y || (x == y && p < q); }); todo.push_back({h, b}); todo.push_back({a, h});
	}
	for (const auto& [a, b] : leaf) { std::sort(tri.begin() + ptrdiff_t(a), tri.begin() + ptrdiff_t(b)); out.push_back(pick(m, tri, a, b)); }
}

static void ball(const std::vector<V3>& p, float c[3], float& r) { // Kugel: Mitte des Kastens, dann auf die fernsten Punkte zu geschoben
	V3 lo = p[0], hi = p[0]; for (const V3& q : p) { lo = vmin(lo, q); hi = vmax(hi, q); } V3 m = (lo + hi) * .5f, best = m; float br = 1e18f; float step = .5f;
	for (int it = 0; it < 24; ++it) { float far = -1; V3 f = m; for (const V3& q : p) if (const float d = len2(q - m); d > far) { far = d; f = q; } far = std::sqrt(far); if (far < br) { br = far; best = m; } m += (f - m) * (step * .3f); step *= .86f; }
	c[0] = best.x; c[1] = best.y; c[2] = best.z; const V3 k{c[0], c[1], c[2]}; float d = 0; for (const V3& q : p) d = std::max(d, len2(q - k)); r = std::sqrt(d) * 1.0001f + 1e-4f;
}

void BakePack::add(const BakeChunk& c) {
	const Mesh& M = c.m; if (M.i.empty()) return;
	V3 lo{1e9f, 1e9f, 1e9f}, hi = -lo; float u0 = 1e18f, u1 = -1e18f, v0 = 1e18f, v1 = -1e18f; for (const uint32_t k : M.i) { const Vertex& q = M.v[k]; lo = vmin(lo, q.p); hi = vmax(hi, q.p); u0 = std::min(u0, q.u); u1 = std::max(u1, q.u); v0 = std::min(v0, q.v); v1 = std::max(v1, q.v); }
	// Raster: Zweierpotenz, Ursprung selbst auf dem Raster. Alle Bereiche mit gleichem Schritt teilen sich so dieselben Punkte
	auto fit = [](float from, double e) { double s = from; while (e / s > 65533.) s *= 2; return s; }; const V3 e = hi - lo; const double st = fit(c.step > 0 ? c.step : 1.f / 8192.f, std::max(e.x, std::max(e.y, e.z))), us = fit(1.f / 4096.f, std::max(u1 - u0, v1 - v0));
	const double O[3] = {std::floor(lo.x / st) * st, std::floor(lo.y / st) * st, std::floor(lo.z / st) * st}, U[2] = {std::floor(u0 / us) * us, std::floor(v0 / us) * us};
	struct Key { uint16_t p[3], t[2]; int8_t n[4]; uint8_t c[4]; }; static_assert(sizeof(Key) == 18); std::vector<Key> key; std::vector<uint32_t> map(M.v.size(), ~0u), idx; idx.reserve(M.i.size());
	size_t cap = 64; while (cap < M.v.size() * 2) cap *= 2; std::vector<uint32_t> slot(cap, ~0u);
	auto put = [&](uint32_t k) { if (map[k] != ~0u) return map[k]; const Vertex& q = M.v[k]; Key y; const float P[3] = {q.p.x, q.p.y, q.p.z}; for (int a = 0; a < 3; ++a) y.p[a] = uint16_t(std::lround((double(P[a]) - O[a]) / st)); y.t[0] = uint16_t(std::lround((double(q.u) - U[0]) / us)); y.t[1] = uint16_t(std::lround((double(q.v) - U[1]) / us)); const V3 n = aether::norm(q.n); y.n[0] = i8(n.x); y.n[1] = i8(n.y); y.n[2] = i8(n.z); y.n[3] = 0; y.c[0] = u8(std::sqrt(std::max(0.f, q.c.r)) * .8f); y.c[1] = u8(std::sqrt(std::max(0.f, q.c.g)) * .8f); y.c[2] = u8(std::sqrt(std::max(0.f, q.c.b)) * .8f); y.c[3] = u8(q.c.a);
		uint32_t h = bakeCheck(reinterpret_cast<const uint8_t*>(&y), sizeof y); for (;; ++h) { uint32_t& s = slot[h & (cap - 1)]; if (s == ~0u) { s = uint32_t(key.size()); key.push_back(y); return map[k] = s; } if (std::memcmp(&key[s], &y, sizeof y) == 0) return map[k] = s; } };
	for (size_t i = 0; i + 2 < M.i.size(); i += 3) { const uint32_t a = put(M.i[i]), b = put(M.i[i + 1]), d = put(M.i[i + 2]); auto same = [&](uint32_t x, uint32_t y) { return std::memcmp(key[x].p, key[y].p, 6) == 0; }; if (same(a, b) || same(b, d) || same(a, d)) continue; /* im Raster zu einem Strich geworden */ idx.push_back(a); idx.push_back(b); idx.push_back(d); }
	if (idx.empty()) return;
	idx = bakeOrder(idx, key.size()); std::vector<uint32_t> first(key.size(), ~0u), order; for (uint32_t& k : idx) { if (first[k] == ~0u) { first[k] = uint32_t(order.size()); order.push_back(k); } k = first[k]; }
	if (order.size() > kRangeMost) { std::vector<Mesh> half; bakeSplit(M, M.i.size() / 6 + 1, 1e9f, half); for (Mesh& h : half) { BakeChunk q = c; q.m = std::move(h); q.step = float(st); add(q); } return; }
	BakeRange r{}; r.o[0] = float(O[0]); r.o[1] = float(O[1]); r.o[2] = float(O[2]); r.step = float(st); r.uv[0] = float(U[0]); r.uv[1] = float(U[1]); r.uvStep = float(us); r.far = c.far; r.mat = c.mat; r.flags = c.flags; r.show = uint8_t(c.show); r.room = c.room; r.tag = c.tag; r.vn = uint32_t(order.size()); r.in = uint32_t(idx.size());
	std::vector<V3> pts; pts.reserve(order.size()); for (const uint32_t k : order) { const Key& y = key[k]; for (const uint16_t q : y.p) ort.push_back(q); for (const uint16_t q : y.t) uv.push_back(q); for (const int8_t q : y.n) norm.push_back(q); for (const uint8_t q : y.c) farb.push_back(q); pts.push_back({float(O[0] + y.p[0] * st), float(O[1] + y.p[1] * st), float(O[2] + y.p[2] * st)}); }
	ball(pts, r.c, r.r);
	{ V3 s; std::vector<V3> fn; for (size_t i = 0; i < idx.size(); i += 3) { const V3 n = cross(pts[idx[i + 1]] - pts[idx[i]], pts[idx[i + 2]] - pts[idx[i]]); s += n; fn.push_back(aether::norm(n, {0, 0, 0})); } s = aether::norm(s, {0, 0, 0}); int8_t q[3] = {i8(s.x), i8(s.y), i8(s.z)}; const V3 ax = aether::norm(V3{float(q[0]), float(q[1]), float(q[2])}, {0, 0, 0}); float low = 1; for (const V3& n : fn) low = std::min(low, dot(n, ax)); if ((c.flags & kRangeBoth) || len2(ax) < .5f) low = 0; r.cone[0] = q[0]; r.cone[1] = q[1]; r.cone[2] = q[2]; r.cone[3] = int8_t(std::floor(clampf(low - .01f, 0, 1) * 127.f)); }
	starts.push_back(uint32_t(ind.size())); for (const uint32_t k : idx) ind.push_back(uint16_t(k)); ber.push_back(r);
}
void BakePack::append(const BakePack& o) {
	const uint32_t base = uint32_t(ind.size()); auto put = [](auto& a, const auto& b) { a.insert(a.end(), b.begin(), b.end()); }; put(ber, o.ber); put(ort, o.ort); put(uv, o.uv); put(ind, o.ind); put(norm, o.norm); put(farb, o.farb); for (const uint32_t s : o.starts) starts.push_back(base + s);
}
void BakePack::write(BakeWriter& w) const {
	w.add("BER", ber.data(), ber.size(), sizeof(BakeRange), BakeCode::Step32); w.add("ORT", ort.data(), ort.size() / 3, 6, BakeCode::Step16); w.add("UV", uv.data(), uv.size() / 2, 4, BakeCode::Step16); w.add("NORM", norm.data(), norm.size() / 4, 4, BakeCode::Step8); w.add("FARB", farb.data(), farb.size() / 4, 4, BakeCode::Step8); w.add("IND", ind.data(), ind.size() / 3, 6, BakeCode::Index, 0, 0, starts);
}

bool bakeOpen(const std::vector<BakeData>& f, std::vector<BakeChunk>& out) {
	const BakeData* s[6] = {}; static const char* const names[6] = {"BER ", "ORT ", "UV  ", "NORM", "FARB", "IND "}; static const uint32_t wide[6] = {sizeof(BakeRange), 6, 4, 4, 4, 6}; for (const BakeData& q : f) for (int k = 0; k < 6; ++k) if (std::memcmp(q.head.name, names[k], 4) == 0) s[k] = &q; for (int k = 0; k < 6; ++k) if (!s[k] || s[k]->head.stride != wide[k]) return false;
	const BakeRange* R = s[0]->as<BakeRange>(); const uint16_t *P = s[1]->as<uint16_t>(), *T = s[2]->as<uint16_t>(), *I = s[5]->as<uint16_t>(); const int8_t* N = s[3]->as<int8_t>(); const uint8_t* C = s[4]->as<uint8_t>(); size_t v = 0, i = 0; const size_t nv = s[1]->head.n, ni = size_t(s[5]->head.n) * 3; if (s[2]->head.n != nv || s[3]->head.n != nv || s[4]->head.n != nv) return false;
	for (uint32_t k = 0; k < s[0]->head.n; ++k) { const BakeRange& r = R[k]; if (r.vn > nv - v || r.in > ni - i || r.in % 3) return false; BakeChunk c; c.mat = r.mat; c.flags = r.flags; c.show = BakeShow(r.show); c.room = r.room; c.far = r.far; c.step = r.step; c.tag = r.tag; c.m.v.reserve(r.vn); c.m.i.reserve(r.in);
		auto col = [](uint8_t b) { const float q = float(b) / 255.f / .8f; return q * q; }; for (size_t j = v; j < v + r.vn; ++j) c.m.v.push_back({{r.o[0] + float(P[j * 3]) * r.step, r.o[1] + float(P[j * 3 + 1]) * r.step, r.o[2] + float(P[j * 3 + 2]) * r.step}, norm(V3{float(N[j * 4]), float(N[j * 4 + 1]), float(N[j * 4 + 2])}), r.uv[0] + float(T[j * 2]) * r.uvStep, r.uv[1] + float(T[j * 2 + 1]) * r.uvStep, {col(C[j * 4]), col(C[j * 4 + 1]), col(C[j * 4 + 2]), float(C[j * 4 + 3]) / 255.f}});
		for (size_t j = i; j < i + r.in; ++j) { if (I[j] >= r.vn) return false; c.m.i.push_back(I[j]); } v += r.vn; i += r.in; out.push_back(std::move(c)); }
	return v == nv && i == ni;
}

void bakeMeshes(BakeWriter& w, const std::vector<const Mesh*>& m, const std::vector<uint32_t>& tag) { BakePack p; for (size_t i = 0; i < m.size(); ++i) { BakeChunk c; c.m = *m[i]; c.mat = uint8_t(tag[i] & 255); c.tag = tag[i]; p.add(c); } p.write(w); }
bool openMeshes(const std::vector<BakeData>& f, std::vector<Mesh>& m, std::vector<uint32_t>& tag) {
	std::vector<BakeChunk> c; if (!bakeOpen(f, c)) return false; for (BakeChunk& q : c) { if (!tag.empty() && tag.back() == q.tag) { const uint32_t base = uint32_t(m.back().v.size()); m.back().v.insert(m.back().v.end(), q.m.v.begin(), q.m.v.end()); for (const uint32_t k : q.m.i) m.back().i.push_back(base + k); } else { tag.push_back(q.tag); m.push_back(std::move(q.m)); } } return true;
}

} // namespace aether
