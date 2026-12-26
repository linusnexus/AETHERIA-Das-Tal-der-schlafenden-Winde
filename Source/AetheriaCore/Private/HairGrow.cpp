#include "HairGrow.h"
#include <algorithm>
#include <cmath>

namespace aether::hair {
namespace {
bool ray(V3 d, V3 a, V3 b, V3 c, float& r, float& u, float& v) { // aus dem Ursprung
	const V3 e = b - a, g = c - a, h = cross(d, g); const float q = dot(e, h); if (std::fabs(q) < 1e-14f) return false; const float i = 1 / q; u = -dot(a, h) * i; if (u < -.002f || u > 1.002f) return false;
	const V3 x = cross(-a, e); v = dot(d, x) * i; if (v < -.002f || u + v > 1.002f) return false; r = dot(g, x) * i; return r > 0;
}
const std::vector<V3>& compass() { static const std::vector<V3> d = [] { std::vector<V3> o; for (int j = 0; j < Head::NE; ++j) for (int i = 0; i < Head::NA; ++i) o.push_back(polar((float(i) + .5f) / Head::NA * kTau - kPi, (float(j) + .5f) / Head::NE * kPi - kPi / 2)); return o; }(); return d; }
bool arm(const BodySkin& s, uint32_t v) {
	const Zone z = v < s.zone.size() ? s.zone[v] : Zone::Brust; if (z >= Zone::OberarmL && z <= Zone::HandR) return true; if (v >= s.bone.size()) return false;
	size_t t = 0; for (size_t e = 1; e < 4; ++e) if (s.weight[v][e] > s.weight[v][t]) t = e; const int b = s.bone[v][t]; return (b >= int(BodyBone::UpperArmL) && b <= int(BodyBone::PinkyL3)) || (b >= int(BodyBone::UpperArmR) && b <= int(BodyBone::PinkyR3));
}
size_t cell(int i, int j) { return size_t(std::clamp(j, 0, Head::NE - 1)) * Head::NA + size_t((i % Head::NA + Head::NA) % Head::NA); }
void blur(std::vector<float>& m, const std::vector<uint8_t>* only = nullptr) { const std::vector<float> o = m; for (int j = 1; j < Head::NE - 1; ++j) for (int i = 0; i < Head::NA; ++i) { const size_t q = cell(i, j); if (only && !(*only)[q]) continue; float s = 0; for (int y = -1; y <= 1; ++y) for (int x = -1; x <= 1; ++x) s += o[cell(i + x, j + y)] * (x ? 1.f : 2.f) * (y ? 1.f : 2.f); m[q] = s / 16; } }
} // namespace

// ------------------------------------------------------------------ Kopf und Rumpf als Karten
Head::Head(const BodyFit& fit) : f(fit) {
	k = clampf((f.crown.z - f.chin.z) / .215f, .4f, 1.8f); float lo = 9, hi = -9; const float z = f.brow.z + .03f * k;
	for (const V3& p : f.p) if (std::fabs(p.y) < .012f * k && std::fabs(p.z - z) < .012f * k && std::fabs(p.x - f.crown.x) < .2f * k) { lo = std::min(lo, p.x); hi = std::max(hi, p.x); }
	if (hi < lo) { hi = f.brow.x; lo = hi - .19f * k; } c = {(lo + hi) * .5f, 0, f.brow.z + .012f * k}; carve(); hull(); hairline();
}
float Head::at(const std::vector<float>& m, V3 d) const {
	const float a = (std::atan2(d.y, d.x) + kPi) / kTau * NA - .5f, e = clampf((std::asin(clampf(d.z, -1, 1)) + kPi / 2) / kPi * NE - .5f, 0, NE - 1.001f); const int i = int(std::floor(a)), j = int(e); const float x = a - float(i), y = e - float(j);
	return mix(mix(m[cell(i, j)], m[cell(i + 1, j)], x), mix(m[cell(i, j + 1)], m[cell(i + 1, j + 1)], x), y);
}
V3 Head::normal(V3 d, bool ears) const {
	const std::vector<float>& m = ears ? over : skull; const V3 u = norm(cross(std::fabs(d.z) < .9f ? V3{0, 0, 1} : V3{1, 0, 0}, d)), v = cross(d, u); auto P = [&](V3 x) { x = norm(x); return x * at(m, x); }; constexpr float h = .05f;
	const V3 n = norm(cross(P(d + u * h) - P(d - u * h), P(d + v * h) - P(d - v * h)), d); return dot(n, d) < 0 ? -n : n;
}
void Head::carve() {
	const BodySkin& s = bodySkin(); const std::vector<V3>& D = compass(); const size_t n = size_t(NA) * NE; skin.assign(n, 0); mask.assign(n, 0); face.assign(n, -1); std::vector<float> first(n, 9); const float low = f.chin.z - .035f * k;
	for (size_t t = 0; t + 2 < s.tri.size(); t += 3) {
		V3 q[3]; float a[3], e[3]; bool ok = true; for (size_t i = 0; i < 3 && ok; ++i) { q[i] = f.p[s.tri[t + i]]; if (q[i].z < low) ok = false; q[i] = q[i] - c; if (len2(q[i]) > sqr(.27f * k)) ok = false; } if (!ok) continue;
		for (int i = 0; i < 3; ++i) { a[i] = std::atan2(q[i].y, q[i].x); e[i] = std::asin(clampf(q[i].z / std::max(1e-6f, len(q[i])), -1, 1)); if (i) a[i] = a[0] + wrapPi(a[i] - a[0]); }
		const float a0 = std::min({a[0], a[1], a[2]}), a1 = std::max({a[0], a[1], a[2]}), e0 = std::min({e[0], e[1], e[2]}), e1 = std::max({e[0], e[1], e[2]}); const bool pole = a1 - a0 > 2.4f || e1 > 1.45f;
		const float mm = 1.2f / std::max(.08f, std::cos(std::max(std::fabs(e0), std::fabs(e1)))); int i0 = int(std::floor((a0 + kPi) / kTau * NA - mm)), i1 = int(std::ceil((a1 + kPi) / kTau * NA + mm)); if (pole || i1 - i0 >= NA) { i0 = 0; i1 = NA - 1; }
		const int j0 = std::max(0, int((e0 + kPi / 2) / kPi * NE - 1.5f)), j1 = pole && e1 > 0 ? NE - 1 : std::min(NE - 1, int((e1 + kPi / 2) / kPi * NE + 1.5f));
		for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) { const size_t w = cell(i, j); float r, u, v; if (!ray(D[w], q[0], q[1], q[2], r, u, v)) continue; if (r > skin[w]) { skin[w] = r; face[w] = int32_t(t); mask[w] = s.scalp[s.tri[t]] * (1 - u - v) + s.scalp[s.tri[t + 1]] * u + s.scalp[s.tri[t + 2]] * v; } if (r > .045f * k) first[w] = std::min(first[w], r); }
	}
	for (int pass = 0; pass < 60; ++pass) { bool left = false; const std::vector<float> o = skin; for (int j = 0; j < NE; ++j) for (int i = 0; i < NA; ++i) { const size_t w = cell(i, j); if (o[w] > 0) continue; float t = 0; int m = 0; for (const int* x : {(const int[2]){1, 0}, (const int[2]){-1, 0}, (const int[2]){0, 1}, (const int[2]){0, -1}}) { if (j + x[1] < 0 || j + x[1] >= NE) continue; const float r = o[cell(i + x[0], j + x[1])]; if (r > 0) { t += r; ++m; } } if (m) skin[w] = t / float(m); else left = true; } if (!left) break; }
	// Ohren: der erste Durchstoss ist der Schaedel darunter
	const V3 E = f.ear[1] - c; earA = std::atan2(std::fabs(E.y), E.x); skull = skin; std::vector<uint8_t> ear(n, 0);
	for (size_t w = 0; w < n; ++w) { const float r = first[w] < 8 ? first[w] : skin[w]; const V3 P = D[w] * r; if (std::fabs(P.y) < .035f * k || P.x < E.x - .050f * k || P.x > E.x + .034f * k || P.z < E.z - .046f * k || P.z > E.z + .080f * k) continue; ear[w] = 1; skull[w] = r; }
	for (int q = 0; q < 6; ++q) blur(skull, &ear); blur(skull); over = skull; for (size_t w = 0; w < n; ++w) over[w] = std::min(skin[w], skull[w] + .024f * k); for (int q = 0; q < 3; ++q) blur(over); for (size_t w = 0; w < n; ++w) over[w] = std::max(over[w], skull[w]);
}
V3 Head::axis(float z) const { if (z >= ax[3].z) return {ax[3].x, 0, z}; for (int i = 2; i >= 0; --i) if (z >= ax[i].z || i == 0) return {mix(ax[i].x, ax[i + 1].x, clampf((z - ax[i].z) / std::max(1e-4f, ax[i + 1].z - ax[i].z), 0, 1)), 0, z}; return {ax[0].x, 0, z}; }
void Head::hull() { // Hals und Rumpf: groesster Abstand von der Achse je Hoehe und Richtung, ohne Arme
	ax[0] = f.bone(BodyBone::Spine1).p; ax[1] = f.bone(BodyBone::Spine3).p; ax[2] = f.bone(BodyBone::Neck).p; ax[3] = f.bone(BodyBone::Head).p; dz = .006f * k; z0 = f.chin.z + .06f * k - dz * TZ; trunk.assign(size_t(TA) * TZ, 0); const BodySkin& s = bodySkin();
	for (size_t t = 0; t + 2 < s.tri.size(); t += 3) {
		const uint32_t id[3] = {s.tri[t], s.tri[t + 1], s.tri[t + 2]}; const V3 q[3] = {f.p[id[0]], f.p[id[1]], f.p[id[2]]}; const float lo = std::min({q[0].z, q[1].z, q[2].z}), hi = std::max({q[0].z, q[1].z, q[2].z}); if (hi < z0 || lo > z0 + dz * TZ || arm(s, id[0]) || arm(s, id[1]) || arm(s, id[2])) continue;
		for (int j = std::max(0, int((lo - z0) / dz - .5f)); j < TZ && z0 + (float(j) + .5f) * dz <= hi; ++j) {
			const float z = z0 + (float(j) + .5f) * dz; if (z < lo) continue; const V3 A = axis(z); V3 p[2]; int n = 0; for (int e = 0; e < 3 && n < 2; ++e) { const V3 a = q[e], b = q[(e + 1) % 3]; if ((a.z <= z) == (b.z <= z)) continue; p[n++] = mix(a, b, (z - a.z) / (b.z - a.z)) - A; } if (n < 2) continue;
			float a = std::atan2(p[0].y, p[0].x); const float w = wrapPi(std::atan2(p[1].y, p[1].x) - a); if (w < 0) { a += w; std::swap(p[0], p[1]); } const int i0 = int(std::ceil((a + kPi) / kTau * TA - .5f - 1e-3f)), i1 = int(std::floor((a + std::fabs(w) + kPi) / kTau * TA - .5f + 1e-3f)); const V3 g = p[1] - p[0];
			for (int i = i0; i <= i1; ++i) { const float x = (float(i) + .5f) / TA * kTau - kPi; const V3 d{std::cos(x), std::sin(x), 0}; const float m = d.x * g.y - d.y * g.x; if (std::fabs(m) < 1e-9f) continue; const float r = (p[0].x * g.y - p[0].y * g.x) / m; float& o = trunk[size_t(j) * TA + size_t((i % TA + TA) % TA)]; if (r > o && r < .4f) o = r; }
		}
	}
	const std::vector<float> o = trunk; for (int j = 1; j < TZ - 1; ++j) for (int i = 0; i < TA; ++i) { float a = 0, b = 0; for (int y = -1; y <= 1; ++y) for (int x = -1; x <= 1; ++x) { const float r = o[size_t(j + y) * TA + size_t((i + x + TA) % TA)]; if (r > 0) { const float w = (x ? 1.f : 2.f) * (y ? 1.f : 2.f); a += r * w; b += w; } } trunk[size_t(j) * TA + size_t(i)] = b > 0 ? a / b : 0; }
}
float Head::body(V3 p, V3& n) const {
	const V3 A = axis(p.z), u0 = p - A; const float r = std::sqrt(u0.x * u0.x + u0.y * u0.y), z = (p.z - z0) / dz - .5f, a = (std::atan2(u0.y, u0.x) + kPi) / kTau * TA - .5f; const V3 u = r > 1e-5f ? V3{u0.x / r, u0.y / r, 0} : V3{-1, 0, 0}; n = u; if (z < 2 || z > TZ - 4) return 1;
	auto R = [&](float x, float y) { const int i = int(std::floor(x)), j = int(y); const float s = x - float(i), t = y - float(j); auto g = [&](int l, int m) { return trunk[size_t(m) * TA + size_t(((l % TA) + TA) % TA)]; }; return mix(mix(g(i, j), g(i + 1, j), s), mix(g(i, j + 1), g(i + 1, j + 1), s), t); };
	const float R0 = R(a, z); if (R0 <= 0) return 1; const float ra = (R(a + 1.5f, z) - R(a - 1.5f, z)) / (3 * kTau / TA) / std::max(R0, .03f), rz = (R(a, z + 1.5f) - R(a, z - 1.5f)) / (3 * dz); const V3 g = u - V3{-u.y, u.x, 0} * clampf(ra, -3, 3) - V3{0, 0, 1} * clampf(rz, -5, 5); const float l = len(g); n = g * (1 / l); return (r - R0) / l;
}
float Head::clear(V3 p, V3& n, bool ears) const {
	const float up = smooth(c.z - .125f * k, c.z - .075f * k, p.z); float a = 9, b = 9; V3 na{0, 0, 1}, nb{0, 0, 1}; if (up > 0) { const V3 q = p - c; const float r = len(q); const V3 d = r > 1e-5f ? q * (1 / r) : V3{0, 0, 1}; na = normal(d, ears); a = (r - at(ears ? over : skull, d)) * std::max(.4f, dot(na, d)); }
	if (up < 1) b = body(p, nb); if (up >= 1) { n = na; return a; } if (up <= 0) { n = nb; return b; } n = norm(mix(nb, na, up), na); return std::min(a, b);
}
SkinSpot Head::spot(V3 d) const {
	const BodySkin& s = bodySkin(); const int i = int(std::floor((std::atan2(d.y, d.x) + kPi) / kTau * NA)), j = int(clampf((std::asin(clampf(d.z, -1, 1)) + kPi / 2) / kPi * NE, 0, NE - 1)); SkinSpot o; int32_t any = -1;
	for (int y = -1; y <= 1; ++y) for (int x = -1; x <= 1; ++x) { const int32_t t = face[cell(i + x, j + y)]; if (t < 0) continue; if (any < 0 || (!x && !y)) any = t; const uint32_t* q = &s.tri[size_t(t)]; float r, u, v; if (!ray(d, f.p[q[0]] - c, f.p[q[1]] - c, f.p[q[2]] - c, r, u, v) || r <= o.d) continue; o.d = r; o.a = q[0]; o.b = q[1]; o.c = q[2]; o.v = sat(u); o.w = sat(v); o.u = std::max(0.f, 1 - o.v - o.w); }
	if (o.d < 0 && any >= 0) { const uint32_t* q = &s.tri[size_t(any)]; o.a = q[0]; o.b = q[1]; o.c = q[2]; o.u = o.v = o.w = 1.f / 3; o.d = 1; } if (o.d >= 0) { o.p = f.p[o.a] * o.u + f.p[o.b] * o.v + f.p[o.c] * o.w; o.n = norm(f.n[o.a] * o.u + f.n[o.b] * o.v + f.n[o.c] * o.w, d); } return o;
}
void Head::hairline() { // Haaransatz je Richtung: von oben her die erste Stelle, an der die Kopfhaut-Maske unter die Haelfte faellt
	for (int q = 0; q < 2; ++q) blur(mask); line.assign(NA, -kPi / 2);
	for (int i = 0; i < NA; ++i) for (int j = NE - 2; j >= 0; --j) { const float a = mask[cell(i, j + 1)], b = mask[cell(i, j)]; if (a >= .5f && b < .5f) { line[size_t(i)] = (float(j) + .5f + (.5f - b) / std::max(1e-4f, a - b)) / NE * kPi - kPi / 2; break; } }
	for (int q = 0; q < 2; ++q) { const std::vector<float> o = line; for (int i = 0; i < NA; ++i) line[size_t(i)] = (o[size_t((i + NA - 1) % NA)] + o[size_t(i)] * 2 + o[size_t((i + 1) % NA)]) * .25f; }
}
float Head::edge(V3 d) const {
	const float a = (std::atan2(d.y, d.x) + kPi) / kTau * NA - .5f, e = std::asin(clampf(d.z, -1, 1)); const int i = int(std::floor(a)); auto L = [&](int j) { return line[size_t((j % NA + NA) % NA)]; }; const float x = a - float(i), l = mix(L(i), L(i + 1), x), g = (mix(L(i + 1), L(i + 2), x) - mix(L(i - 1), L(i), x)) * NA / kTau / 2;
	return (e - l) * at(skull, d) / std::sqrt(1 + sqr(g / std::max(.25f, std::cos(e))));
}

