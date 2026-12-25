#include "Aether/Cluster.h"
#include <algorithm>

namespace aether {
uint32_t rgb9e5(V3 c) {
	const float m = 65408.f, r = clampf(c.x, 0, m), g = clampf(c.y, 0, m), b = clampf(c.z, 0, m), top = std::max({r, g, b}); if (top < 1e-6f) return 0; int e = std::max(-16, int(std::floor(std::log2(top)))) + 16; float k = std::exp2(float(e - 24)); if (int(top / k + .5f) >= 512) { ++e; k *= 2; }
	return uint32_t(r / k + .5f) | uint32_t(g / k + .5f) << 9 | uint32_t(b / k + .5f) << 18 | uint32_t(e) << 27;
}
V3 fromRgb9e5(uint32_t v) { const float k = std::exp2(float(int(v >> 27) - 24)); return V3{float(v & 511), float(v >> 9 & 511), float(v >> 18 & 511)} * k; }

int Cluster::at(const ClusterView& v, V3 p) {
	const V3 q = p - v.eye; const float d = dot(q, v.fw()); if (d <= 0) return -1; const float x = dot(q, v.rt()) / (d * v.tx()), y = dot(q, v.up()) / (d * v.ty()); if (std::fabs(x) > 1 || std::fabs(y) > 1 || d > Far) return -1;
	return std::min(X - 1, int((x * .5f + .5f) * X)) + X * (std::min(Y - 1, int((y * .5f + .5f) * Y)) + Y * slice(d));
}

// Zellen, die eine Kugel beruehrt: je Tiefenfach der Querschnitt, je Zeile noch einmal enger. Lieber eine Zelle zu viel als eine zu wenig
template <class F> void Cluster::cover(const ClusterView& v, V3 fw, V3 rt, V3 up, const Ball& b, F&& f) {
	const V3 q = b.p - v.eye; const float d = dot(q, fw), x = dot(q, rt), y = dot(q, up), r = b.r, tx = v.tx(), ty = v.ty(); if (d + r <= 0 || d - r > Far) return;
	auto cells = [](float a, float h, float lo, float hi, float t, int n, int& i0, int& i1) { const float A = a - h, B = a + h, m = A / ((A < 0 ? lo : hi) * t), M = B / ((B > 0 ? lo : hi) * t); i0 = std::max(0, int(std::floor(clampf(m * .5f + .5f, -1, 2) * float(n)))); i1 = std::min(n - 1, int(std::floor(clampf(M * .5f + .5f, -1, 2) * float(n)))); };
	const int s1 = slice(d + r); for (int s = slice(std::max(d - r, 0.f)); s <= s1; ++s) {
		const float lo = std::max({edge(s), d - r, 1e-3f}), hi = std::min(s == Z - 1 ? 1e9f : edge(s + 1), d + r); if (lo >= hi) continue; const float off = clampf(d, lo, hi) - d, rr = r * r - off * off; if (rr <= 0) continue; int j0, j1; cells(y, std::sqrt(rr), lo, hi, ty, Y, j0, j1);
		for (int j = j0; j <= j1; ++j) { // Abstand der Mitte zum Keil dieser Zeile
			const float m0 = (float(j) / Y * 2 - 1) * ty, m1 = (float(j + 1) / Y * 2 - 1) * ty, e = std::max({0.f, (y - m1 * d) / std::sqrt(1 + m1 * m1), (m0 * d - y) / std::sqrt(1 + m0 * m0)}), q2 = std::min(rr, r * r - e * e); if (q2 <= 0) continue;
			int i0, i1; cells(x, std::sqrt(q2), lo, hi, tx, X, i0, i1); for (int i = i0; i <= i1; ++i) f(i + X * (j + Y * s)); } }
}

void Cluster::build(const ClusterView& v, const std::vector<Ball>& lamps, const std::vector<Ball>& rooms) {
	const V3 fw = v.fw(), rt = v.rt(), up = v.up(); slot.resize(size_t(N) * Cap); count.assign(N, 0); rslot.resize(size_t(N) * RoomMax); rcount.assign(N, 0); cell.assign(size_t(N) * 2, 0); list.clear(); most = cut = 0;
	const float tx = v.tx(), ty = v.ty(); struct Slab { V3 at, x, y; float hx[X], hy[Y], hz; } slab[Z]; // Mitte und Halbmesser jeder Zelle; aussen im Bild sind die Zellen schief
	for (int z = 0; z < Z; ++z) { const float a = z ? edge(z) : 0, b = z == Z - 1 ? a * 1.3f : edge(z + 1), d = (a + b) * .5f; Slab& s = slab[z]; s.at = v.eye + fw * d; s.x = rt * (d * tx / X); s.y = up * (d * ty / Y); s.hz = sqr(b - d); for (int x = 0; x < X; ++x) s.hx[x] = sqr(tx * (b / X + (b - d) * std::fabs(float(x * 2 + 1 - X)) / X)); for (int y = 0; y < Y; ++y) s.hy[y] = sqr(ty * (b / Y + (b - d) * std::fabs(float(y * 2 + 1 - Y)) / Y)); }
	auto mid = [&](int c) { const Slab& s = slab[c / (X * Y)]; return s.at + s.x * float(c % X * 2 + 1 - X) + s.y * float(c / X % Y * 2 + 1 - Y); }; auto half2 = [&](int c) { const Slab& s = slab[c / (X * Y)]; return s.hx[c % X] + s.hy[c / X % Y] + s.hz; }; auto shut = [&](const Ball& b, int c) { if (!b.wall) return false; const float d = beyond(b, mid(c)) - .15f; return d > 0 && d * d > half2(c); };
	for (size_t k = 0; k < lamps.size() && k < Lamps; ++k) cover(v, fw, rt, up, lamps[k], [&](int c) { if (shut(lamps[k], c)) return; uint16_t& n = count[size_t(c)]; if (n < Cap) slot[size_t(c) * Cap + n] = uint16_t(k); ++n; });
	for (size_t k = 0; k < rooms.size() && k < Rooms; ++k) cover(v, fw, rt, up, rooms[k], [&](int c) { if (shut(rooms[k], c)) return; uint8_t& n = rcount[size_t(c)]; if (n < RoomMax) rslot[size_t(c) * RoomMax + n++] = uint8_t(k); });
	for (int c = 0; c < N; ++c) {
		const int all = count[size_t(c)], n = std::min(all, Cap), rn = rcount[size_t(c)]; if (!all && !rn) continue; most = std::max(most, all); const uint16_t* s = &slot[size_t(c) * Cap]; const size_t first = list.size(); int kept = 0; uint32_t rest = 0;
		if (n <= Max) { for (int i = 0; i < n; ++i) list.push_back(uint16_t(s[i] | 127u << 9)); kept = n; }
		else { // zu viele: die schwaechsten verblassen, bevor sie aus der Liste fallen, ihr Licht bleibt als Restlicht der Zelle
			++cut; const V3 m = mid(c); const float h = std::sqrt(half2(c));
			float val[Cap], sorted[Cap], far[Cap]; for (int i = 0; i < n; ++i) { const Ball& l = lamps[s[i]]; far[i] = dist(l.p, m); val[i] = std::max({l.c.x, l.c.y, l.c.z}) * (lampFall(std::max(0.f, far[i] - h) / l.r) + 1e-5f); sorted[i] = val[i]; }
			std::nth_element(sorted, sorted + Max, sorted + n, std::greater<float>()); const float t = sorted[Max]; V3 r;
			for (int i = 0; i < n; ++i) { const uint32_t w = kept < Max ? uint32_t(sat((val[i] / t - 1) / .6f) * 127 + .5f) : 0u; if (w) { list.push_back(uint16_t(s[i] | w << 9)); ++kept; } const Ball& l = lamps[s[i]]; if (!l.wall) r += l.c * ((1 - float(w) / 127) * lampFall(far[i] / l.r)); }
			rest = rgb9e5(r); }
		for (int i = 0; i < rn; ++i) list.push_back(rslot[size_t(c) * RoomMax + size_t(i)]);
		cell[size_t(c) * 2] = uint32_t(first) | uint32_t(kept) << 16 | uint32_t(rn) << 24; cell[size_t(c) * 2 + 1] = rest;
	}
}
} // namespace aether
