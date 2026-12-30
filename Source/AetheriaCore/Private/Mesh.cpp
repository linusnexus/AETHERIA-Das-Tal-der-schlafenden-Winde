#include "Aether/Mesh.h"
#include <unordered_map>

namespace aether {

const char* matName(Mat m) {
	static const char* n[] = {"Terrain", "Rock", "Planks", "Timber", "Plaster", "Stone", "Shingle", "Floor", "Brass", "Iron", "Cloth", "Log", "Rope", "Glass", "Paper",
	                          "Water", "Foliage", "Grass", "Bark", "Skin", "Hair", "Eye", "Glow", "Vfx", "Leather", "Cloud", "Glaze", "Marble", "Crystal", "Fur"};
	return n[size_t(m)];
}

void Mesh::append(const Mesh& o, const Xf& x, float scale) {
	const uint32_t base = uint32_t(v.size()); const auto platz = [](auto& a, size_t n) { if (a.capacity() < n) a.reserve(std::max(a.capacity() * 3 / 2, n)); }; // reserve allein nimmt genau n: tausend Halme hintereinander kopierten tausendmal alles
	platz(v, v.size() + o.v.size());
	for (Vertex q : o.v) { q.p = x.at(q.p * scale); q.n = x.dir(q.n); v.push_back(q); }
	platz(i, i.size() + o.i.size());
	for (uint32_t k : o.i) i.push_back(base + k);
}

void Mesh::smoothNormals(bool weld) {
	for (Vertex& q : v) q.n = {};
	for (size_t k = 0; k + 2 < i.size(); k += 3) {
		const V3 n = cross(v[i[k + 1]].p - v[i[k]].p, v[i[k + 2]].p - v[i[k]].p);
		for (int j = 0; j < 3; ++j) v[i[k + size_t(j)]].n += n;
	}
	if (weld) {
		struct H { size_t operator()(uint64_t k) const { return size_t(k * 11400714819323198485ull); } };
		std::unordered_map<uint64_t, V3, H> acc;
		auto key = [](V3 p) { auto q = [](float f) { return uint64_t(int64_t(std::lround(f * 500.f)) & 0x1fffff); }; return q(p.x) | (q(p.y) << 21) | (q(p.z) << 42); };
		for (const Vertex& q : v) acc[key(q.p)] += q.n;
		for (Vertex& q : v) q.n = acc[key(q.p)];
	}
	for (Vertex& q : v) q.n = norm(q.n);
}

size_t Geo::triangles() const { size_t n = 0; for (const Mesh& k : m) n += k.i.size() / 3; return n; }

void Kit::colTri(V3 a, V3 b, V3 c, Mat m) { g.col.push_back({xf.at(a), xf.at(b), xf.at(c), uint8_t(m), flags}); }

void Kit::colBox(V3 c, V3 h, Mat m, Quat q) {
	auto P = [&](int sx, int sy, int sz) { return c + rot(q, V3{h.x * float(sx), h.y * float(sy), h.z * float(sz)}); };
	auto face = [&](V3 a, V3 b, V3 d, V3 e) { colTri(a, b, d, m); colTri(a, d, e, m); };
	face(P(1, -1, -1), P(1, 1, -1), P(1, 1, 1), P(1, -1, 1));
	face(P(-1, 1, -1), P(-1, -1, -1), P(-1, -1, 1), P(-1, 1, 1));
	face(P(1, 1, -1), P(-1, 1, -1), P(-1, 1, 1), P(1, 1, 1));
	face(P(-1, -1, -1), P(1, -1, -1), P(1, -1, 1), P(-1, -1, 1));
	face(P(-1, -1, 1), P(1, -1, 1), P(1, 1, 1), P(-1, 1, 1));
	face(P(-1, 1, -1), P(1, 1, -1), P(1, -1, -1), P(-1, -1, -1));
}

void Kit::box(Mat m, V3 c, V3 h, Col col, float bevel, Quat q) {
	Mesh& M = g[m];
	const float ou = rng.range(0, 37), ov = rng.range(0, 37);
	const int L = h.x >= h.y && h.x >= h.z ? 0 : (h.y >= h.z ? 1 : 2);
	const float hh[3] = {h.x, h.y, h.z};
	const float b = bevel <= kante ? 0.f : std::min(bevel, .45f * std::min(h.x, std::min(h.y, h.z)));
	auto vec = [](const float* f) { return V3{f[0], f[1], f[2]}; };
	auto put = [&](V3 lp, V3 ln, int ax) {
		const float pv[3] = {lp.x, lp.y, lp.z};
		int A = (ax + 1) % 3, B = (ax + 2) % 3; if (B == L) std::swap(A, B); if (m == Mat::Stone && ax != 2) { A = 1 - ax; B = 2; } // Lagerfugen liegen waagrecht
		return M.add({xf.at(c + rot(q, lp)), xf.dir(rot(q, ln)), pv[A] + ou, pv[B] + ov + float(ax) * 3.1f, col});
	};
	for (int ax = 0; ax < 3; ++ax) for (int s = -1; s <= 1; s += 2) {
		const int A = (ax + 1) % 3, B = (ax + 2) % 3;
		float n[3] = {0, 0, 0}; n[ax] = float(s);
		uint32_t id[4]; const int sg[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
		for (int k = 0; k < 4; ++k) { float p[3]; p[ax] = hh[ax] * float(s); p[A] = (hh[A] - b) * float(sg[k][0]); p[B] = (hh[B] - b) * float(sg[k][1]); id[k] = put(vec(p), vec(n), ax); }
		if (s > 0) M.quad(id[0], id[1], id[2], id[3]); else M.quad(id[3], id[2], id[1], id[0]);
	}
	if (b > 0) {
		// Kanten
		for (int e = 0; e < 3; ++e) for (int s1 = -1; s1 <= 1; s1 += 2) for (int s2 = -1; s2 <= 1; s2 += 2) {
			const int A = (e + 1) % 3, B = (e + 2) % 3;
			float n[3] = {0, 0, 0}; n[A] = .7071f * float(s1); n[B] = .7071f * float(s2);
			auto P = [&](bool onA, float along) { float p[3]; p[e] = (hh[e] - b) * along; p[A] = (hh[A] - (onA ? 0 : b)) * float(s1); p[B] = (hh[B] - (onA ? b : 0)) * float(s2); return put(vec(p), vec(n), A); };
			const uint32_t a0 = P(true, -1), a1 = P(true, 1), b0 = P(false, -1), b1 = P(false, 1);
			if (s1 * s2 > 0) M.quad(a0, b0, b1, a1); else M.quad(a0, a1, b1, b0);
		}
		for (int k = 0; k < 8; ++k) {
			const float sx = k & 1 ? 1.f : -1.f, sy = k & 2 ? 1.f : -1.f, sz = k & 4 ? 1.f : -1.f;
			const V3 n = V3{sx, sy, sz} * .57735f;
			const uint32_t a = put({h.x * sx, (h.y - b) * sy, (h.z - b) * sz}, n, 0), d = put({(h.x - b) * sx, h.y * sy, (h.z - b) * sz}, n, 0), e = put({(h.x - b) * sx, (h.y - b) * sy, h.z * sz}, n, 0);
			if (sx * sy * sz > 0) M.tri(a, d, e); else M.tri(a, e, d);
		}
	}
	if (collide) colBox(c, h, m, q);
}

void Kit::beam(Mat m, V3 a, V3 b, float w, float h, Col col, float bevel, V3 up) {
	const V3 d = b - a; box(m, (a + b) * .5f, {len(d) * .5f, w * .5f, h * .5f}, col, bevel, lookQuat(d, up));
}

void Kit::tube(Mat m, V3 a, V3 b, float r0, float r1, int seg, Col col, bool caps) {
	Mesh& M = g[m]; const V3 d = norm(b - a); const Quat q = lookQuat(d); const float L = len(b - a), ov = rng.range(0, 20);
	const uint32_t base = uint32_t(M.v.size());
	const float nx = (r0 - r1) / std::max(L, 1e-4f);
	for (int k = 0; k <= seg; ++k) {
		const float t = kTau * float(k) / float(seg); const V3 o = rot(q, {0, std::cos(t), std::sin(t)}); const V3 n = norm(o + d * nx);
		M.add({xf.at(a + o * r0), xf.dir(n), ov, t * r0, col}); M.add({xf.at(b + o * r1), xf.dir(n), ov + L, t * r0, col});
	}
	for (int k = 0; k < seg; ++k) { const uint32_t s = base + uint32_t(k) * 2; M.quad(s, s + 2, s + 3, s + 1); }
	if (caps) for (int e = 0; e < 2; ++e) {
		const V3 c = e ? b : a, n = e ? d : -d; const float r = e ? r1 : r0; if (r < 1e-3f) continue;
		const uint32_t ci = M.add({xf.at(c), xf.dir(n), 0, 0, col}); const uint32_t f = uint32_t(M.v.size());
		for (int k = 0; k <= seg; ++k) { const float t = kTau * float(k) / float(seg); const V3 o = rot(q, {0, std::cos(t), std::sin(t)}) * r; M.add({xf.at(c + o), xf.dir(n), std::cos(t) * r, std::sin(t) * r, col}); }
		for (uint32_t k = 0; k < uint32_t(seg); ++k) { if (e) M.tri(ci, f + k, f + k + 1); else M.tri(ci, f + k + 1, f + k); }
	}
	if (collide) {
		const int cs = std::min(seg, 6);
		for (int k = 0; k < cs; ++k) {
			const float t0 = kTau * float(k) / float(cs), t1 = kTau * float(k + 1) / float(cs);
			const V3 o0 = rot(q, {0, std::cos(t0), std::sin(t0)}), o1 = rot(q, {0, std::cos(t1), std::sin(t1)});
			colTri(a + o0 * r0, a + o1 * r0, b + o1 * r1, m); colTri(a + o0 * r0, b + o1 * r1, b + o0 * r1, m);
			if (caps) { colTri(b, b + o0 * r1, b + o1 * r1, m); colTri(a, a + o1 * r0, a + o0 * r0, m); }
		}
	}
}

void Kit::path(Mat m, const std::vector<V3>& pts, float r, int seg, Col col, float r1) {
	const size_t n = pts.size(); if (n < 2) return; if (r1 < 0) r1 = r; Mesh& M = g[m]; std::vector<float> at(n, 0.f); for (size_t k = 1; k < n; ++k) at[k] = at[k - 1] + len(pts[k] - pts[k - 1]);
	const float L = std::max(at[n - 1], 1e-4f), ov = rng.range(0, 20); for (size_t k = 2; k < n; ++k) rng.next(); // gleich viele Zufallszahlen wie frueher ein Rohr je Abschnitt: alles danach bleibt am Platz
	const int cs = std::min(seg, 6); std::vector<V3> c0, c1; V3 s = rot(lookQuat(norm(pts[1] - pts[0])), {0, 1, 0}); const uint32_t base = uint32_t(M.v.size());
	for (size_t k = 0; k < n; ++k) { // Rahmen wandert drehungsfrei mit, Ringe stehen in der Winkelhalbierenden
		const V3 d = norm((k + 1 < n ? norm(pts[k + 1] - pts[k]) : V3{}) + (k ? norm(pts[k] - pts[k - 1]) : V3{})); s = norm(s - d * dot(s, d)); const V3 u = cross(d, s); float q = mix(r, r1, at[k] / L); if (m == Mat::Bark && seg > 5) q *= 1 + .10f * std::sin(at[k] * 9.f + ov) + .07f * std::sin(at[k] * 23.f + ov * 3);
		for (int j = 0; j <= seg; ++j) { const float t = kTau * float(j) / float(seg); const V3 o = s * std::cos(t) + u * std::sin(t); M.add({xf.at(pts[k] + o * q), xf.dir(o), ov + at[k], t * r, col}); }
		if (k) for (int j = 0; j < seg; ++j) { const uint32_t a = base + uint32_t(k - 1) * uint32_t(seg + 1) + uint32_t(j), b = a + uint32_t(seg + 1); M.quad(a, a + 1, b + 1, b); }
		if (collide) { c1.clear(); for (int j = 0; j < cs; ++j) { const float t = kTau * float(j) / float(cs); c1.push_back(pts[k] + (s * std::cos(t) + u * std::sin(t)) * q); } if (k) for (int j = 0; j < cs; ++j) { const size_t e = size_t(j), f = size_t((j + 1) % cs); colTri(c0[e], c0[f], c1[f], m); colTri(c0[e], c1[f], c1[e], m); } c0 = c1; }
	}
	for (int e = 0; e < 2; ++e) { // Enden schliessen
		const size_t k = e ? n - 1 : 0; const V3 d = e ? norm(pts[k] - pts[k - 1]) : norm(pts[0] - pts[1]); const uint32_t ring = base + uint32_t(k) * uint32_t(seg + 1); const float q = e ? r1 : r; const uint32_t ci = M.add({xf.at(pts[k] + d * (q * .45f)), xf.dir(d), 0, 0, col}), f = uint32_t(M.v.size());
		for (int j = 0; j <= seg; ++j) { Vertex v = M.v[ring + uint32_t(j)]; v.n = norm(v.n + xf.dir(d)); M.add(v); } for (uint32_t j = 0; j < uint32_t(seg); ++j) { if (e) M.tri(ci, f + j, f + j + 1); else M.tri(ci, f + j + 1, f + j); }
	}
}

void Kit::quad(Mat m, V3 a, V3 b, V3 c, V3 d, Col col, bool twoSided) {
	Mesh& M = g[m]; const V3 n = norm(cross(b - a, c - a)); const float U = len(b - a), W = len(d - a);
	for (int s = 0; s < (twoSided ? 2 : 1); ++s) {
		const V3 nn = xf.dir(s ? -n : n);
		const uint32_t i0 = M.add({xf.at(a), nn, 0, 0, col}), i1 = M.add({xf.at(b), nn, U, 0, col}), i2 = M.add({xf.at(c), nn, U, W, col}), i3 = M.add({xf.at(d), nn, 0, W, col});
		if (s) M.quad(i3, i2, i1, i0); else M.quad(i0, i1, i2, i3);
	}
	if (collide) { colTri(a, b, c, m); colTri(a, c, d, m); }
}

void Kit::triFace(Mat m, V3 a, V3 b, V3 c, Col col) {
	Mesh& M = g[m]; const V3 n = xf.dir(norm(cross(b - a, c - a))); const V3 ux = norm(b - a), uy = cross(norm(cross(b - a, c - a)), ux);
	const uint32_t i0 = M.add({xf.at(a), n, 0, 0, col}), i1 = M.add({xf.at(b), n, len(b - a), 0, col}), i2 = M.add({xf.at(c), n, dot(c - a, ux), dot(c - a, uy), col});
	M.tri(i0, i1, i2); if (collide) colTri(a, b, c, m);
}

void Kit::sphere(Mat m, V3 c, V3 r, int seg, Col col) {
	Mesh& M = g[m]; const int rows = std::max(3, seg / 2); const uint32_t base = uint32_t(M.v.size());
	for (int j = 0; j <= rows; ++j) for (int k = 0; k <= seg; ++k) {
		const float a = kPi * float(j) / float(rows), t = kTau * float(k) / float(seg);
		const V3 o{std::sin(a) * std::cos(t), std::sin(a) * std::sin(t), std::cos(a)};
		M.add({xf.at(c + o * r), xf.dir(norm(V3{o.x / r.x, o.y / r.y, o.z / r.z})), t * r.x, a * r.z, col});
	}
	const uint32_t w = uint32_t(seg) + 1;
	for (uint32_t j = 0; j < uint32_t(rows); ++j) for (uint32_t k = 0; k < uint32_t(seg); ++k) {
		const uint32_t s = base + j * w + k; if (j > 0) M.tri(s, s + w, s + 1); if (j + 1 < uint32_t(rows)) M.tri(s + 1, s + w, s + w + 1);
	}
	if (collide) colBox(c, r * .8f, m);
}

void Kit::lathe(Mat m, V3 c, const std::vector<V2>& prof, int seg, Col col, Quat q, int colSeg) {
	Mesh& M = g[m]; const uint32_t base = uint32_t(M.v.size()); const size_t n = prof.size(); float vv = 0, rmax = 0;
	for (size_t j = 0; j < n; ++j) {
		const V2 t0 = j ? prof[j] - prof[j - 1] : prof[1] - prof[0], t1 = j + 1 < n ? prof[j + 1] - prof[j] : t0; const V2 t = t0 + t1; const float l = std::max(1e-6f, len(t));
		if (j) vv += len(t0); rmax = std::max(rmax, prof[j].x);
		for (int k = 0; k <= seg; ++k) {
			const float a = kTau * float(k) / float(seg), ca = std::cos(a), sa = std::sin(a);
			M.add({xf.at(c + rot(q, {ca * prof[j].x, sa * prof[j].x, prof[j].y})), xf.dir(rot(q, V3{ca * t.y / l, sa * t.y / l, -t.x / l})), a * .5f, vv, col});
		}
	}
	const uint32_t w = uint32_t(seg) + 1;
	for (uint32_t j = 0; j + 1 < uint32_t(n); ++j) for (uint32_t k = 0; k < uint32_t(seg); ++k) { const uint32_t s = base + j * w + k; M.quad(s, s + 1, s + w + 1, s + w); }
	if (collide && colSeg > 0) for (size_t j = 0; j + 1 < n; ++j) for (int k = 0; k < colSeg; ++k) {
		auto at = [&](size_t i, int s) { const float a = kTau * float(s) / float(colSeg); return c + rot(q, {std::cos(a) * prof[i].x, std::sin(a) * prof[i].x, prof[i].y}); };
		const V3 a = at(j, k), b = at(j, k + 1), d = at(j + 1, k + 1), e = at(j + 1, k); if (prof[j].x > 1e-4f) colTri(a, b, d, m); if (prof[j + 1].x > 1e-4f) colTri(a, d, e, m);
	}
	else if (collide) { const float lo = std::min(prof.front().y, prof.back().y), hi = std::max(prof.front().y, prof.back().y); colBox(c + rot(q, {0, 0, (lo + hi) * .5f}), {rmax * .75f, rmax * .75f, std::max(.01f, (hi - lo) * .5f)}, m, q); }
}

void Kit::rope(V3 a, V3 b, float sag, float r, Col col, int n) {
	const bool c0 = collide; collide = false; std::vector<V3> p;
	for (int k = 0; k <= n; ++k) { const float t = float(k) / float(n); V3 q = mix(a, b, t); q.z -= sag * 4 * t * (1 - t); p.push_back(q); }
	path(Mat::Rope, p, r, 5, col); collide = c0;
}

} // namespace aether