// ------------------------------------------------------------------ Wege
void Path::at(float u, V3& q, V3& m) const { const float x = sat(u) * float(p.size() - 1); const size_t i = std::min(size_t(x), p.size() - 2); const float t = x - float(i); const V3 a = p[i ? i - 1 : 0], b = p[i], e = p[i + 1], g = p[std::min(i + 2, p.size() - 1)]; q = p.size() > 3 ? catmull(a, b, e, g, t) : mix(b, e, t); m = norm(mix(n[i], n[i + 1], t), n[i]); }
Path Path::cut(float a, float b) const { Path o; const int N = std::max(4, int(float(p.size()) * (b - a))); for (int i = 0; i <= N; ++i) { V3 q, m; at(mix(a, b, float(i) / float(N)), q, m); o.p.push_back(q); o.n.push_back(m); } return o; }
void Path::smooth(int times) { for (int t = 0; t < times; ++t) { const std::vector<V3> a = p, b = n; for (size_t i = 1; i + 1 < p.size(); ++i) { p[i] = (a[i - 1] + a[i] * 2 + a[i + 1]) * .25f; n[i] = norm(b[i - 1] + b[i] * 2 + b[i + 1], b[i]); } } }

Path grow(const Head& h, V3 d, const Way& w, const Flow& f, const V3* from, const V3* out) {
	Path o; const float k = h.k, L = w.len * k; const int N = std::clamp(int(L / (w.step * k)), 4, 150); const float ds = L / float(N), neck = h.f.bone(BodyBone::Neck).p.z; V3 n{0, 0, 1}, p;
	if (from) { p = *from; if (out) n = *out; else h.clear(p, n, false); p = p - n * (.0010f * k); } else { n = h.normal(d); p = h.point(d); const SkinSpot at = skinNear(h.f, p, zoneBit(Zone::Kopf)); if (at.ok() && at.d > .0006f * k) p = at.p; p = p - n * (.0016f * k); } // die Karte ist um die Ohren nur genaehert: der Ansatz sitzt auf der echten Haut
	V3 t = norm(norm(across(f(p, n, 0), n), {-1, 0, 0}) + n * w.rise), m = n; o.p.push_back(p); o.n.push_back(m);
	for (int i = 1; i <= N; ++i) {
		const float s = float(i) * ds, u = s / L, lay = w.lift * k * mix(1.f, w.ends, u) + w.cloth * k * smooth(neck + .03f * k, neck - .05f * k, p.z); V3 a; float up = h.clear(p, a, w.ears); const float near = 1 - smooth(lay * 1.3f + .003f * k, lay * 1.3f + .032f * k, up);
		V3 want = f(p, a, s / k); want = norm(want - a * (dot(want, a) * near), t); t = norm(t + (want - t) * (1 - std::exp(-ds / k * w.grip)), t); t.z -= w.fall * ds / k * (1 - .6f * near); t = norm(t, {0, 0, -1});
		V3 q = p + t * ds; const float need = lay * smooth(0, w.ramp, s / k); up = h.clear(q, a, w.ears); if (up < need) q += a * (need - up); else if (near > 0) q = q - a * ((up - need) * w.hug * near); t = norm(q - p, t); m = norm(mix(m, a, .3f), m); p = q; o.p.push_back(p); o.n.push_back(m);
		if (w.stop > 0 && dist(p, w.goal) < w.stop * k) break;
	}
	if (w.wave > 0 || w.curl > 0) { const Path b = o; for (size_t i = 0; i < b.p.size(); ++i) { const float s = float(i) * ds / k, g = smooth(.004f, .045f, s); const V3 T = norm(b.p[std::min(i + 1, b.p.size() - 1)] - b.p[i ? i - 1 : 0]), B = norm(cross(b.n[i], T), {0, 1, 0}), M = cross(T, B); const float x = kTau * s / w.wlen + w.phase, y = kTau * s / w.clen + w.phase;
		if (w.wave > 0) o.p[i] += (B * std::sin(x) + M * (.5f * (1 + std::sin(x * .83f + 1.3f)))) * (w.wave * k * g); if (w.curl > 0) { const V3 e = M * std::cos(y) + B * std::sin(y); o.p[i] += e * (w.curl * k * g * mix(w.curl0, 1.f, float(i) / float(b.p.size() - 1))) + M * (w.curl * k * g); o.n[i] = norm(mix(b.n[i], e, .6f * g), b.n[i]); } } }
	return o;
}
Path arc(const std::vector<V3>& q, const Head* h, int per) { Path o; const int n = int(q.size()); auto P = [&](int i) { return i < 0 ? q[0] * 2 - q[1] : i >= n ? q[size_t(n - 1)] * 2 - q[size_t(n - 2)] : q[size_t(i)]; }; for (int i = 0; i + 1 < n; ++i) for (int e = 0; e < per + (i + 2 == n); ++e) o.p.push_back(catmull(P(i - 1), P(i), P(i + 1), P(i + 2), float(e) / float(per))); for (const V3& p : o.p) { V3 m{0, 0, 1}; if (h) h->clear(p, m, true); o.n.push_back(m); } return o; }

