#include "Sculpt.h"
#include <array>
#include <queue>
#include <unordered_map>

namespace aether::sculpt {

V3 across(V3 d) { V3 s = cross(d, V3{0, 0, 1}); if (len2(s) < 1e-3f) s = cross(d, V3{1, 0, 0}); return norm(s); }

// ------------------------------------------------------------------ Linien
Pts wander(Rng& r, V3 p, V3 d, float L, int n, float jit, V3 pull) {
	Pts o{p}; d = norm(d); const float s = L / float(n);
	for (int i = 0; i < n; ++i) { const V3 j{r.range(-jit, jit), r.range(-jit, jit), r.range(-jit, jit)}; d = norm(d + pull * (1.f / float(n)) + j); p += d * s; o.push_back(p); }
	return o;
}
Pts thin(const Pts& p, int step) { if (step < 2 || p.size() < 3) return p; Pts o; for (size_t i = 0; i + 1 < p.size(); i += size_t(step)) o.push_back(p[i]); o.push_back(p.back()); return o; }
V3 along(const Pts& p, float t, V3* d) { const size_t n = p.size() - 1; const float x = clampf(t, 0, 1) * float(n); const size_t i = std::min(size_t(x), n - 1); if (d) *d = norm(p[i + 1] - p[i]); return mix(p[i], p[i + 1], x - float(i)); }

// ------------------------------------------------------------------ Aeste
void limb(Kit& k, Mat m, const Pts& p, const Limb& o, const Tone& tone) {
	const size_t n = p.size(); if (n < 2) return; std::vector<float> at(n, 0.f); for (size_t i = 1; i < n; ++i) at[i] = at[i - 1] + len(p[i] - p[i - 1]); const float L = std::max(at[n - 1], 1e-4f);
	Mesh M; V3 s = across(norm(p[1] - p[0])); const int seg = std::max(3, o.seg); const uint32_t w = uint32_t(seg) + 1; const float off = float(o.seed % 97u) * .37f; V3 dEnd{0, 0, 1}; const float rEnd = o.rad.empty() ? o.r1 : o.rad.back(); const bool point = rEnd < 2e-3f && o.jag <= 0; const float girth = kTau * std::max(.02f, o.rad.empty() ? o.r0 : *std::max_element(o.rad.begin(), o.rad.end()));
	for (size_t i = 0; i < n; ++i) {
		const V3 d = norm((i + 1 < n ? norm(p[i + 1] - p[i]) : V3{}) + (i ? norm(p[i] - p[i - 1]) : V3{}), dEnd); dEnd = d; s = norm(s - d * dot(s, d), across(d)); const V3 u = cross(d, s); const float t = at[i] / L;
		if (point && i + 1 == n) { M.add({p[i], {}, off + at[i], 0, {}}); break; }
		const float r0 = o.rad.empty() ? mix(o.r0, o.r1, std::pow(t, o.slim)) : o.rad[std::min(i, o.rad.size() - 1)], foot = o.root > 0 ? std::exp(-at[i] / std::max(.05f, o.r0 * 1.7f)) : 0.f;
		for (int j = 0; j <= seg; ++j) {
			const float a = kTau * float(j % seg) / float(seg); const V3 e = s * std::cos(a) + u * std::sin(a); float q = r0;
			const float rib = std::cos(float(o.ribs) * a + o.twist * t + off); q *= 1 + o.flute * rib + o.root * foot * (.75f + .55f * rib);
			if (o.lump > 0) q *= 1 + o.lump * (vnoise3((p[i] + e * r0) * (.55f / std::max(.03f, r0)) + V3{off, off * 2, 0}, o.seed) * 2 - 1);
			if (o.dent) q *= o.dent(t, a);
			V3 v = p[i] + e * q; if (o.jag > 0 && i + 1 == n) v += d * (o.jag * (.15f + .85f * hash2(j % seg, int(o.seed), 5)));
			const float U = off + at[i], V = girth * float(j) / float(seg); M.add({v, {}, o.hoop ? V : U, o.hoop ? U : V, {}});
		}
	}
	for (uint32_t i = 1; i < uint32_t(n); ++i) for (uint32_t j = 0; j < uint32_t(seg); ++j) { const uint32_t a = (i - 1) * w + j, b = a + w; if (point && i + 1 == uint32_t(n)) M.tri(a, a + 1, i * w); else M.quad(a, a + 1, b + 1, b); }
	M.smoothNormals();
	if (!point) { const uint32_t ring = uint32_t(n - 1) * w, c = M.add({p[n - 1] + dEnd * (o.jag > 0 ? -o.jag * .15f : rEnd * .5f), dEnd, off + L, 0, {}}), f = uint32_t(M.v.size()); for (int j = 0; j <= seg; ++j) { Vertex v = M.v[ring + uint32_t(j)]; v.n = norm(v.n + dEnd * 1.2f); M.add(v); } for (uint32_t j = 0; j < uint32_t(seg); ++j) M.tri(c, f + j, f + j + 1); }
	for (Vertex& v : M.v) v.c = tone(v.p, v.n);
	k.g[m].append(M, k.xf);
}

// ------------------------------------------------------------------ Vielflaechner
static V3 faceN(const Pts& q) { V3 n; for (size_t i = 0; i < q.size(); ++i) n += cross(q[i], q[(i + 1) % q.size()]); return norm(n); }
static V3 mean(const Pts& q) { V3 c; for (V3 p : q) c += p; return c * (1.f / float(q.size())); }
Poly Poly::box(V3 a, V3 b) {
	Poly o; const V3 v[8] = {{a.x, a.y, a.z}, {b.x, a.y, a.z}, {b.x, b.y, a.z}, {a.x, b.y, a.z}, {a.x, a.y, b.z}, {b.x, a.y, b.z}, {b.x, b.y, b.z}, {a.x, b.y, b.z}}; static const int F[6][4] = {{0, 3, 2, 1}, {4, 5, 6, 7}, {0, 1, 5, 4}, {1, 2, 6, 5}, {2, 3, 7, 6}, {3, 0, 4, 7}};
	for (const auto& f : F) o.f.push_back({v[f[0]], v[f[1]], v[f[2]], v[f[3]]}); return o;
}
Poly Poly::prism(int n, float r, float z0, float z1, float turn, float squash) {
	Poly o; Pts lo, hi; for (int i = 0; i < n; ++i) { const float a = turn + kTau * float(i) / float(n); lo.push_back({std::cos(a) * r, std::sin(a) * r * squash, z0}); hi.push_back({std::cos(a) * r, std::sin(a) * r * squash, z1}); }
	for (int i = 0; i < n; ++i) { const size_t a = size_t(i), b = size_t((i + 1) % n); o.f.push_back({lo[a], lo[b], hi[b], hi[a]}); } o.f.push_back(hi); std::reverse(lo.begin(), lo.end()); o.f.push_back(lo); return o;
}
float Poly::reach(V3 n) const { float d = -1e9f; for (const Pts& q : f) for (V3 p : q) d = std::max(d, dot(n, p)); return d; }
V3 Poly::mid() const { V3 c; float n = 0; for (const Pts& q : f) for (V3 p : q) { c += p; ++n; } return n > 0 ? c * (1 / n) : c; }
Poly& Poly::move(const Xf& x) { for (Pts& q : f) for (V3& p : q) p = x.at(p); return *this; }
Poly& Poly::bend(const std::function<V3(V3)>& w) { for (Pts& q : f) for (V3& p : q) p = w(p); return *this; }
Poly& Poly::cut(V3 n, float d) {
	const float e = 1e-4f; if (reach(n) <= d + e) return *this; std::vector<Pts> out; Pts cap;
	for (const Pts& q : f) {
		Pts r; for (size_t i = 0; i < q.size(); ++i) { const V3 a = q[i], b = q[(i + 1) % q.size()]; const float da = dot(n, a) - d, db = dot(n, b) - d; if (da <= e) r.push_back(a); if (da <= e && da >= -e) cap.push_back(a); if ((da < -e && db > e) || (da > e && db < -e)) { const V3 x = mix(a, b, da / (da - db)); r.push_back(x); cap.push_back(x); } }
		Pts c; for (V3 p : r) if (c.empty() || (len2(p - c.back()) > 1e-8f && len2(p - c.front()) > 1e-8f)) c.push_back(p); if (c.size() >= 3) out.push_back(std::move(c));
	}
	if (cap.size() >= 3) {
		const V3 m = mean(cap), s = across(n), u = cross(n, s); std::vector<std::pair<float, V3>> o; for (V3 p : cap) o.push_back({std::atan2(dot(p - m, u), dot(p - m, s)), p}); std::stable_sort(o.begin(), o.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
		Pts c; for (const auto& q : o) if (c.empty() || (len2(q.second - c.back()) > 1e-6f && len2(q.second - c.front()) > 1e-6f)) c.push_back(q.second); if (c.size() >= 3) { if (dot(faceN(c), n) < 0) std::reverse(c.begin(), c.end()); out.push_back(std::move(c)); }
	}
	if (out.size() >= 4) f = std::move(out); return *this;
}
Poly& Poly::chip(Rng& r, int n, float depth, float up) {
	for (int i = 0; i < n; ++i) { V3 d = onBall(r); const float q = r.f(); if (d.z < up) d.z = -d.z; if (d.z < up) d.z = up; d = norm(d); cut(d, reach(d) - depth * q); } return *this;
}
Poly& Poly::chamfer(Rng& r, float w, float rnd) {
	struct E { V3 n; float d; }; std::vector<E> cuts; std::vector<V3> n; for (const Pts& q : f) n.push_back(faceN(q)); auto same = [](V3 a, V3 b) { return len2(a - b) < 1e-6f; };
	for (size_t i = 0; i < f.size(); ++i) for (size_t j = i + 1; j < f.size(); ++j) { const float co = dot(n[i], n[j]); if (co > .93f) continue; V3 e[2]; int c = 0; for (V3 a : f[i]) for (V3 b : f[j]) if (c < 2 && same(a, b)) { e[c++] = a; break; } if (c < 2) continue; const V3 m = norm(n[i] + n[j], n[i]); cuts.push_back({m, dot(m, (e[0] + e[1]) * .5f) - w * (1 + rnd * (r.f() * 2 - 1)) * std::sqrt(std::max(0.f, (1 - co) * .5f))}); }
	for (const E& q : cuts) cut(q.n, q.d); return *this;
}
void put(Kit& k, Mat m, const Poly& p, const Tone& tone, V3 grain, float fine) {
	Mesh& M = k.g[m]; const bool gem = m == Mat::Crystal;
	for (const Pts& q : p.f) {
		const V3 n = faceN(q); V3 g = grain - n * dot(grain, n); g = len2(g) < .02f ? across(n) : norm(g); const V3 b = cross(n, g); auto add = [&](V3 v, float u) { return M.add({k.xf.at(v), k.xf.dir(n), gem ? u : dot(v, g), gem ? 0.f : dot(v, b), tone(v, n)}); };
		if (fine <= 0) { if (gem || q.size() > 4) { const uint32_t c = add(mean(q), 0), s = uint32_t(M.v.size()); for (V3 v : q) add(v, 1); for (uint32_t i = 0; i < uint32_t(q.size()); ++i) M.tri(c, s + i, s + (i + 1) % uint32_t(q.size())); } else { const uint32_t s = uint32_t(M.v.size()); for (V3 v : q) add(v, 1); for (uint32_t i = 1; i + 1 < uint32_t(q.size()); ++i) M.tri(s, s + i, s + i + 1); } continue; }
		struct T { V3 v[3]; float u[3]; }; std::vector<T> st; const V3 c = mean(q); for (size_t i = 0; i < q.size(); ++i) st.push_back({{c, q[i], q[(i + 1) % q.size()]}, {0, 1, 1}});
		while (!st.empty()) { const T t = st.back(); st.pop_back(); int e = 0; float best = 0; for (int i = 0; i < 3; ++i) { const float l = len2(t.v[(i + 1) % 3] - t.v[i]); if (l > best) { best = l; e = i; } } if (best > fine * fine) { const int a = e, d = (e + 1) % 3, o = (e + 2) % 3; const V3 h = (t.v[a] + t.v[d]) * .5f; const float hu = (t.u[a] + t.u[d]) * .5f; st.push_back({{t.v[a], h, t.v[o]}, {t.u[a], hu, t.u[o]}}); st.push_back({{h, t.v[d], t.v[o]}, {hu, t.u[d], t.u[o]}}); } else { const uint32_t x = add(t.v[0], t.u[0]), y = add(t.v[1], t.u[1]), z = add(t.v[2], t.u[2]); M.tri(x, y, z); } }
	}
}
void solid(Kit& k, Mat m, const Poly& p, uint8_t flags) { const uint8_t f0 = k.flags; k.flags = uint8_t(k.flags | flags); for (const Pts& q : p.f) for (size_t i = 1; i + 1 < q.size(); ++i) k.colTri(q[0], q[i], q[i + 1], m); k.flags = f0; }
void shard(Kit& k, Mat m, V3 p, V3 d, float L, float r, int seg, Col lo, Col hi, float shoulder, float turn) {
	const V3 z = norm(d), s = across(z), u = cross(z, s); Mesh& M = k.g[m]; std::array<V3, 8> a, b; seg = std::min(seg, 8); const V3 tip = p + z * L + (s * std::cos(turn) + u * std::sin(turn)) * (r * .3f);
	for (int i = 0; i < seg; ++i) { const float w = turn + kTau * float(i) / float(seg), e = 1 + .18f * std::sin(w * 2 + turn * 3); const V3 o = (s * std::cos(w) + u * std::sin(w)) * (r * e); a[size_t(i)] = p + o * .8f; b[size_t(i)] = p + o + z * (L * (shoulder + .06f * std::sin(w + turn))); }
	auto tri = [&](V3 x, V3 y, V3 w, float tx, float ty, float tw, float ux, float uy, float uw) { const V3 n = k.xf.dir(norm(cross(y - x, w - x))); const uint32_t q = M.add({k.xf.at(x), n, ux, tx, mix(lo, hi, tx)}); M.add({k.xf.at(y), n, uy, ty, mix(lo, hi, ty)}); M.add({k.xf.at(w), n, uw, tw, mix(lo, hi, tw)}); M.tri(q, q + 1, q + 2); };
	for (int i = 0; i < seg; ++i) { const size_t x = size_t(i), y = size_t((i + 1) % seg); tri(a[x], a[y], b[y], 0, 0, shoulder, 0, 1, 1); tri(a[x], b[y], b[x], 0, shoulder, shoulder, 0, 1, .4f); tri(b[x], b[y], tip, shoulder, shoulder, 1, 0, 1, 1); }
}
Poly shardBody(V3 p, V3 d, float L, float r, int seg) { Poly q = Poly::prism(seg, r * 1.05f, 0, L * .92f, .4f); const Quat t = Quat::between({0, 0, 1}, norm(d)); q.move({p, t}); return q; }

// ------------------------------------------------------------------ Laub
void card(Mesh& M, V3 c, V3 ux, V3 uy, V3 n, Col lo, Col hi) {
	const uint32_t s = M.add({c - ux, norm(n - ux * .35f), 10, 10, lo}); M.add({c + ux, norm(n + ux * .35f), 11, 10, lo}); M.add({c + ux + uy, norm(n + ux * .35f + uy * .2f), 11, 11, hi}); M.add({c - ux + uy, norm(n - ux * .35f + uy * .2f), 10, 11, hi}); M.quad(s, s + 1, s + 2, s + 3);
}
void blade(Mesh& M, const Blade& b) {
	const V3 s{-b.d.y, b.d.x, 0}, n = norm(V3{b.d.x * -.3f, b.d.y * -.3f, 1}); const uint32_t o = uint32_t(M.v.size());
	for (int j = 0; j <= b.n; ++j) { const float t = float(j) / float(b.n); const V3 c = b.p + b.d * (b.lean * t * t) + V3{0, 0, b.h * t * (1 - b.droop * t)}; Col q = mix(b.lo, b.hi, t); q.a = t * b.mob; if (j == b.n) { M.add({c, n, .5f, 1, q}); break; } const V3 w = s * (b.w * (1 - t * t * .75f)); M.add({c - w, n, 0, t, q}); M.add({c + w, n, 1, t, q}); }
	for (uint32_t j = 0; j + 1 < uint32_t(b.n); ++j) M.quad(o + j * 2, o + j * 2 + 1, o + j * 2 + 3, o + j * 2 + 2); const uint32_t e = o + uint32_t(b.n - 1) * 2; M.tri(e, e + 1, e + 2);
}
void leaf(Mesh& M, const Leaf& q) {
	V3 d = norm(q.d), up = norm(q.up - d * dot(q.up, d), across(d)); const V3 s = cross(up, d); const float pw = std::log(.5f) / std::log(clampf(q.belly, .08f, .92f)); const bool fold = q.fold != 0; V3 c = q.p; const int n = std::max(2, q.n);
	for (int face = 0; face < (q.both ? 2 : 1); ++face) {
		const uint32_t o = uint32_t(M.v.size()); const float sg = face ? -1.f : 1.f; c = q.p;
		for (int i = 0; i <= n; ++i) {
			const float t = float(i) / float(n), a = q.curl * t; const V3 e = d * std::cos(a) + up * std::sin(a), nn = up * std::cos(a) - d * std::sin(a); if (i) { const float am = q.curl * (t - .5f / float(n)); c += (d * std::cos(am) + up * std::sin(am)) * (q.L / float(n)); }
			Col k = mix(q.lo, q.hi, t); k.a = mix(q.m0, q.m1, t); (void)e;
			if (i == 0 || i == n) { M.add({c, nn * sg, 4 + t, 0, k}); continue; }
			const float w = q.W * .5f * std::pow(std::max(0.f, std::sin(kPi * std::pow(t, pw))), 1 / q.blunt); const V3 lift = nn * (w * q.fold);
			M.add({c - s * w + lift, norm(nn - s * (.45f * q.fold + .12f)) * sg, 4 + t, -1, k}); if (fold) M.add({c, nn * sg, 4 + t, 0, k}); M.add({c + s * w + lift, norm(nn + s * (.45f * q.fold + .12f)) * sg, 4 + t, 1, k});
		}
		const uint32_t w = fold ? 3 : 2; auto T = [&](uint32_t a, uint32_t b, uint32_t e) { if (face) M.tri(o + a, o + e, o + b); else M.tri(o + a, o + b, o + e); };
		for (uint32_t j = 0; j + 1 < w; ++j) T(0, 1 + j, 2 + j); for (uint32_t i = 0; i + 2 < uint32_t(n); ++i) for (uint32_t j = 0; j + 1 < w; ++j) { const uint32_t a = 1 + i * w + j; T(a, a + w, a + w + 1); T(a, a + w + 1, a + 1); }
		const uint32_t e = 1 + uint32_t(n - 2) * w, z = e + w; for (uint32_t j = 0; j + 1 < w; ++j) T(e + j, z, e + j + 1);
	}
}
void disc(Mesh& M, V3 c, V3 n, float r, int sides, Col mid, Col rim, float turn) {
	n = norm(n); const V3 s = across(n), u = cross(n, s); const uint32_t o = M.add({c, n, .5f, .5f, mid}); for (int i = 0; i < sides; ++i) { const float a = turn + kTau * float(i) / float(sides); const V3 e = s * std::cos(a) + u * std::sin(a); M.add({c + e * r, norm(n + e * .45f), .5f + .5f * std::cos(a), .5f + .5f * std::sin(a), rim}); } for (uint32_t i = 0; i < uint32_t(sides); ++i) M.tri(o, o + 1 + i, o + 1 + (i + 1) % uint32_t(sides));
}
void strand(Mesh& M, const Pts& p, float w0, float w1, Col c, float m0, float m1) {
	const size_t n = p.size(); const V3 s0 = across(norm(p[n - 1] - p[0]));
	for (int x = 0; x < 2; ++x) { const uint32_t o = uint32_t(M.v.size()); for (size_t i = 0; i < n; ++i) { const float t = float(i) / float(n - 1); const V3 d = norm(p[std::min(i + 1, n - 1)] - p[i ? i - 1 : 0]), s = x ? cross(d, s0) : s0; const float w = mix(w0, w1, t); Col q = c; q.a = mix(m0, m1, t); M.add({p[i] - s * w, {0, 0, 1}, 0, t, q}); M.add({p[i] + s * w, {0, 0, 1}, 1, t, q}); } for (uint32_t i = 0; i + 1 < uint32_t(n); ++i) M.quad(o + i * 2, o + i * 2 + 1, o + i * 2 + 3, o + i * 2 + 2); }
}
void ribbon(Mesh& M, const Pts& p, V3 side, const std::function<float(float)>& w, Col lo, Col hi, float m0, float m1, V3 light) {
	const size_t n = p.size(); const uint32_t o = uint32_t(M.v.size()); for (size_t i = 0; i < n; ++i) { const float t = float(i) / float(n - 1); const V3 d = norm(p[std::min(i + 1, n - 1)] - p[i ? i - 1 : 0]), s = norm(side - d * dot(side, d), across(d)); const float q = std::max(0.f, w(t)); Col c = mix(lo, hi, t); c.a = mix(m0, m1, t); M.add({p[i] - s * q, norm(light - s * .3f), 4 + t, -1, c}); M.add({p[i] + s * q, norm(light + s * .3f), 4 + t, 1, c}); }
	for (uint32_t i = 0; i + 1 < uint32_t(n); ++i) M.quad(o + i * 2, o + i * 2 + 1, o + i * 2 + 3, o + i * 2 + 2);
}
void star(Mesh& M, V3 c, V3 n, float r, int petals, float cup, Col heart, Col tip, float mob, float turn) {
	n = norm(n); const V3 s = across(n), u = cross(n, s); heart.a = tip.a = mob; const uint32_t o = M.add({c, n, 0, 0, heart}); for (int i = 0; i < petals; ++i) { const float a = turn + kTau * float(i) / float(petals), h = kPi / float(petals) * .92f; auto at = [&](float b, float q, float z) { return c + (s * std::cos(b) + u * std::sin(b)) * (r * q) + n * (r * z); }; const uint32_t b = M.add({at(a - h, .58f, cup * .5f), n, 0, .5f, mix(heart, tip, .6f)}); M.add({at(a, 1, cup), n, 0, 1, tip}); M.add({at(a + h, .58f, cup * .5f), n, 0, .5f, mix(heart, tip, .6f)}); M.tri(o, b, b + 1); M.tri(o, b + 1, b + 2); }
}
void clump(Kit& k, V3 c, V3 r, Col in, Col out, int cards, float size, float mob, uint32_t seed) {
	Mesh M; const float g = 1.618034f, l = 1 / std::sqrt(1 + g * g); static const float V[12][3] = {{0, 1, g}, {0, -1, g}, {0, 1, -g}, {0, -1, -g}, {1, g, 0}, {-1, g, 0}, {1, -g, 0}, {-1, -g, 0}, {g, 0, 1}, {-g, 0, 1}, {g, 0, -1}, {-g, 0, -1}}; static const int F[20][3] = {{0, 1, 8}, {0, 8, 4}, {0, 4, 5}, {0, 5, 9}, {0, 9, 1}, {1, 9, 7}, {1, 7, 6}, {1, 6, 8}, {8, 6, 10}, {8, 10, 4}, {4, 10, 2}, {4, 2, 5}, {5, 2, 11}, {5, 11, 9}, {9, 11, 7}, {3, 6, 7}, {3, 7, 11}, {3, 11, 2}, {3, 2, 10}, {3, 10, 6}};
	Rng q(seed); const float inner = cards > 0 ? .74f : .96f; for (const auto& v : V) { const V3 o = V3{v[0], v[1], v[2]} * l; Col t = mix(in * .62f, in, sat(.5f + .5f * o.z)); t.a = mob * .5f; M.add({c + o * r * inner, o, 0, 0, t}); } for (const auto& f : F) M.tri(uint32_t(f[0]), uint32_t(f[1]), uint32_t(f[2]));
	for (int i = 0; i < cards; ++i) {
		const float z = 1 - 2 * (float(i) + .5f) / float(cards), a = 2.39996f * float(i) + q.range(-.5f, .5f), s = std::sqrt(std::max(0.f, 1 - z * z)); const V3 o = norm(V3{std::cos(a) * s, std::sin(a) * s, z}), p = c + o * r * q.range(.80f, 1.f), n = norm(o + V3{0, 0, .25f}); const V3 w = onBall(q); V3 t = cross(n, w); t = len2(t) < .02f ? across(n) : norm(t); const V3 b = cross(n, t); const float e = size * (i % 3 ? 1.f : .62f) * q.range(.85f, 1.15f);
		Col h = mix(in, out, sat(.28f + .72f * o.z + q.range(-.12f, .12f))); h.a = mob; card(M, p - b * e, t * e, b * (2 * e), n, h * .92f, h);
	}
	k.g[Mat::Foliage].append(M, k.xf);
}

// ------------------------------------------------------------------ Schnee und Eis
void pillow(Kit& k, Mat m, const Pts& p, float w, float h, int seg, const Tone& tone, uint32_t seed) {
	const size_t n = p.size(); if (n < 3) return; Mesh M; const uint32_t W = uint32_t(seg) + 1; const V3 s = across(norm(p[n - 1] - p[0]));
	for (size_t i = 0; i < n; ++i) { const float t = float(i) / float(n - 1), q = std::pow(std::max(0.f, std::sin(kPi * t)), .55f); for (int j = 0; j <= seg; ++j) { const float a = kTau * float(j % seg) / float(seg), c = std::cos(a), e = std::sin(a); V3 o = s * (c * w * q) + V3{0, 0, e > 0 ? h * q * std::pow(e, .8f) : h * .28f * q * e}; const float b = 1 + .34f * (vnoise3((p[i] + o) * (1.1f / std::max(.05f, w)) + V3{float(seed % 31u), 0, 0}, seed) - .5f); const V3 v = p[i] + o * b; M.add({v, {}, v.x, v.y, {}}); } }
	for (uint32_t i = 1; i < uint32_t(n); ++i) for (uint32_t j = 0; j < uint32_t(seg); ++j) { const uint32_t a = (i - 1) * W + j, b = a + W; if (i > 1) M.tri(a, a + 1, b + 1); if (i + 1 < uint32_t(n)) M.tri(a, b + 1, b); }
	M.smoothNormals(); for (Vertex& v : M.v) { if (len2(v.n) < .5f) v.n = {0, 0, 1}; v.c = tone(v.p, v.n); } k.g[m].append(M, k.xf);
}
void icicle(Kit& k, Mat m, V3 p, float L, float r, int seg, int rings, Col c, uint32_t seed) {
	Limb o; o.seg = seg; o.seed = seed; Pts q; const float sw = float(seed % 13u) * .5f; for (int i = 0; i <= rings; ++i) { const float t = float(i) / float(rings); q.push_back(p + V3{std::sin(sw + t * 2) * r * .3f * t, std::cos(sw + t * 2) * r * .3f * t, -L * t}); o.rad.push_back(i == rings ? 0.f : r * std::pow(1 - t, .8f) * (1 + .14f * std::sin(t * 15 + sw))); } limb(k, m, q, o, [&](V3 v, V3) { Col e = c; e.a = c.a * (.75f + .5f * sat((p.z - v.z) / L)); return e; });
}

Pts ring(V3 c, float r, int n, float squash, float turn) { Pts o; for (int i = 0; i < n; ++i) { const float a = turn + kTau * float(i) / float(n); o.push_back(c + V3{std::cos(a) * r, std::sin(a) * r * squash, 0}); } return o; }
void veil(Kit& k, Mat m, const Pts& line0, const Veil& o, Col lo, Col hi, uint32_t seed) {
	Pts line = line0; if (o.closed) line.push_back(line[0]); const size_t n = line.size(); std::vector<float> at(n, 0.f); for (size_t i = 1; i < n; ++i) at[i] = at[i - 1] + len(line[i] - line[i - 1]); const float S = std::max(1e-3f, at[n - 1]); const int N = std::max(3, int(S / o.pitch + .5f)), R = std::max(1, o.rows), C = N * std::max(2, o.sub), K = 2 * R + 1; Rng r(seed); std::vector<float> l(size_t(N) + 2), q(size_t(N) + 2);
	for (int i = 0; i < N; ++i) { l[size_t(i)] = 1 - o.ragged * r.f(); q[size_t(i)] = r.range(.8f, 1.25f); } l[size_t(N)] = l[size_t(N) + 1] = l[o.closed ? 0 : size_t(N - 1)]; q[size_t(N)] = q[o.closed ? 0 : size_t(N - 1)];
	auto where = [&](float s, V3& d) { size_t i = 1; while (i + 1 < n && at[i] < s) ++i; auto dir = [&](size_t j) { return norm(line[std::min(j, n - 1)] - line[std::min(j, n - 1) - 1]); }; const float f = sat((s - at[i - 1]) / std::max(1e-5f, at[i] - at[i - 1])); const V3 a = i > 1 ? dir(i - 1) : o.closed ? dir(n - 1) : dir(i), b = dir(i), c = i + 1 < n ? dir(i + 1) : o.closed ? dir(1) : dir(i); d = norm(f < .5f ? mix(norm(a + b), b, f * 2) : mix(b, norm(b + c), f * 2 - 1)); return mix(line[i - 1], line[i], f); };
	Mesh M; const int cols = o.closed ? C : C + 1; for (int j = 0; j < cols; ++j) {
		const float u = float(j) / float(C) * float(N), f = u - std::floor(u); const int i = std::min(int(u), N - 1); const float b = j == C ? 0.f : std::sin(kPi * f), s = u / float(N); V3 d; const V3 p = where(s * S, d); const V3 e = norm(cross(d, V3{0, 0, 1}), across(d)); const int nb = f < .5f ? (i ? i - 1 : o.closed ? N - 1 : 0) : i + 1; const float L = o.L * (o.drop ? o.drop(s) : o.closed ? 1.f : std::pow(std::max(.02f, std::sin(kPi * clampf(s, .02f, .98f))), .35f)) * mix(.52f * std::min(l[size_t(i)], l[size_t(nb)]), l[size_t(i)], std::pow(b, .55f)), w = o.w * (.42f + .58f * b) * q[size_t(i)];
		for (int c = 0; c < K; ++c) { const float t = c <= R ? float(c) / float(R) : float(2 * R - c) / float(R), sg = c < R ? 1.f : c > R ? -1.f : 0.f, th = w * (1 - .90f * std::pow(t, 1.5f)) * (.72f + .28f * std::sin(kPi * std::min(1.f, t * 1.6f))); Col h = mix(lo, hi, sat(.72f * b + .30f * (1 - t))); const V3 v = p + e * (th * sg + o.flare * std::pow(t, .75f)) - V3{0, 0, L * t}; const bool gem = m == Mat::Crystal; M.add({v, {}, gem ? b : s * S, gem ? t : v.z, h}); }
	}
	const uint32_t w = uint32_t(K); for (uint32_t j = 0; j < uint32_t(C); ++j) { const uint32_t a = j * w, b = (j + 1 < uint32_t(cols) ? j + 1 : 0) * w; for (uint32_t c = 0; c + 1 < w; ++c) M.quad(a + c, a + c + 1, b + c + 1, b + c); M.quad(a + w - 1, a, b, b + w - 1); }
	M.smoothNormals(); k.g[m].append(M, k.xf);
}
void cover(Kit& k, Mat m, const Poly& p, float thick, float reach, int seg, int rows, const Tone& tone, uint32_t seed, float ledge) {
	struct F { V3 n; float d; }; std::vector<F> up, dn, side; for (const Pts& q : p.f) { const V3 n = faceN(q); (n.z > ledge ? up : n.z < -.02f ? dn : side).push_back({n, dot(n, q[0])}); } if (up.empty()) return; const V3 c = p.mid();
	auto top = [&](float x, float y) { float z = 1e9f; for (const F& f : up) z = std::min(z, (f.d - f.n.x * x - f.n.y * y) / f.n.z); return z; }; auto in = [&](float x, float y) { const float z = top(x, y); for (const F& f : side) if (f.n.x * x + f.n.y * y + f.n.z * z > f.d) return false; for (const F& f : dn) if ((f.d - f.n.x * x - f.n.y * y) / f.n.z > z - .04f) return false; return true; };
	std::vector<float> R(size_t(seg), 0.f); for (int i = 0; i < seg; ++i) { const float a = kTau * float(i) / float(seg), x = std::cos(a), y = std::sin(a); float lo = 0, hi = p.reach({x, y, 0}) - c.x * x - c.y * y + .01f; for (int s = 0; s < 14; ++s) { const float t = (lo + hi) * .5f; (in(c.x + x * t, c.y + y * t) ? lo : hi) = t; } R[size_t(i)] = lo * reach * (1 + .16f * (vnoise(x * 1.9f + 7, y * 1.9f + float(seed % 23u), seed) - .5f)); }
	Mesh M = dome(seg, rows, [&](float a, float t) { const int i = int(a / kTau * float(seg) + .5f) % seg; const float q = std::pow(1 - t, .8f), rr = R[size_t(i)] * q, x = c.x + std::cos(a) * rr, y = c.y + std::sin(a) * rr; const float h = t <= 0 ? -thick * .35f : thick * std::pow(1 - q * q * q, .55f) * (.75f + .5f * vnoise(x * 1.7f, y * 1.7f, seed + 3u)); return V3{x, y, top(x, y) + h}; });
	M.smoothNormals(); for (Vertex& q : M.v) { q.u = q.p.x * .35f; q.v = q.p.y * .35f; q.c = tone(q.p, q.n); } k.g[m].append(M, k.xf);
}
void mound(Kit& k, Mat m, V3 c, V3 r, int seg, int rows, const Tone& tone, uint32_t seed, float rough, float tuck) {
	Mesh M = dome(seg, rows, [&](float a, float t) { const float q = std::cos(t * kPi * .5f), x = std::cos(a), y = std::sin(a), e = 1 + rough * (vnoise(x * 1.7f + 9, y * 1.7f + float(seed % 17u), seed) * 2 - 1) * (1 - t * .6f); return c + V3{x * r.x * q * e, y * r.y * q * e, t <= 0 ? -tuck * r.z : r.z * std::sin(t * kPi * .5f) * (1 + rough * .4f * (vnoise(x * q * 2.3f + 3, y * q * 2.3f, seed + 5u) * 2 - 1))}; });
	M.smoothNormals(); for (Vertex& q : M.v) { q.u = q.p.x * .35f; q.v = q.p.y * .35f; q.c = tone(q.p, q.n); } k.g[m].append(M, k.xf);
}

// ------------------------------------------------------------------ gewachsene Koerper
float capsule(V3 p, V3 a, V3 b, float ra, float rb) { const V3 ab = b - a; const float t = clampf(dot(p - a, ab) / std::max(1e-6f, len2(ab)), 0, 1); return len(p - (a + ab * t)) - mix(ra, rb, t); }
Mesh dome(int seg, int rows, const std::function<V3(float, float)>& at) {
	Mesh M; for (int j = 0; j < rows; ++j) for (int i = 0; i < seg; ++i) M.add({at(kTau * float(i) / float(seg), float(j) / float(rows)), {}, 0, 0, {}}); const uint32_t top = M.add({at(0, 1), {}, 0, 0, {}}), S = uint32_t(seg), R = uint32_t(rows); for (uint32_t j = 0; j < R; ++j) for (uint32_t i = 0; i < S; ++i) { const uint32_t a = j * S + i, b = j * S + (i + 1) % S; if (j + 1 == R) M.tri(a, b, top); else M.quad(a, b, b + S, a + S); } return M;
}
Mesh skin(V3 lo, V3 hi, float c, const std::function<float(V3)>& d) {
	const int nx = int(std::ceil((hi.x - lo.x) / c)) + 1, ny = int(std::ceil((hi.y - lo.y) / c)) + 1, nz = int(std::ceil((hi.z - lo.z) / c)) + 1; auto id = [&](int x, int y, int z) { return (size_t(z) * size_t(ny) + size_t(y)) * size_t(nx) + size_t(x); };
	std::vector<float> g(size_t(nx) * size_t(ny) * size_t(nz)); for (int z = 0; z < nz; ++z) for (int y = 0; y < ny; ++y) for (int x = 0; x < nx; ++x) g[id(x, y, z)] = d(lo + V3{float(x), float(y), float(z)} * c); std::vector<int32_t> vi(g.size(), -1); Mesh M;
	static const int E[12][2] = {{0, 1}, {2, 3}, {4, 5}, {6, 7}, {0, 2}, {1, 3}, {4, 6}, {5, 7}, {0, 4}, {1, 5}, {2, 6}, {3, 7}}; auto corner = [](int q) { return V3{float(q & 1), float((q >> 1) & 1), float(q >> 2)}; };
	for (int z = 0; z + 1 < nz; ++z) for (int y = 0; y + 1 < ny; ++y) for (int x = 0; x + 1 < nx; ++x) {
		float v[8]; int mk = 0; for (int q = 0; q < 8; ++q) { v[q] = g[id(x + (q & 1), y + ((q >> 1) & 1), z + (q >> 2))]; if (v[q] < 0) mk |= 1 << q; } if (mk == 0 || mk == 255) continue; V3 m; int n = 0; for (const auto& e : E) { const float a = v[e[0]], b = v[e[1]]; if ((a < 0) == (b < 0)) continue; m += mix(corner(e[0]), corner(e[1]), a / (a - b)); ++n; }
		V3 p = lo + (V3{float(x), float(y), float(z)} + m * (1.f / float(n))) * c; const float h = c * .4f; const V3 gr{d(p + V3{h, 0, 0}) - d(p - V3{h, 0, 0}), d(p + V3{0, h, 0}) - d(p - V3{0, h, 0}), d(p + V3{0, 0, h}) - d(p - V3{0, 0, h})}; const float gl = len(gr) / (2 * h); if (gl > .2f) p -= norm(gr) * clampf(d(p) / gl, -.45f * c, .45f * c); // einmal auf die Flaeche zu
		vi[id(x, y, z)] = int32_t(M.add({p, {}, 0, 0, {}}));
	}
	auto at = [&](int x, int y, int z) { return x < 0 || y < 0 || z < 0 ? -1 : vi[id(x, y, z)]; };
	auto quad = [&](int a, int b, int e, int f, bool flip) { if (a < 0 || b < 0 || e < 0 || f < 0) return; if (flip) std::swap(b, f); const uint32_t A = uint32_t(a), B = uint32_t(b), C = uint32_t(e), D = uint32_t(f); if (len2(M.v[A].p - M.v[C].p) <= len2(M.v[B].p - M.v[D].p)) { M.tri(A, B, C); M.tri(A, C, D); } else { M.tri(A, B, D); M.tri(B, C, D); } };
	for (int z = 0; z < nz; ++z) for (int y = 0; y < ny; ++y) for (int x = 0; x < nx; ++x) { const bool in = g[id(x, y, z)] < 0;
		if (x + 1 < nx && in != (g[id(x + 1, y, z)] < 0)) quad(at(x, y - 1, z - 1), at(x, y, z - 1), at(x, y, z), at(x, y - 1, z), !in);
		if (y + 1 < ny && in != (g[id(x, y + 1, z)] < 0)) quad(at(x - 1, y, z - 1), at(x - 1, y, z), at(x, y, z), at(x, y, z - 1), !in);
		if (z + 1 < nz && in != (g[id(x, y, z + 1)] < 0)) quad(at(x - 1, y - 1, z), at(x, y - 1, z), at(x, y, z), at(x - 1, y, z), !in); }
	return M;
}
void simplify(Mesh& M, size_t want) { // Fehlerquadriken: jede Kante faellt auf den Ort, der den alten Flaechen am naechsten liegt
	size_t live = M.i.size() / 3; if (live <= want) return; const size_t nv = M.v.size(), nt = live; struct Q { double a = 0, b = 0, c = 0, d = 0, e = 0, f = 0, g = 0, h = 0, i = 0, j = 0;
		void plane(V3 n, double w, double k) { a += k * double(n.x) * double(n.x); b += k * double(n.x) * double(n.y); c += k * double(n.x) * double(n.z); d += k * double(n.x) * w; e += k * double(n.y) * double(n.y); f += k * double(n.y) * double(n.z); g += k * double(n.y) * w; h += k * double(n.z) * double(n.z); i += k * double(n.z) * w; j += k * w * w; }
		void add(const Q& o) { a += o.a; b += o.b; c += o.c; d += o.d; e += o.e; f += o.f; g += o.g; h += o.h; i += o.i; j += o.j; }
		double err(V3 p) const { const double x = double(p.x), y = double(p.y), z = double(p.z); return a * x * x + 2 * b * x * y + 2 * c * x * z + 2 * d * x + e * y * y + 2 * f * y * z + 2 * g * y + h * z * z + 2 * i * z + j; } };
	std::vector<V3> p(nv); for (size_t v = 0; v < nv; ++v) p[v] = M.v[v].p; std::vector<std::array<uint32_t, 3>> t(nt); std::vector<Q> q(nv); std::vector<std::vector<uint32_t>> vt(nv); std::vector<uint8_t> dead(nt, 0), gone(nv, 0); std::vector<uint32_t> ver(nv, 0); std::unordered_map<uint64_t, int> edge; auto ek = [](uint32_t a, uint32_t b) { return a < b ? (uint64_t(a) << 32) | b : (uint64_t(b) << 32) | a; };
	for (size_t f = 0; f < nt; ++f) { for (size_t j = 0; j < 3; ++j) { t[f][j] = M.i[f * 3 + j]; vt[t[f][j]].push_back(uint32_t(f)); } const V3 c = cross(p[t[f][1]] - p[t[f][0]], p[t[f][2]] - p[t[f][0]]); const float A = len(c); if (A > 1e-12f) { const V3 n = c * (1 / A); const double w = -double(dot(n, p[t[f][0]])); for (uint32_t v : t[f]) q[v].plane(n, w, double(A) * .5); } for (size_t j = 0; j < 3; ++j) ++edge[ek(t[f][j], t[f][(j + 1) % 3])]; }
	for (size_t f = 0; f < nt; ++f) for (size_t j = 0; j < 3; ++j) { const uint32_t a = t[f][j], b = t[f][(j + 1) % 3]; if (edge[ek(a, b)] != 1) continue; const V3 n = norm(cross(p[t[f][1]] - p[t[f][0]], p[t[f][2]] - p[t[f][0]])), s = norm(cross(p[b] - p[a], n)); const double w = -double(dot(s, p[a])), k = double(len2(p[b] - p[a])) * 4; q[a].plane(s, w, k); q[b].plane(s, w, k); } // offene Raender halten
	struct E { double c; uint32_t a, b, va, vb; V3 x; bool operator<(const E& o) const { return c != o.c ? c > o.c : a != o.a ? a > o.a : b > o.b; } }; std::priority_queue<E> heap;
	auto push = [&](uint32_t a, uint32_t b) { Q s = q[a]; s.add(q[b]); const V3 mid = (p[a] + p[b]) * .5f; V3 x = mid; double c = s.err(mid); auto tr = [&](V3 y) { const double e = s.err(y); if (e < c) { c = e; x = y; } }; tr(p[a]); tr(p[b]); const double D = s.a * (s.e * s.h - s.f * s.f) - s.b * (s.b * s.h - s.f * s.c) + s.c * (s.b * s.f - s.e * s.c);
		if (std::fabs(D) > 1e-9) { const double r0 = -s.d, r1 = -s.g, r2 = -s.i; const V3 y{float((r0 * (s.e * s.h - s.f * s.f) - s.b * (r1 * s.h - s.f * r2) + s.c * (r1 * s.f - s.e * r2)) / D), float((s.a * (r1 * s.h - r2 * s.f) - r0 * (s.b * s.h - s.f * s.c) + s.c * (s.b * r2 - r1 * s.c)) / D), float((s.a * (s.e * r2 - s.f * r1) - s.b * (s.b * r2 - r1 * s.c) + r0 * (s.b * s.f - s.e * s.c)) / D)}; if (len2(y - mid) < 4 * len2(p[a] - p[b])) tr(y); }
		heap.push({c + 1e-7 * double(len2(p[a] - p[b])), a, b, ver[a], ver[b], x}); };
	for (const auto& e : edge) push(uint32_t(e.first >> 32), uint32_t(e.first & 0xffffffffu)); std::vector<uint32_t> ring;
	while (live > want && !heap.empty()) {
		const E e = heap.top(); heap.pop(); if (gone[e.a] || gone[e.b] || ver[e.a] != e.va || ver[e.b] != e.vb) continue; bool ok = true; int shared = 0;
		for (int s = 0; s < 2 && ok; ++s) { const uint32_t v = s ? e.b : e.a, o = s ? e.a : e.b; for (uint32_t f : vt[v]) { if (dead[f]) continue; const auto& T = t[f]; if (T[0] == o || T[1] == o || T[2] == o) { shared += s == 0; continue; } V3 c[3], d[3]; for (size_t j = 0; j < 3; ++j) { c[j] = p[T[j]]; d[j] = T[j] == v ? e.x : c[j]; } const V3 n0 = cross(c[1] - c[0], c[2] - c[0]), n1 = cross(d[1] - d[0], d[2] - d[0]); if (dot(n0, n1) < .25f * len(n0) * len(n1) || len2(n1) < 1e-14f) { ok = false; break; } } }
		if (!ok || shared > 2) continue; ring.clear(); auto nb = [&](uint32_t v, std::vector<uint32_t>& o) { for (uint32_t f : vt[v]) if (!dead[f]) for (uint32_t w : t[f]) if (w != v) o.push_back(w); std::sort(o.begin(), o.end()); o.erase(std::unique(o.begin(), o.end()), o.end()); }; std::vector<uint32_t> ra, rb; nb(e.a, ra); nb(e.b, rb); int both = 0; for (uint32_t w : ra) both += std::binary_search(rb.begin(), rb.end(), w); if (both > shared) continue; // sonst entstuende eine doppelte Wand
		p[e.a] = e.x; q[e.a].add(q[e.b]); gone[e.b] = 1; for (uint32_t f : vt[e.b]) { if (dead[f]) continue; auto& T = t[f]; if (T[0] == e.a || T[1] == e.a || T[2] == e.a) { dead[f] = 1; --live; continue; } for (uint32_t& w : T) if (w == e.b) w = e.a; vt[e.a].push_back(f); } vt[e.b].clear(); auto& va = vt[e.a]; va.erase(std::remove_if(va.begin(), va.end(), [&](uint32_t f) { return dead[f]; }), va.end()); ++ver[e.a]; nb(e.a, ring); for (uint32_t w : ring) push(std::min(e.a, w), std::max(e.a, w));
	}
	Mesh o; std::vector<uint32_t> to(nv, ~0u); for (size_t f = 0; f < nt; ++f) { if (dead[f]) continue; uint32_t n[3]; for (size_t j = 0; j < 3; ++j) { const uint32_t v = t[f][j]; if (to[v] == ~0u) to[v] = o.add({p[v], {}, 0, 0, {}}); n[j] = to[v]; } o.tri(n[0], n[1], n[2]); } M = std::move(o);
}
void dress(Kit& k, Mat m, const Mesh& R, const Tone& tone, float crease, float uv) {
	const size_t nt = R.i.size() / 3; std::vector<V3> fn(nt), fu(nt); std::vector<std::vector<uint32_t>> at(R.v.size()); for (size_t f = 0; f < nt; ++f) { const V3 a = R.v[R.i[f * 3]].p; fn[f] = cross(R.v[R.i[f * 3 + 1]].p - a, R.v[R.i[f * 3 + 2]].p - a); fu[f] = norm(fn[f]); for (size_t j = 0; j < 3; ++j) at[R.i[f * 3 + j]].push_back(uint32_t(f)); }
	Mesh& M = k.g[m]; std::unordered_map<uint64_t, uint32_t> seen;
	for (size_t f = 0; f < nt; ++f) { if (len2(fn[f]) < 1e-14f) continue; const V3 u = fu[f], a{std::fabs(u.x), std::fabs(u.y), std::fabs(u.z)}; const uint32_t ax = a.z > a.x && a.z > a.y ? 2 : a.x > a.y ? 0 : 1; uint32_t id[3];
		for (size_t j = 0; j < 3; ++j) { const uint32_t v = R.i[f * 3 + j]; V3 n; for (uint32_t g : at[v]) if (dot(fu[g], u) > crease) n += fn[g]; n = norm(n, u); auto z = [](float x) { return uint64_t(int(std::lround(x * 40.f)) + 64) & 127u; }; const uint64_t key = (uint64_t(v) << 32) | (z(n.x) << 16) | (z(n.y) << 9) | (z(n.z) << 2) | ax; const auto it = seen.find(key); if (it != seen.end()) { id[j] = it->second; continue; }
			const V3 p = R.v[v].p; id[j] = M.add({k.xf.at(p), k.xf.dir(n), (ax == 2 ? p.x : p.z) * uv, (ax == 0 ? p.y : ax == 1 ? p.x : p.y) * uv, tone(p, n)}); seen[key] = id[j]; }
		M.tri(id[0], id[1], id[2]); }
}
void solid(Kit& k, Mat m, const Mesh& R, uint8_t flags) { const uint8_t f0 = k.flags; k.flags = uint8_t(k.flags | flags); for (size_t f = 0; f + 2 < R.i.size(); f += 3) k.colTri(R.v[R.i[f]].p, R.v[R.i[f + 1]].p, R.v[R.i[f + 2]].p, m); k.flags = f0; }
} // namespace aether::sculpt
