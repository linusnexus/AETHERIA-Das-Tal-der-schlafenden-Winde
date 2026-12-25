// Treffer von Strahl und Kapsel gegen Dreieck und Pfosten. Gemeinsam fuer das Gitter im Tal (Collision) und das Land darum (Outer).
#pragma once
#include "Aether/Outer.h"

namespace aether {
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

inline void segTri(V3 a, V3 b, const V3& t0, const V3& t1, const V3& t2, V3& ps, V3& pt) {
	float best = 1e18f; auto take = [&](V3 s, V3 t) { const float d = len2(s - t); if (d < best) { best = d; ps = s; pt = t; } };
	take(a, closestOnTri(a, t0, t1, t2)); take(b, closestOnTri(b, t0, t1, t2)); V3 c1, c2;
	segSeg(a, b, t0, t1, c1, c2); take(c1, c2); segSeg(a, b, t1, t2, c1, c2); take(c1, c2); segSeg(a, b, t2, t0, c1, c2); take(c1, c2);
	float t; const float L = len(b - a); if (L > 1e-6f && rayTri(a, (b - a) * (1.f / L), t0, t1, t2, t) && t <= L) { const V3 p = a + (b - a) * (t / L); take(p, p); }
}

// Geht dem Strahl zwischen ta und tb durch ein Quadratgitter nach und ruft f(ix, iy, t0, t1) fuer jede Zelle; f liefert false: genug
template <class F> void walkCells(V3 o, V3 d, float ta, float tb, float x0, float y0, float cell, F&& f) {
	const float x = (o.x + d.x * ta - x0) / cell, y = (o.y + d.y * ta - y0) / cell; int i = int(std::floor(x)), j = int(std::floor(y)); const bool mx = std::fabs(d.x) > 1e-7f, my = std::fabs(d.y) > 1e-7f; const int sx = d.x > 0 ? 1 : -1, sy = d.y > 0 ? 1 : -1;
	const float dx = mx ? cell / std::fabs(d.x) : 1e30f, dy = my ? cell / std::fabs(d.y) : 1e30f; float tx = mx ? ta + (d.x > 0 ? float(i + 1) - x : x - float(i)) * dx : 1e30f, ty = my ? ta + (d.y > 0 ? float(j + 1) - y : y - float(j)) * dy : 1e30f, t = ta;
	while (true) { const float n = std::min(tx, ty); if (!f(i, j, t, std::min(n, tb)) || n >= tb) return; if (tx < ty) { i += sx; t = tx; tx += dx; } else { j += sy; t = ty; ty += dy; } }
}

// Kapsel a-b mit Halbmesser r; lo/hi: ihr Kasten, mid: ihre Mitte
struct CapHit {
	V3 a, b, lo, hi, mid; float r; std::vector<Contact>& out;
	CapHit(V3 A, V3 B, float R, std::vector<Contact>& o) : a(A), b(B), lo(vmin(A, B) - V3{R, R, R}), hi(vmax(A, B) + V3{R, R, R}), mid((A + B) * .5f), r(R), out(o) {}
	void tri(const V3& t0, const V3& t1, const V3& t2, uint8_t m, uint8_t f) const {
		if (std::max(t0.z, std::max(t1.z, t2.z)) < lo.z || std::min(t0.z, std::min(t1.z, t2.z)) > hi.z) return;
		V3 ps, pt; segTri(a, b, t0, t1, t2, ps, pt); const V3 d = ps - pt; const float l = len(d); if (l >= r) return;
		const V3 fn = norm(cross(t1 - t0, t2 - t0)); V3 n; float dep;
		if (l > 1e-4f) { n = d * (1.f / l); dep = r - l; } else { n = dot(mid - pt, fn) >= 0 ? fn : -fn; dep = r; }
		out.push_back({n, dep, pt, m, f});
	}
	void post(const Post& q) const {
		const float top = q.p.z + q.h; if (top < lo.z || q.p.z > hi.z) return; V3 s, c; segSeg(a, b, q.p, {q.p.x, q.p.y, top}, s, c);
		if (s.z > top || s.z < q.p.z) { // ueber dem Deckel oder unter dem Fuss: naechster Punkt der Scheibe
			const V3 e = s.z > top ? (a.z < b.z ? a : b) : (a.z < b.z ? b : a), f{q.p.x, q.p.y, s.z > top ? top : q.p.z}; V2 w{e.x - f.x, e.y - f.y}; if (const float m = len(w); m > q.r) w = w * (q.r / m); const V3 k{f.x + w.x, f.y + w.y, f.z}, d = e - k; const float l = len(d); if (l >= r) return;
			if (l > 1e-4f) { out.push_back({d * (1.f / l), r - l, k, q.mat, q.flags}); return; } out.push_back({{0, 0, s.z > top ? 1.f : -1.f}, r, k, q.mat, q.flags}); return;
		}
		const V2 w{s.x - q.p.x, s.y - q.p.y}; const float l = len(w); if (l >= r + q.r) return; const V3 n = l > 1e-4f ? V3{w.x / l, w.y / l, 0} : norm(V3{mid.x - q.p.x, mid.y - q.p.y, 0}, {1, 0, 0});
		out.push_back({n, r + q.r - l, {q.p.x + n.x * q.r, q.p.y + n.y * q.r, s.z}, q.mat, q.flags});
	}
};

inline bool rayPost(V3 o, V3 d, const Post& q, float reach, float& t, V3& n) { // Mantel und Deckel
	bool ok = false; t = reach; const float ox = o.x - q.p.x, oy = o.y - q.p.y, a = d.x * d.x + d.y * d.y, top = q.p.z + q.h;
	if (a > 1e-10f) { const float side = ox * d.y - oy * d.x, D = q.r * q.r * a - side * side; if (D <= 0) return false; const float s = std::sqrt(D), m = -(ox * d.x + oy * d.y);
		for (const float k : {(m - s) / a, (m + s) / a}) if (k > 1e-5f && k < t) { const float z = o.z + d.z * k; if (z < q.p.z || z > top) continue; t = k; n = {(ox + d.x * k) / q.r, (oy + d.y * k) / q.r, 0}; ok = true; } }
	if (std::fabs(d.z) > 1e-8f) { const float k = (top - o.z) / d.z; if (k > 1e-5f && k < t && sqr(ox + d.x * k) + sqr(oy + d.y * k) <= q.r * q.r) { t = k; n = {0, 0, 1}; ok = true; } }
	return ok;
}
struct CapHit; void groundRay(V3 o, V3 d, RayHit& r); void groundCap(const CapHit& h); // Boden des Landes, nur ausserhalb des alten Quadrats (Outer.cpp)
} // namespace aether