Path sprout(const Head& h, const Root& r, V3 dir, float len, float lift, float fall, int steps, float top) {
	Path o; const BodyFit& f = h.f; const float k = h.k, ds = len * k / float(steps); V3 n = r.n, p = r.p - n * (.0008f * k), t = norm(across(dir, n) + n * .55f, n); o.p.push_back(p); o.n.push_back(n);
	for (int i = 1; i <= steps; ++i) {
		t = norm(t + (dir - t) * .5f, t); t.z -= fall * ds; t = norm(t, {0, 0, -1}); V3 q = p + t * ds; const SkinSpot s = skinNear(f, q, top > 0 ? zoneBit(Zone::Kopf) : zoneBit(Zone::Kopf) | zoneBit(Zone::Hals) | zoneBit(Zone::Brust));
		if (s.ok()) { const float d = dot(q - s.p, s.n) < 0 ? -s.d : s.d, need = lift * k * smooth(0, .5f, float(i) / float(steps)); n = norm(mix(n, s.n, .5f), n); if (d < need) q += s.n * (need - d); else if (top > 0 && d > top) q += s.n * (top - d); }
		t = norm(q - p, t); p = q; o.p.push_back(p); o.n.push_back(n);
	}
	return o;
}
V3 Head::behind(float z, float y, float gap) const { V3 p{c.x - .40f * k, y, z}, n; float lo = p.x, hi = c.x; for (float x = p.x; x < c.x; x += .004f * k) { p.x = x; if (clear(p, n, true) < gap) { hi = x; break; } lo = x; } for (int i = 0; i < 12; ++i) { p.x = (lo + hi) * .5f; if (clear(p, n, true) < gap) hi = p.x; else lo = p.x; } p.x = lo; return p; }

