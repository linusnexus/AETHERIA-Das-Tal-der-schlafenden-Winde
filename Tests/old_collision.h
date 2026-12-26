// Die Kollision, wie sie war, bevor es Land um das Tal gab: wortgleich, nur in eigenem Namensraum. Bezug fuer "innen bleibt jede Antwort bitgleich".
#pragma once
#include "Aether/Collision.h"
#include "Aether/Terrain.h"
#include <cmath>

namespace aether::before {
struct Collision {
	void build(const Terrain* t, std::vector<Tri> tris);
	void addTris(const std::vector<Tri>& t);          // Spielerbauten, Wurzeln, Eis
	void removeFrom(size_t first);                     // entfernt alles ab Index first
	size_t count() const { return tris.size(); } const std::vector<Tri>& all() const { return tris; }
	RayHit ray(V3 o, V3 d, float maxT, bool camera = false) const;
	// Kapsel (Segment a-b, Radius r) gegen die Welt
	void capsule(V3 a, V3 b, float r, std::vector<Contact>& out) const;
	bool overlaps(V3 lo, V3 hi, V3 a, V3 b, float r) const;
	std::vector<DynBox> boxes;
private:
	const Terrain* terr = nullptr;
	std::vector<Tri> tris;
	// Je Welt ein eigenes Gitter: was uebereinander liegt, kostet einander nichts
	struct Layer { float z0, z1, cell, half; int n; std::vector<std::vector<uint32_t>> grid; int at(float v) const { return std::clamp(int((v + half) / cell), 0, n - 1); } };
	Layer lay[3] = {{-1e9f, -60.f, 4.f, 400.f, 200, {}}, {-60.f, 230.f, 2.f, 340.f, 340, {}}, {230.f, 1e9f, 4.f, 640.f, 320, {}}};
	void insert(uint32_t i);
	template <class F> void terrainTris(float x0, float y0, float x1, float y1, F&& f) const;
};
inline void segSeg(V3 p1, V3 q1, V3 p2, V3 q2, V3& c1, V3& c2) {
	const V3 d1 = q1 - p1, d2 = q2 - p2, r = p1 - p2; const float a = dot(d1, d1), e = dot(d2, d2), f = dot(d2, r); float s = 0, t = 0;
	if (a <= 1e-9f && e <= 1e-9f) { c1 = p1; c2 = p2; return; }
	if (a <= 1e-9f) t = sat(f / e);
	else { const float c = dot(d1, r); if (e <= 1e-9f) s = sat(-c / a); else { const float b = dot(d1, d2), den = a * e - b * b; s = den > 1e-9f ? sat((b * f - c * e) / den) : 0; t = (b * s + f) / e; if (t < 0) { t = 0; s = sat(-c / a); } else if (t > 1) { t = 1; s = sat((b - c) / a); } } }
	c1 = p1 + d1 * s; c2 = p2 + d2 * t;
}

inline bool rayTri(V3 o, V3 d, const V3& a, const V3& b, const V3& c, float& t) {
	const V3 e1 = b - a, e2 = c - a, p = cross(d, e2); const float det = dot(e1, p); if (std::fabs(det) < 1e-9f) return false;
	const float inv = 1.f / det; const V3 s = o - a; const float u = dot(s, p) * inv; if (u < -1e-4f || u > 1.0001f) return false;
	const V3 q = cross(s, e1); const float v = dot(d, q) * inv; if (v < -1e-4f || u + v > 1.0001f) return false; t = dot(e2, q) * inv; return t > 1e-5f;
}

inline void Collision::build(const Terrain* t, std::vector<Tri> in) { terr = t; tris = std::move(in); for (Layer& L : lay) L.grid.assign(size_t(L.n) * size_t(L.n), {}); for (uint32_t i = 0; i < tris.size(); ++i) insert(i); }
inline void Collision::insert(uint32_t i) {
	const Tri& t = tris[i]; const V3 lo = vmin(t.a, vmin(t.b, t.c)), hi = vmax(t.a, vmax(t.b, t.c));
	for (Layer& L : lay) if (hi.z >= L.z0 && lo.z <= L.z1) for (int y = L.at(lo.y), y1 = L.at(hi.y); y <= y1; ++y) for (int x = L.at(lo.x), x1 = L.at(hi.x); x <= x1; ++x) L.grid[size_t(y) * size_t(L.n) + size_t(x)].push_back(i);
}
inline void Collision::addTris(const std::vector<Tri>& t) { for (const Tri& q : t) { tris.push_back(q); insert(uint32_t(tris.size() - 1)); } }
inline void Collision::removeFrom(size_t first) { tris.resize(std::min(first, tris.size())); for (Layer& L : lay) for (auto& c : L.grid) c.erase(std::remove_if(c.begin(), c.end(), [&](uint32_t i) { return i >= first; }), c.end()); }

template <class F> void Collision::terrainTris(float x0, float y0, float x1, float y1, F&& f) const {
	if (!terr) return; constexpr float C = Terrain::kCell, H = Terrain::kHalf;
	const int ix0 = std::clamp(int(std::floor((x0 + H) / C)), 0, Terrain::N - 1), ix1 = std::clamp(int(std::floor((x1 + H) / C)), 0, Terrain::N - 1), iy0 = std::clamp(int(std::floor((y0 + H) / C)), 0, Terrain::N - 1), iy1 = std::clamp(int(std::floor((y1 + H) / C)), 0, Terrain::N - 1);
	for (int y = iy0; y <= iy1; ++y) for (int x = ix0; x <= ix1; ++x) {
		if (!terr->cellVisible(x, y)) continue;
		const float X = float(x) * C - H, Y = float(y) * C - H; const V3 a{X, Y, terr->at(x, y)}, b{X + C, Y, terr->at(x + 1, y)}, c{X + C, Y + C, terr->at(x + 1, y + 1)}, d{X, Y + C, terr->at(x, y + 1)};
		f(a, b, c); f(a, c, d);
	}
}

inline RayHit Collision::ray(V3 o, V3 d, float maxT, bool camera) const {
	RayHit r; r.t = maxT; d = norm(d);
	auto testTri = [&](const V3& a, const V3& b, const V3& c, uint8_t m, uint8_t f) { float t; if ((!camera || !(f & kTriThin) || m == uint8_t(Mat::Glass)) && rayTri(o, d, a, b, c, t) && t < r.t) { r.hit = true; r.t = t; r.n = norm(cross(b - a, c - a)); r.mat = m; r.flags = f; } };
	// 2D-DDA durch das Dreiecksgitter jeder Welt, die der Strahl beruehrt
	for (const Layer& L : lay) {
		float ta = 0, tb = maxT; if (std::fabs(d.z) > 1e-8f) { float a = (L.z0 - o.z) / d.z, b = (L.z1 - o.z) / d.z; if (a > b) std::swap(a, b); ta = std::max(ta, a); tb = std::min(tb, b); } else if (o.z < L.z0 || o.z > L.z1) continue; if (ta > tb || ta > r.t) continue;
		const float x = (o.x + d.x * ta + L.half) / L.cell, y = (o.y + d.y * ta + L.half) / L.cell; int ix = int(std::floor(x)), iy = int(std::floor(y)); const int sx = d.x > 0 ? 1 : -1, sy = d.y > 0 ? 1 : -1; const bool ground = &L == &lay[1];
		const float ddx = std::fabs(d.x) > 1e-8f ? L.cell / std::fabs(d.x) : 1e9f, ddy = std::fabs(d.y) > 1e-8f ? L.cell / std::fabs(d.y) : 1e9f;
		float tx = std::fabs(d.x) > 1e-8f ? ta + (d.x > 0 ? (float(ix + 1) - x) : (x - float(ix))) * ddx : 1e9f, ty = std::fabs(d.y) > 1e-8f ? ta + (d.y > 0 ? (float(iy + 1) - y) : (y - float(iy))) * ddy : 1e9f; float t = ta;
	while (t <= r.t && t <= tb) {
		const float tn = std::min(tx, ty);
		if (ix >= 0 && iy >= 0 && ix < L.n && iy < L.n && !L.grid.empty()) for (uint32_t i : L.grid[size_t(iy) * size_t(L.n) + size_t(ix)]) { const Tri& q = tris[i]; testTri(q.a, q.b, q.c, q.mat, q.flags); }
		if (ground) { const float t1 = std::min(tn, r.t); const V3 p0 = o + d * t, p1 = o + d * t1; terrainTris(std::min(p0.x, p1.x), std::min(p0.y, p1.y), std::max(p0.x, p1.x), std::max(p0.y, p1.y), [&](const V3& a, const V3& b, const V3& c) { testTri(a, b, c, uint8_t(Mat::Terrain), 0); }); }
		if (tn > r.t) break;
		if (tx < ty) { ix += sx; t = tx; tx += ddx; } else { iy += sy; t = ty; ty += ddy; }
	}
	}
	for (const DynBox& b : boxes) if (b.on && !(camera && (b.flags & kTriThin))) {
		if (len2(o + d * clampf(dot(b.c - o, d), 0, r.t) - b.c) > len2(b.h) * 1.01f) continue; // weit am Strahl vorbei
		const V3 lo = rot(b.q.inv(), o - b.c), ld = rot(b.q.inv(), d); float t0 = 0, t1 = r.t; int ax = -1; const float O[3] = {lo.x, lo.y, lo.z}, D[3] = {ld.x, ld.y, ld.z}, H[3] = {b.h.x, b.h.y, b.h.z}; bool ok = true;
		for (int k = 0; k < 3 && ok; ++k) { if (std::fabs(D[k]) < 1e-8f) { ok = std::fabs(O[k]) <= H[k]; continue; } float a = (-H[k] - O[k]) / D[k], c = (H[k] - O[k]) / D[k]; if (a > c) std::swap(a, c); if (a > t0) { t0 = a; ax = k; } t1 = std::min(t1, c); ok = t0 <= t1; }
		if (ok && b.rim) { // Umriss: der Strahl wird an jeder Kante beschnitten
			V3 en; bool edge = false; const auto& R = *b.rim; for (size_t i = 0; i < R.size() && ok; ++i) { const V2 e = R[(i + 1) % R.size()] - R[i]; const float el = std::max(1e-6f, len(e)); const V2 m{e.y / el, -e.x / el}; const float s = dot(V2{lo.x, lo.y} - R[i], m), v = dot(V2{ld.x, ld.y}, m); if (std::fabs(v) < 1e-8f) { ok = s <= 0; continue; } const float c = -s / v; if (v < 0) { if (c > t0) { t0 = c; en = {m.x, m.y, 0}; edge = true; } } else t1 = std::min(t1, c); ok = t0 <= t1; }
			if (ok && edge) { r.hit = true; r.t = t0; r.n = rot(b.q, en); r.mat = b.mat; r.flags = b.flags; continue; }
		}
		if (ok && ax >= 0) { float n[3] = {0, 0, 0}; n[ax] = D[ax] > 0 ? -1.f : 1.f; r.hit = true; r.t = t0; r.n = rot(b.q, {n[0], n[1], n[2]}); r.mat = b.mat; r.flags = b.flags; }
	}
	r.p = o + d * r.t; if (dot(r.n, d) > 0) r.n = -r.n; return r;
}

inline void segTri(V3 a, V3 b, const V3& t0, const V3& t1, const V3& t2, V3& ps, V3& pt) {
	float best = 1e18f; auto take = [&](V3 s, V3 t) { const float d = len2(s - t); if (d < best) { best = d; ps = s; pt = t; } };
	take(a, closestOnTri(a, t0, t1, t2)); take(b, closestOnTri(b, t0, t1, t2)); V3 c1, c2;
	segSeg(a, b, t0, t1, c1, c2); take(c1, c2); segSeg(a, b, t1, t2, c1, c2); take(c1, c2); segSeg(a, b, t2, t0, c1, c2); take(c1, c2);
	float t; const float L = len(b - a); if (L > 1e-6f && rayTri(a, (b - a) * (1.f / L), t0, t1, t2, t) && t <= L) { const V3 p = a + (b - a) * (t / L); take(p, p); }
}

inline V2 rimNear(const std::vector<V2>& R, V2 q) { // naechster Punkt eines gewoelbten Umrisses
	bool in = true; float bd = 1e18f; V2 best = q; for (size_t i = 0; i < R.size(); ++i) { const V2 a = R[i], e = R[(i + 1) % R.size()] - a, d = q - a; if (e.x * d.y - e.y * d.x >= 0) continue; in = false; const V2 c = a + e * sat(dot(d, e) / std::max(1e-9f, dot(e, e))); if (const float l = dot(q - c, q - c); l < bd) { bd = l; best = c; } } return in ? q : best;
}
inline void Collision::capsule(V3 a, V3 b, float r, std::vector<Contact>& out) const {
	const V3 lo = vmin(a, b) - V3{r, r, r}, hi = vmax(a, b) + V3{r, r, r}; const V3 mid = (a + b) * .5f;
	auto test = [&](const V3& t0, const V3& t1, const V3& t2, uint8_t m, uint8_t f) {
		if (std::max(t0.z, std::max(t1.z, t2.z)) < lo.z || std::min(t0.z, std::min(t1.z, t2.z)) > hi.z) return;
		V3 ps, pt; segTri(a, b, t0, t1, t2, ps, pt); const V3 d = ps - pt; const float l = len(d); if (l >= r) return;
		const V3 fn = norm(cross(t1 - t0, t2 - t0)); V3 n; float dep;
		if (l > 1e-4f) { n = d * (1.f / l); dep = r - l; } else { n = dot(mid - pt, fn) >= 0 ? fn : -fn; dep = r; }
		out.push_back({n, dep, pt, m, f});
	};
	bool below = false; // schon in der Welt darunter gesucht: was hineinragt, ist dort erledigt
	for (const Layer& L : lay) if (!L.grid.empty() && hi.z >= L.z0 && lo.z < L.z1) { for (int y = L.at(lo.y), y1 = L.at(hi.y); y <= y1; ++y) for (int x = L.at(lo.x), x1 = L.at(hi.x); x <= x1; ++x) for (uint32_t i : L.grid[size_t(y) * size_t(L.n) + size_t(x)]) { const Tri& q = tris[i]; if (below && std::min(q.a.z, std::min(q.b.z, q.c.z)) < L.z0) continue; test(q.a, q.b, q.c, q.mat, q.flags); } below = true; }
	if (hi.z >= lay[1].z0 && lo.z < lay[1].z1) terrainTris(lo.x, lo.y, hi.x, hi.y, [&](const V3& p, const V3& q, const V3& s) { test(p, q, s, uint8_t(Mat::Terrain), 0); });
	const float reach = len(b - a) * .5f + r; for (const DynBox& bx : boxes) if (bx.on) {
		{ const float q = reach + len(bx.h); if (len2(mid - bx.c) > q * q) continue; }
		// Kapsel als Punktkette gegen Quader
		const int K = 5; for (int k = 0; k <= K; ++k) {
			const V3 p = mix(a, b, float(k) / float(K)); const V3 l = rot(bx.q.inv(), p - bx.c); V3 c{clampf(l.x, -bx.h.x, bx.h.x), clampf(l.y, -bx.h.y, bx.h.y), clampf(l.z, -bx.h.z, bx.h.z)}; if (bx.rim) { const V2 q = rimNear(*bx.rim, {l.x, l.y}); c.x = q.x; c.y = q.y; } const V3 d = l - c; const float L = len(d);
			if (L >= r || L < 1e-5f) continue; out.push_back({rot(bx.q, d * (1.f / L)), r - L, bx.c + rot(bx.q, c), bx.mat, bx.flags});
		}
	}
}

inline bool Collision::overlaps(V3 lo, V3 hi, V3 a, V3 b, float r) const { // nur statische Dreiecke
	(void)lo; (void)hi; std::vector<Contact> c; capsule(a, b, r, c); for (const Contact& k : c) if (k.depth > .02f) return true; return false;
}

} // namespace aether::before