// ------------------------------------------------------------------ Straehnen, Zoepfe, Baender
void Coat::band(Path w, Band b) { if (w.p.size() < 2) return; Item i; i.way = std::move(w); i.b = b; i.id = count++; i.rank = rng.f(); i.hold = hold; item.push_back(std::move(i)); }
void Coat::tube(Path w, Band b) { if (w.p.size() < 2) return; Item i; i.way = std::move(w); i.b = b; i.id = count++; i.kind = 1; i.rank = rng.f(); i.hold = hold; item.push_back(std::move(i)); }
void Coat::lock(const Path& w, Band b, float split) {
	band(w, b); for (int e = -1; e <= 1; e += 2) { if (rng.f() > split) continue; Path s = w; const float a = float(e) * b.w * k * .34f, z = float(e) * b.w * k * r(.55f, 1.05f), y = pm(.0045f) * k; const size_t n = s.p.size(); for (size_t i = 0; i < n; ++i) { const float u = float(i) / float(n - 1); const V3 T = norm(w.p[std::min(i + 1, n - 1)] - w.p[i ? i - 1 : 0]), B = norm(cross(w.n[i], T), {0, 1, 0}); s.p[i] += B * mix(a, z, smooth(.1f, 1, u)) + w.n[i] * (y * smooth(.2f, 1, u) - .0008f * k); }
		Band c = b; c.w *= r(.30f, .52f); c.tip = .05f; c.thin = r(.3f, .55f); c.seg = std::max(4, b.seg - 1); c.keep = 0; band(s.cut(r(0, .12f) * std::min(1.f, .05f * k / std::max(1e-4f, w.length())), r(.84f, 1)), c); } // der Nachbar setzt hoechstens 6 mm weiter an: kein schwebender Ansatz
}
void Coat::fluff(const Path& w, int group, float out) { Path s = w; const size_t n = s.p.size(); const float a = pm(1), b = pm(1); for (size_t i = 0; i < n; ++i) { const float u = float(i) / float(n - 1); const V3 T = norm(w.p[std::min(i + 1, n - 1)] - w.p[i ? i - 1 : 0]), B = norm(cross(w.n[i], T), {0, 1, 0}); s.p[i] += (w.n[i] * (.4f + .6f * std::fabs(a)) + B * b) * (out * k * smooth(0, 1, u) * (.6f + .4f * std::sin(u * 5 + a * 3))); } Band c; c.w = r(.0010f, .0017f); c.bulge = 0; c.root = .7f; c.tip = .3f; c.thin = .3f; c.seg = 7; c.cross = 1; c.look = 3; c.group = group; band(s, c); }
void Coat::braid(const Path& w, float wide, float pitch, int group, float from, float to, float taper) {
	const float L = w.length() * (to - from), W = wide * k, turns = L / (pitch * k); const int N = std::clamp(int(turns * 8), 8, 140); for (int j = 0; j < 3; ++j) { Path s; for (int i = 0; i <= N; ++i) { const float u = float(i) / float(N), v = mix(from, to, u), g = mix(1.f, taper, u); V3 q, n, a, b, x; w.at(v, q, n); w.at(v - .004f, a, x); w.at(v + .004f, b, x); const V3 T = norm(b - a), B = norm(cross(n, T), {0, 1, 0}), M = cross(T, B); const float y = kTau * (turns * u + float(j) / 3); s.p.push_back(q + B * (W * .25f * g * std::sin(y)) + M * (W * .135f * g * std::sin(2 * y))); s.n.push_back(norm(M + B * (.75f * std::sin(y)))); }
		Band b; b.w = wide * .52f; b.depth = .74f; b.root = .9f; b.full = .02f; b.thin = 0; b.tip = taper; b.look = 6; b.group = group; b.seg = N; b.cross = 6; b.blend = .1f; b.keep = 2; tube(s, b); }
}
void Coat::wheat(const Path& w, float wide, float pitch, int group, float taper) { // Schuppen links und rechts, von aussen zur Mitte
	const float L = w.length(), P = pitch * k, W = wide * k; const int n = std::max(2, int(L / P)); { Path s = w; for (size_t i = 0; i < s.p.size(); ++i) s.p[i] = s.p[i] - s.n[i] * (W * .10f); Band b; b.w = wide * .74f; b.root = .9f; b.tip = taper * .8f; b.thin = 0; b.bulge = .12f; b.seg = std::max(6, n / 2); b.cross = 2; b.group = group; b.shade = .55f; b.keep = 2; band(s, b); }
	for (int i = 0; i < n * 2; ++i) { const float e = i & 1 ? 1.f : -1.f, u0 = (float(i) * .5f) / float(n), g = mix(1.f, taper, u0), du = 1 / float(n); Path s; const float X[4] = {.47f, .37f, .12f, -.08f}, Y[4] = {.02f, .20f, .24f, .10f}; for (int q = 0; q < 4; ++q) { V3 p, hn, a, b, x; const float u = std::min(1.f, u0 + (float(q) * .38f - .1f) * du); w.at(u, p, hn); w.at(u - .01f, a, x); w.at(u + .01f, b, x); const V3 T = norm(b - a), B = norm(cross(hn, T), {0, 1, 0}), M = cross(T, B); s.p.push_back(p + B * (e * W * X[q] * g) + M * (W * Y[q] * g)); s.n.push_back(norm(M + B * (e * (X[q] + .08f) * 1.5f))); }
		Band b; b.w = pitch * .98f * mix(1.f, g, .5f); b.root = .55f; b.tip = .35f; b.full = .4f; b.thin = .6f; b.bulge = .26f; b.seg = 3; b.cross = 2; b.group = group; b.look = 6; b.blend = .15f; band(s, b); }
}
void Coat::tie(V3 p, V3 along, float rad, float high, int group, bool metal) {
	Path w; const V3 u = norm(across(std::fabs(along.x) < .8f ? V3{1, 0, 0} : V3{0, 1, 0}, along)); const int n = metal ? 4 : 9; for (int i = 0; i <= n; ++i) { w.p.push_back(p + along * (high * k * (float(i) / float(n) - .5f))); w.n.push_back(u); } Band b; b.w = rad * 2; b.root = b.tip = 1; b.thin = 1; b.lump = metal ? .10f : .17f; b.look = metal ? 5 : 4; b.mat = metal ? Mat::Brass : Mat::Cloth; b.group = group; b.seg = n; b.cross = 10; b.blend = 0; b.keep = 2; b.closed = true; tube(w, b);
}
void Coat::tuft(V3 p, V3 along, V3 out, float len, float wide, int n, int group) {
	const V3 s = norm(cross(along, out), {0, 1, 0}); for (int i = 0; i < n; ++i) { const float a = kTau * (float(i) + r(-.3f, .3f)) / float(n), q = std::sqrt(rng.f()) * .5f + .5f; const V3 o = out * std::cos(a) + s * std::sin(a); const float l = len * r(.72f, 1.05f) * k, wd = wide * k * q; Path w; for (int e = 0; e <= 6; ++e) { const float u = float(e) / 6; w.p.push_back(p + along * (l * u) + o * (wd * (.32f + .75f * std::sin(std::min(1.f, u * 1.35f) * kPi * .62f) - .55f * u * u))); w.n.push_back(o); } Band b; b.w = wide * 1.05f; b.root = .5f; b.tip = .08f; b.thin = .42f; b.bulge = .24f; b.seg = 6; b.group = group; b.keep = i % 2 ? 0.f : 2.f; band(w, b); }
}
int Coat::chain(const Path& w, float from, float to, int cnt, int group, float stiff, float air, float mass, int bone) { Rope o; o.bone = bone >= 0 ? bone : int(hold.b[0]); o.group = group; o.stiff = stiff; o.air = air; o.mass = mass; for (int i = 0; i <= cnt; ++i) { V3 q, n; w.at(mix(from, to, float(i) / float(cnt)), q, n); o.p.push_back(q); } rope.push_back(o); return int(rope.size()) - 1; }
std::vector<V3> Coat::scalp(float gap, float margin, uint32_t seed) {
	std::vector<V3> o; const float R = .092f; const int N = int(4 * kPi * R * R / (gap * gap)); Rng g(seed); for (int i = 0; i < N; ++i) { const float z = 1 - 2 * (float(i) + .5f) / float(N), q = std::sqrt(std::max(0.f, 1 - z * z)), a = float(i) * 2.39996323f; V3 d{q * std::cos(a), q * std::sin(a), z}; const float j = gap / R * .38f; d = norm(d + V3{g.range(-j, j), g.range(-j, j), g.range(-j, j)}); if (h.edge(d) > margin * k) o.push_back(d); } return o;
}
std::vector<V3> Coat::brim(float gap, float a0, float a1, float in, uint32_t seed) {
	std::vector<V3> o; Rng g(seed); float left = 0; V3 last{}; const int N = 720; for (int i = 0; i <= N; ++i) { const float a = mix(a0, a1, float(i) / float(N)); const float x = (wrapPi(a) + kPi) / kTau * Head::NA - .5f; const int q = int(std::floor(x)); auto L = [&](int j) { return h.line[size_t((j % Head::NA + Head::NA) % Head::NA)]; }; const V3 d = polar(a, mix(L(q), L(q + 1), x - float(q)) + (in + g.range(-.0025f, .0035f)) / .092f); if (i) left -= dist(d, last) * .092f; last = d; if (left <= 0) { o.push_back(d); left += gap * g.range(.75f, 1.25f); } } return o;
}
std::vector<Root> Coat::skinRoots(const std::vector<float>& mask, float gap, uint32_t seed, const std::function<float(V3)>& keep) const {
	const BodySkin& s = bodySkin(); const BodyFit& f = h.f; std::vector<Root> o; if (mask.size() < f.p.size()) return o; Rng g(seed); const float unit = gap * gap * k * k; float carry = g.f();
	for (size_t t = 0; t + 2 < s.tri.size(); t += 3) {
		const uint32_t a = s.tri[t], b = s.tri[t + 1], c = s.tri[t + 2]; if (s.zone[a] != Zone::Kopf && s.zone[a] != Zone::Hals) continue; if (mask[a] + mask[b] + mask[c] < .15f) continue;
		carry += len(cross(f.p[b] - f.p[a], f.p[c] - f.p[a])) * .5f / unit;
		while (carry >= 1) { carry -= 1; float v = g.f(), w = g.f(); if (v + w > 1) { v = 1 - v; w = 1 - w; } const float u = 1 - v - w; if (mask[a] * u + mask[b] * v + mask[c] * w < g.range(.35f, .6f)) continue;
			Root r; r.p = f.p[a] * u + f.p[b] * v + f.p[c] * w; r.n = norm(f.n[a] * u + f.n[b] * v + f.n[c] * w); r.s.p = r.p; r.s.n = r.n; r.s.a = a; r.s.b = b; r.s.c = c; r.s.u = u; r.s.v = v; r.s.w = w; r.s.d = 0; if (keep && keep(r.p) <= g.f()) continue; o.push_back(r); }
	}
	return o;
}

// ------------------------------------------------------------------ Netz
void Coat::weights(V3 p, const Item& it, SkinVertex& v, int only) const {
	for (int q = 0; q < 4; ++q) { v.b[q] = it.hold.b[q]; v.w[q] = it.hold.w[q]; }
	int best = -1, seg = 0; float bd = 1e9f, bt = 0; bool any = false; // naechste Kette derselben Gruppe
	for (size_t r = 0; r < rope.size(); ++r) { const Rope& o = rope[r]; if (o.group != it.b.group || o.first < 0) continue; any = true; if (int(r) != only) continue; for (size_t i = 0; i + 1 < o.p.size(); ++i) { const V3 a = o.p[i], d = o.p[i + 1] - a; const float t = dot(p - a, d) / std::max(1e-9f, dot(d, d)), tc = clampf(t, 0, 1), dd = dist(p, a + d * tc); if (dd < bd) { bd = dd; best = int(r); seg = int(i); bt = i == 0 ? std::min(t, 1.f) : tc; } } }
	if (best >= 0 && !(seg == 0 && bt <= 0)) { // ab dem ersten Gelenk haengt die Ecke an den Kettenknochen, ueber die Gelenke weich verteilt
		const Rope& o = rope[size_t(best)]; const int n = int(o.p.size()) - 1, i0 = std::min(seg, n - 1); const float fr = seg >= n ? 1.f : bt; float own = 1, other = 0; int ob = -1;
		if (fr < .5f) { if (i0 > 0) { ob = i0 - 1; other = .5f - fr; own = 1 - other; } else own = std::min(1.f, 2 * fr); } else if (i0 + 1 < n) { ob = i0 + 1; other = fr - .5f; own = 1 - other; }
		const float rest = std::max(0.f, 1 - own - other); float sum = 0; for (int q = 0; q < 4; ++q) sum += it.hold.w[q]; int at = 0; SkinVertex o2; for (int q = 0; q < 4; ++q) { o2.b[q] = 0; o2.w[q] = 0; }
		o2.b[at] = uint8_t(o.first + i0); o2.w[at++] = own; if (ob >= 0 && other > 0) { o2.b[at] = uint8_t(o.first + ob); o2.w[at++] = other; }
		if (rest > 0 && sum > 0) for (int q = 0; q < 4 && at < 4; ++q) if (it.hold.w[q] > 0) { o2.b[at] = it.hold.b[q]; o2.w[at++] = it.hold.w[q] / sum * rest; }
		float tot = 0; for (int q = 0; q < 4; ++q) tot += o2.w[q]; for (int q = 0; q < 4; ++q) { v.b[q] = o2.b[q]; v.w[q] = o2.w[q] / std::max(1e-6f, tot); } return;
	}
	if (any || !sway || it.hold.b[0] != uint8_t(BodyBone::Head) || it.hold.w[0] < .999f) return; // mit Ketten bleibt der Rest am Kopf: die Ketten weichen den Schultern aus
	const BodyFit& f = h.f; const float zn = f.nape.z, zk = f.bone(BodyBone::Neck).p.z, a2 = smooth(zn - .005f * k, zn - .080f * k, p.z), b2 = smooth(zk - .01f * k, zk - .17f * k, p.z); if (a2 <= 0) return; // ohne Ketten haengt langes Haar unter dem Nacken an Hals und Ruecken: der Kopf dreht, ohne es durch die Schultern zu ziehen
	v.b[0] = uint8_t(BodyBone::Head); v.w[0] = 1 - a2; v.b[1] = uint8_t(BodyBone::Neck); v.w[1] = a2 * (1 - b2); v.b[2] = uint8_t(BodyBone::Spine3); v.w[2] = a2 * b2; v.b[3] = 0; v.w[3] = 0;
}
void Coat::emit(const Item& it, SkinLod& L, int level) const {
	int rp = -1; { float best = .16f * k * 3; for (size_t r = 0; r < rope.size(); ++r) { const Rope& o = rope[r]; if (o.group != it.b.group || o.first < 0) continue; float sum = 0; for (float u : {.5f, .75f, 1.f}) { V3 q, x; it.way.at(u, q, x); float near = 1e9f; for (size_t i = 0; i + 1 < o.p.size(); ++i) { const V3 a = o.p[i], d = o.p[i + 1] - a; near = std::min(near, dist(q, a + d * clampf(dot(q - a, d) / std::max(1e-9f, dot(d, d)), 0, 1))); } sum += near; } if (sum < best) { best = sum; rp = int(r); } } } // eine Straehne haengt als Ganzes an einer Kette
	const Band& b = it.b; const Path& w = it.way; const bool tube = it.kind == 1; const float length = w.length(), wide = b.w * k * (tube || b.keep >= 1 ? 1.f : level == 1 ? 1.3f : level == 2 ? 1.9f : 1.f);
	const int seg = std::max(tube ? 3 : 2, level == 0 ? b.seg : level == 1 ? (b.seg * 5 + 4) / 8 : (b.seg + 2) / 3), cr = tube ? std::max(3, level == 0 ? b.cross : level == 1 ? (b.cross * 2 + 1) / 3 : b.cross / 2) : level == 2 ? 1 : std::max(1, b.cross);
	const float code = float(std::clamp(int(wide / .003f + .5f) - 1, 0, 15) + 16 * std::clamp(int(length / .06f + .5f) - 1, 0, 15)); const uint32_t base = uint32_t(L.v.size());
	for (int j = 0; j <= seg; ++j) {
		const float u = float(j) / float(seg); V3 q, hn, qa, qb, x; w.at(u, q, hn); w.at(u - .03f, qa, x); w.at(u + .03f, qb, x); const V3 T = norm(qb - qa, {0, 0, -1}); V3 B = norm(cross(hn, T), {0, 1, 0}), M = cross(T, B);
		const float turn = b.roll + b.twist * u; if (turn != 0) { const float cs = std::cos(turn), sn = std::sin(turn); const V3 B2 = B * cs + M * sn; M = M * cs - B * sn; B = B2; }
		const float shape = (u < b.full ? mix(b.root, 1.f, smooth(0, b.full, u)) : 1.f) * (u > b.thin ? mix(1.f, b.tip, smooth(b.thin, 1, u)) : 1.f), ao = b.shade * mix(.80f, 1.f, smooth(0, std::min(.022f * k, .45f * length), u * length));
		const Col c{sat(T.x * .5f + .5f), sat(T.y * .5f + .5f), sat(T.z * .5f + .5f), sat(ao)};
		for (int e = 0; e <= cr; ++e) {
			SkinVertex v; const float y = float(e) / float(cr);
			if (tube) { const float a = kTau * y, rad = wide * .5f * shape * (1 + b.lump * std::sin(kPi * u)), cs = std::cos(a), sn = std::sin(a); v.p = q + B * (cs * rad) + M * (sn * rad * b.depth); v.n = norm(mix(norm(B * (cs * b.depth) + M * sn, M), hn, b.blend), M); }
			else { const float sd = 2 * y - 1, half = wide * .5f * shape; v.p = q + B * (sd * half) + M * (b.bulge * 2 * half * (1 - sd * sd)); v.n = norm(mix(norm(M + B * (sd * (3 * b.bulge + .25f))), hn, b.blend), M); }
			v.u = float(it.id) + .02f + .96f * y; v.v = code + .98f * u; v.c = c; weights(v.p, it, v, rp); L.v.push_back(v);
		}
	}
	const uint32_t row = uint32_t(cr + 1);
	for (int j = 0; j < seg; ++j) for (int e = 0; e < cr; ++e) { const uint32_t a = base + uint32_t(j) * row + uint32_t(e), d = a + row; if (tube) L.i.insert(L.i.end(), {a, a + 1, d, a + 1, d + 1, d}); else L.i.insert(L.i.end(), {a, d, a + 1, a + 1, d, d + 1}); }
	if (tube && b.closed) for (int side = 0; side < 2; ++side) { // Deckel
		V3 q, hn, qa, x; w.at(side ? 1.f : 0.f, q, hn); w.at(side ? .97f : .03f, qa, x); SkinVertex v; v.p = q; v.n = norm(q - qa, {0, 0, 1}); v.u = float(it.id) + .5f; v.v = code + (side ? .98f : 0.f); v.c = L.v[base + uint32_t(side ? seg : 0) * row].c; weights(v.p, it, v, rp);
		const uint32_t mid = uint32_t(L.v.size()), ring = base + uint32_t(side ? seg : 0) * row; L.v.push_back(v); for (int e = 0; e < cr; ++e) { if (side) L.i.insert(L.i.end(), {mid, ring + uint32_t(e), ring + uint32_t(e) + 1}); else L.i.insert(L.i.end(), {mid, ring + uint32_t(e) + 1, ring + uint32_t(e)}); } }
}
void Coat::shell(SkinLod& L) const { // die Kopfhaut selbst, einen Millimeter angehoben, als dunkles Haar am Ansatz: uv.y traegt die Maske (Haaransatz franst aus)
	const BodySkin& s = bodySkin(); const BodyFit& f = h.f; std::vector<int32_t> at(f.p.size(), -1); SkinPart part; part.mat = Mat::Hair; part.look = 1; part.first = uint32_t(L.i.size());
	for (size_t t = 0; t + 2 < s.tri.size(); t += 3) {
		const uint32_t id[3] = {s.tri[t], s.tri[t + 1], s.tri[t + 2]}; if (s.zone[id[0]] != Zone::Kopf || std::max({s.scalp[id[0]], s.scalp[id[1]], s.scalp[id[2]]}) < .3f) continue;
		for (uint32_t e : id) { if (at[e] < 0) { at[e] = int32_t(L.v.size()); SkinVertex v; v.n = f.n[e]; v.p = f.p[e] + v.n * (.0011f * k); const V3 T = norm(across(capFlow, v.n), {0, 0, -1}); v.c = {sat(T.x * .5f + .5f), sat(T.y * .5f + .5f), sat(T.z * .5f + .5f), .78f}; v.u = float(count) + .5f; v.v = .98f * sat(s.scalp[e] * (capKeep ? capKeep(f.p[e]) : 1.f)); for (size_t q = 0; q < 4; ++q) { v.b[q] = s.bone[e][q]; v.w[q] = s.weight[e][q]; } L.v.push_back(v); } L.i.push_back(uint32_t(at[e])); }
	}
	{ std::vector<uint64_t> e; for (size_t t = part.first; t + 2 < L.i.size(); t += 3) for (int q = 0; q < 3; ++q) { const uint32_t a = L.i[t + size_t(q)], b = L.i[t + size_t((q + 1) % 3)]; e.push_back(uint64_t(std::min(a, b)) << 32 | std::max(a, b)); } // offener Rand: dort laeuft die Kappe aus, statt mit den Dreiecken aufzuhoeren
		std::sort(e.begin(), e.end()); for (size_t x = 0; x < e.size();) { size_t y = x; while (y < e.size() && e[y] == e[x]) ++y; if (y - x == 1) { L.v[size_t(e[x] >> 32)].v = 0; L.v[size_t(e[x] & 0xffffffffu)].v = 0; } x = y; } }
	part.count = uint32_t(L.i.size()) - part.first; if (part.count) L.parts.push_back(part);
}
void Coat::blocks() { // Kugeln und Kapseln, an denen bewegtes Haar abgleitet
	const BodyFit& f = h.f; m.block.clear();
	{ HairDome& o = m.dome; o.mid = h.c; o.k = k; o.r.resize(size_t(HairDome::NA) * HairDome::NE); for (int j = 0; j < HairDome::NE; ++j) for (int i = 0; i < HairDome::NA; ++i) { const V3 d = polar((float(i) + .5f) / HairDome::NA * kTau - kPi, (float(j) + .5f) / HairDome::NE * kPi - kPi / 2); o.r[size_t(j) * HairDome::NA + size_t(i)] = std::min(h.at(h.over, d), .136f * k / std::max(.05f, -d.z)); } } // auf Kinnhoehe abgeschnitten: darunter uebernimmt der Hals
	m.block.push_back({int(BodyBone::Neck), f.bone(BodyBone::Neck).p, f.bone(BodyBone::Head).p, .052f * k});
	const V3 s3 = f.bone(BodyBone::Spine3).p, nk = f.bone(BodyBone::Neck).p; for (int s = 0; s < 2; ++s) { const V3 sh = f.bone(onSide(BodyBone::UpperArmL, s)).p; m.block.push_back({int(BodyBone::Spine3), mix(nk, sh, .25f) + V3{0, 0, -.02f} * k, sh + V3{0, 0, -.01f} * k, .058f * k}); }
	m.block.push_back({int(BodyBone::Spine3), mix(s3, nk, .15f) + V3{.03f, 0, 0} * k, mix(s3, nk, .80f) + V3{.02f, 0, 0} * k, .115f * k});
	m.block.push_back({int(BodyBone::Spine2), f.bone(BodyBone::Spine2).p + V3{.03f, 0, 0} * k, s3 + V3{.03f, 0, 0} * k, .105f * k});
}
void Coat::finish() {
	m.lod.clear(); m.chain.clear(); auto key = [](const Item& i) { return int(i.b.mat) * 16 + int(i.b.look); };
	for (size_t r = 0; r < rope.size(); ++r) { Rope& o = rope[r]; const int n = int(o.p.size()) - 1; if (n < 1 || m.bones.size() + size_t(n) > 250) { o.first = -1; continue; } // Ketten: je Glied ein Knochen am Gelenk, haengt am Vorgaenger
		HairChain ch; ch.bone = o.bone; ch.first = o.first = int(m.bones.size()); ch.count = n; ch.next = o.next; ch.tip = o.p.back(); ch.stiff = o.stiff; ch.air = o.air; ch.mass = o.mass; ch.r = o.r;
		for (int i = 0; i < n; ++i) { SkinBone b; b.name = "haar" + std::to_string(r) + "_" + std::to_string(i); b.parent = i ? ch.first + i - 1 : o.bone; b.rest = Xf{o.p[size_t(i)], Quat{}}; m.bones.push_back(b); } m.chain.push_back(ch); }
	for (HairChain& ch : m.chain) if (ch.next >= 0) { int at = -1, live = 0; for (size_t r = 0; r < rope.size(); ++r) { if (rope[r].first < 0) continue; if (int(r) == ch.next) at = live; ++live; } ch.next = at; }
	for (int level = 0; level < 3; ++level) {
		SkinLod L; L.upTo = level == 0 ? 9.f : level == 1 ? 32.f : 1e9f; std::vector<const Item*> order;
		for (const Item& i : item) { const bool fine = i.b.look == 3; if (level == 0 || i.b.keep >= float(level) || (!fine && i.rank < (level == 1 ? .62f : .34f))) order.push_back(&i); }
		std::stable_sort(order.begin(), order.end(), [&](const Item* a, const Item* b) { return key(*a) < key(*b); }); if (cap) shell(L);
		for (const Item* i : order) { if (L.parts.empty() || L.parts.back().mat != i->b.mat || L.parts.back().look != i->b.look) { SkinPart p; p.mat = i->b.mat; p.look = i->b.look; p.first = uint32_t(L.i.size()); L.parts.push_back(p); } emit(*i, L, level); L.parts.back().count = uint32_t(L.i.size()) - L.parts.back().first; }
		m.lod.push_back(std::move(L));
	}
	blocks(); m.bound();
}
} // namespace aether::hair
