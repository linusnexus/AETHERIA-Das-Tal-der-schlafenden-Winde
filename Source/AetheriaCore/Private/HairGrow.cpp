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
	const BodySkin& s = bodySkin(); const std::vector<V3>& D = compass(); const size_t n = size_t(NA) * NE; skin.assign(n, 0); face.assign(n, -1); std::vector<float> first(n, 9); const float low = f.chin.z - .035f * k;
	for (size_t t = 0; t + 2 < s.tri.size(); t += 3) {
		V3 q[3]; float a[3], e[3]; bool ok = true; for (size_t i = 0; i < 3 && ok; ++i) { q[i] = f.p[s.tri[t + i]]; if (q[i].z < low) ok = false; q[i] = q[i] - c; if (len2(q[i]) > sqr(.27f * k)) ok = false; } if (!ok) continue;
		for (int i = 0; i < 3; ++i) { a[i] = std::atan2(q[i].y, q[i].x); e[i] = std::asin(clampf(q[i].z / std::max(1e-6f, len(q[i])), -1, 1)); if (i) a[i] = a[0] + wrapPi(a[i] - a[0]); }
		const float a0 = std::min({a[0], a[1], a[2]}), a1 = std::max({a[0], a[1], a[2]}), e0 = std::min({e[0], e[1], e[2]}), e1 = std::max({e[0], e[1], e[2]}); const bool pole = a1 - a0 > 2.4f || e1 > 1.45f;
		const float mm = 1.2f / std::max(.08f, std::cos(std::max(std::fabs(e0), std::fabs(e1)))); int i0 = int(std::floor((a0 + kPi) / kTau * NA - mm)), i1 = int(std::ceil((a1 + kPi) / kTau * NA + mm)); if (pole || i1 - i0 >= NA) { i0 = 0; i1 = NA - 1; }
		const int j0 = std::max(0, int((e0 + kPi / 2) / kPi * NE - 1.5f)), j1 = pole && e1 > 0 ? NE - 1 : std::min(NE - 1, int((e1 + kPi / 2) / kPi * NE + 1.5f));
		for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) { const size_t w = cell(i, j); float r, u, v; if (!ray(D[w], q[0], q[1], q[2], r, u, v)) continue; if (r > skin[w]) { skin[w] = r; face[w] = int32_t(t); } if (r > .045f * k) first[w] = std::min(first[w], r); }
	}
	for (int pass = 0; pass < 60; ++pass) { bool left = false; const std::vector<float> o = skin; for (int j = 0; j < NE; ++j) for (int i = 0; i < NA; ++i) { const size_t w = cell(i, j); if (o[w] > 0) continue; float t = 0; int m = 0; for (const int* x : {(const int[2]){1, 0}, (const int[2]){-1, 0}, (const int[2]){0, 1}, (const int[2]){0, -1}}) { if (j + x[1] < 0 || j + x[1] >= NE) continue; const float r = o[cell(i + x[0], j + x[1])]; if (r > 0) { t += r; ++m; } } if (m) skin[w] = t / float(m); else left = true; } if (!left) break; }
	// Ohren: der erste Durchstoss ist der Schaedel darunter
	const V3 E = f.ear[1] - c; earA = std::atan2(std::fabs(E.y), E.x); skull = skin; std::vector<uint8_t> ear(n, 0);
	for (size_t w = 0; w < n; ++w) { const float r = first[w] < 8 ? first[w] : skin[w]; const V3 P = D[w] * r; if (std::fabs(P.y) < .035f * k || P.x < E.x - .050f * k || P.x > E.x + .034f * k || P.z < E.z - .046f * k || P.z > E.z + .080f * k) continue; ear[w] = 1; skull[w] = r; }
	for (int q = 0; q < 6; ++q) blur(skull, &ear); blur(skull); over = skull; for (size_t w = 0; w < n; ++w) over[w] = std::min(skin[w], skull[w] + .012f * k); for (int q = 0; q < 3; ++q) blur(over); for (size_t w = 0; w < n; ++w) over[w] = std::max(over[w], skull[w]);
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
void Head::hairline() { // Stuetzpunkte von der Stirnmitte bis in den Nacken: Richtung, Hoehe
	const float A = earA, b = f.brow.z, e = f.ear[1].z, q = f.nape.z; const float P[][2] = {{0, b + .0545f * k}, {.16f, b + .0565f * k}, {.42f, b + .0590f * k}, {.72f, b + .0600f * k}, {.93f, b + .0470f * k}, {A - .56f, b + .0220f * k}, {A - .44f, b + .0040f * k}, {A - .33f, e - .0040f * k}, {A - .23f, e - .0060f * k}, {A - .17f, e + .0200f * k}, {A - .08f, e + .0360f * k}, {A + .10f, e + .0370f * k}, {A + .26f, e + .0220f * k}, {A + .38f, e - .0060f * k}, {A + .56f, mix(e, q, .62f)}, {A + .86f, q + .0060f * k}, {2.86f, q + .0020f * k}, {kPi + .001f, q - .0020f * k}};
	line.resize(NA); const std::vector<V3>& D = compass(); for (int i = 0; i < NA; ++i) {
		const float a = std::fabs((float(i) + .5f) / NA * kTau - kPi); size_t s = 0; while (s + 2 < std::size(P) && a > P[s + 1][0]) ++s; const float z = mix(P[s][1], P[s + 1][1], smooth(0, 1, (a - P[s][0]) / std::max(1e-3f, P[s + 1][0] - P[s][0])));
		float hi = c.z + D[cell(i, NE - 1)].z * skull[cell(i, NE - 1)]; line[size_t(i)] = -kPi / 2; for (int j = NE - 2; j >= 0; --j) { const float lo = c.z + D[cell(i, j)].z * skull[cell(i, j)]; if (lo <= z) { line[size_t(i)] = (float(j) + .5f + sat((z - lo) / std::max(1e-5f, hi - lo))) / NE * kPi - kPi / 2; break; } hi = lo; }
	}
}
float Head::edge(V3 d) const {
	const float a = (std::atan2(d.y, d.x) + kPi) / kTau * NA - .5f, e = std::asin(clampf(d.z, -1, 1)); const int i = int(std::floor(a)); auto L = [&](int j) { return line[size_t((j % NA + NA) % NA)]; }; const float x = a - float(i), l = mix(L(i), L(i + 1), x), g = (mix(L(i + 1), L(i + 2), x) - mix(L(i - 1), L(i), x)) * NA / kTau / 2;
	return (e - l) * at(skull, d) / std::sqrt(1 + sqr(g / std::max(.25f, std::cos(e))));
}

// ------------------------------------------------------------------ Wege
void Path::at(float u, V3& q, V3& m) const { const float x = sat(u) * float(p.size() - 1); const size_t i = std::min(size_t(x), p.size() - 2); const float t = x - float(i); const V3 a = p[i ? i - 1 : 0], b = p[i], e = p[i + 1], g = p[std::min(i + 2, p.size() - 1)]; q = p.size() > 3 ? catmull(a, b, e, g, t) : mix(b, e, t); m = norm(mix(n[i], n[i + 1], t), n[i]); }
Path Path::cut(float a, float b) const { Path o; const int N = std::max(4, int(float(p.size()) * (b - a))); for (int i = 0; i <= N; ++i) { V3 q, m; at(mix(a, b, float(i) / float(N)), q, m); o.p.push_back(q); o.n.push_back(m); } return o; }
void Path::smooth(int times) { for (int t = 0; t < times; ++t) { const std::vector<V3> a = p, b = n; for (size_t i = 1; i + 1 < p.size(); ++i) { p[i] = (a[i - 1] + a[i] * 2 + a[i + 1]) * .25f; n[i] = norm(b[i - 1] + b[i] * 2 + b[i + 1], b[i]); } } }

Path grow(const Head& h, V3 d, const Way& w, const Flow& f, const V3* from) {
	Path o; const float k = h.k, L = w.len * k; const int N = std::clamp(int(L / (.006f * k)), 6, 120); const float ds = L / float(N), neck = h.f.bone(BodyBone::Neck).p.z; V3 n, p; if (from) { p = *from; h.clear(p, n, false); } else { n = h.normal(d); p = h.point(d) - n * (.0016f * k); }
	V3 t = norm(norm(across(f(p, n, 0), n), {-1, 0, 0}) + n * w.rise), m = n; o.p.push_back(p); o.n.push_back(m);
	for (int i = 1; i <= N; ++i) {
		const float s = float(i) * ds, u = s / L, lay = w.lift * k * mix(1.f, w.ends, u) + w.cloth * k * smooth(neck + .03f * k, neck - .05f * k, p.z); V3 a; float up = h.clear(p, a, w.ears); const float near = 1 - smooth(lay * 1.3f + .003f * k, lay * 1.3f + .032f * k, up);
		V3 want = f(p, a, s / k); want = norm(want - a * (dot(want, a) * near), t); t = norm(t + (want - t) * (1 - std::exp(-ds / k * w.grip)), t); t.z -= w.fall * ds / k * (1 - .6f * near); t = norm(t, {0, 0, -1});
		V3 q = p + t * ds; const float need = from ? lay : lay * smooth(0, .030f, s / k); up = h.clear(q, a, w.ears); if (up < need) q += a * (need - up); else if (near > 0) q = q - a * ((up - need) * w.hug * near); t = norm(q - p, t); m = norm(mix(m, a, .3f), m); p = q; o.p.push_back(p); o.n.push_back(m);
	}
	if (w.wave > 0 || w.curl > 0) { const Path b = o; for (size_t i = 0; i < b.p.size(); ++i) { const float s = float(i) * ds / k, g = smooth(.004f, .045f, s); const V3 T = norm(b.p[std::min(i + 1, b.p.size() - 1)] - b.p[i ? i - 1 : 0]), B = norm(cross(b.n[i], T), {0, 1, 0}), M = cross(T, B); const float x = kTau * s / w.wlen + w.phase, y = kTau * s / w.clen + w.phase;
		if (w.wave > 0) o.p[i] += (B * std::sin(x) + M * (.5f * (1 + std::sin(x * .83f + 1.3f)))) * (w.wave * k * g); if (w.curl > 0) { const V3 e = M * std::cos(y) + B * std::sin(y); o.p[i] += e * (w.curl * k * g); o.n[i] = norm(mix(b.n[i], e, .9f * g), b.n[i]); } } }
	return o;
}
Path arc(const std::vector<V3>& q, const Head* h, int per) { Path o; const int n = int(q.size()); auto P = [&](int i) { return i < 0 ? q[0] * 2 - q[1] : i >= n ? q[size_t(n - 1)] * 2 - q[size_t(n - 2)] : q[size_t(i)]; }; for (int i = 0; i + 1 < n; ++i) for (int e = 0; e < per + (i + 2 == n); ++e) o.p.push_back(catmull(P(i - 1), P(i), P(i + 1), P(i + 2), float(e) / float(per))); for (const V3& p : o.p) { V3 m{0, 0, 1}; if (h) h->clear(p, m, true); o.n.push_back(m); } return o; }

// ------------------------------------------------------------------ Straehnen, Zoepfe, Baender
void Coat::band(Path w, Band b) { if (w.p.size() < 2) return; Item i; i.way = std::move(w); i.b = b; i.id = count++; i.rank = rng.f(); i.hold = hold; item.push_back(std::move(i)); }
void Coat::tube(Path w, Band b) { if (w.p.size() < 2) return; Item i; i.way = std::move(w); i.b = b; i.id = count++; i.kind = 1; i.rank = rng.f(); i.hold = hold; item.push_back(std::move(i)); }
void Coat::lock(const Path& w, Band b, float split) {
	band(w, b); for (int e = -1; e <= 1; e += 2) { if (rng.f() > split) continue; Path s = w; const float a = float(e) * b.w * k * .34f, z = float(e) * b.w * k * r(.55f, 1.05f), y = pm(.0045f) * k; const size_t n = s.p.size(); for (size_t i = 0; i < n; ++i) { const float u = float(i) / float(n - 1); const V3 T = norm(w.p[std::min(i + 1, n - 1)] - w.p[i ? i - 1 : 0]), B = norm(cross(w.n[i], T), {0, 1, 0}); s.p[i] += B * mix(a, z, smooth(.1f, 1, u)) + w.n[i] * (y * smooth(.2f, 1, u) - .0008f * k); }
		Band c = b; c.w *= r(.30f, .52f); c.tip = .05f; c.thin = r(.3f, .55f); c.seg = std::max(4, b.seg - 1); c.keep = 0; band(s.cut(r(0, .12f), r(.84f, 1)), c); }
}
void Coat::fluff(const Path& w, int group, float out) { Path s = w; const size_t n = s.p.size(); const float a = pm(1), b = pm(1); for (size_t i = 0; i < n; ++i) { const float u = float(i) / float(n - 1); const V3 T = norm(w.p[std::min(i + 1, n - 1)] - w.p[i ? i - 1 : 0]), B = norm(cross(w.n[i], T), {0, 1, 0}); s.p[i] += (w.n[i] * (.4f + .6f * std::fabs(a)) + B * b) * (out * k * smooth(0, 1, u) * (.6f + .4f * std::sin(u * 5 + a * 3))); } Band c; c.w = r(.0010f, .0017f); c.bulge = 0; c.root = .7f; c.tip = .3f; c.thin = .3f; c.seg = 7; c.cross = 1; c.look = 3; c.group = group; band(s, c); }
void Coat::braid(const Path& w, float wide, float pitch, int group, float from, float to, float taper) {
	const float L = w.length() * (to - from), W = wide * k, turns = L / (pitch * k); const int N = std::max(8, int(turns * 12)); for (int j = 0; j < 3; ++j) { Path s; for (int i = 0; i <= N; ++i) { const float u = float(i) / float(N), v = mix(from, to, u), g = mix(1.f, taper, u); V3 q, n, a, b, x; w.at(v, q, n); w.at(v - .004f, a, x); w.at(v + .004f, b, x); const V3 T = norm(b - a), B = norm(cross(n, T), {0, 1, 0}), M = cross(T, B); const float y = kTau * (turns * u + float(j) / 3); s.p.push_back(q + B * (W * .25f * g * std::sin(y)) + M * (W * .135f * g * std::sin(2 * y))); s.n.push_back(norm(M + B * (.75f * std::sin(y)))); }
		Band b; b.w = wide * .52f; b.depth = .74f; b.root = .9f; b.full = .02f; b.thin = 0; b.tip = taper; b.look = 6; b.group = group; b.seg = N; b.cross = 7; b.blend = .1f; b.keep = 2; tube(s, b); }
}
void Coat::wheat(const Path& w, float wide, float pitch, int group, float taper) { // Schuppen links und rechts, von aussen zur Mitte
	const float L = w.length(), P = pitch * k, W = wide * k; const int n = std::max(2, int(L / P)); { Path s = w; for (size_t i = 0; i < s.p.size(); ++i) s.p[i] = s.p[i] - s.n[i] * (W * .10f); Band b; b.w = wide * .74f; b.root = .9f; b.tip = taper * .8f; b.thin = 0; b.bulge = .12f; b.seg = std::max(6, n / 2); b.cross = 2; b.group = group; b.shade = .55f; b.keep = 2; band(s, b); }
	for (int i = 0; i < n * 2; ++i) { const float e = i & 1 ? 1.f : -1.f, u0 = (float(i) * .5f) / float(n), g = mix(1.f, taper, u0), du = 1 / float(n); Path s; const float X[4] = {.47f, .37f, .12f, -.08f}, Y[4] = {.02f, .20f, .24f, .10f}; for (int q = 0; q < 4; ++q) { V3 p, m, a, b, x; const float u = std::min(1.f, u0 + (float(q) * .38f - .1f) * du); w.at(u, p, m); w.at(u - .01f, a, x); w.at(u + .01f, b, x); const V3 T = norm(b - a), B = norm(cross(m, T), {0, 1, 0}), M = cross(T, B); s.p.push_back(p + B * (e * W * X[q] * g) + M * (W * Y[q] * g)); s.n.push_back(norm(M + B * (e * (X[q] + .08f) * 1.5f))); }
		Band b; b.w = pitch * .98f * mix(1.f, g, .5f); b.root = .55f; b.tip = .35f; b.full = .4f; b.thin = .6f; b.bulge = .26f; b.seg = 3; b.cross = 2; b.group = group; b.look = 6; b.blend = .15f; band(s, b); }
}
void Coat::tie(V3 p, V3 along, float rad, float high, int group, bool metal) {
	Path w; const V3 u = norm(across(std::fabs(along.x) < .8f ? V3{1, 0, 0} : V3{0, 1, 0}, along)); const int n = metal ? 4 : 9; for (int i = 0; i <= n; ++i) { w.p.push_back(p + along * (high * k * (float(i) / float(n) - .5f))); w.n.push_back(u); } Band b; b.w = rad * 2; b.root = b.tip = 1; b.thin = 1; b.lump = metal ? .10f : .17f; b.look = metal ? 5 : 4; b.mat = metal ? Mat::Brass : Mat::Cloth; b.group = group; b.seg = n; b.cross = 10; b.blend = 0; b.keep = 2; b.closed = true; tube(w, b);
}
void Coat::tuft(V3 p, V3 along, V3 out, float len, float wide, int n, int group) {
	const V3 s = norm(cross(along, out), {0, 1, 0}); for (int i = 0; i < n; ++i) { const float a = kTau * (float(i) + r(-.3f, .3f)) / float(n), q = std::sqrt(rng.f()) * .5f + .5f; const V3 o = out * std::cos(a) + s * std::sin(a); const float l = len * r(.72f, 1.05f) * k, wd = wide * k * q; Path w; for (int e = 0; e <= 6; ++e) { const float u = float(e) / 6; w.p.push_back(p + along * (l * u) + o * (wd * (.32f + .75f * std::sin(std::min(1.f, u * 1.35f) * kPi * .62f) - .55f * u * u))); w.n.push_back(o); } Band b; b.w = wide * 1.05f; b.root = .5f; b.tip = .08f; b.thin = .42f; b.bulge = .24f; b.seg = 6; b.group = group; b.keep = i % 2 ? 0.f : 2.f; band(w, b); }
}
int Coat::chain(const Path& w, float from, float to, int cnt, int group, float stiff, float air, float mass, int bone) { Rope o; o.bone = bone; o.group = group; o.stiff = stiff; o.air = air; o.mass = mass; for (int i = 0; i <= cnt; ++i) { V3 q, n; w.at(mix(from, to, float(i) / float(cnt)), q, n); o.p.push_back(q); } rope.push_back(o); return int(rope.size()) - 1; }
std::vector<V3> Coat::scalp(float gap, float margin, uint32_t seed) {
	std::vector<V3> o; const float R = .092f; const int N = int(4 * kPi * R * R / (gap * gap)); Rng g(seed); for (int i = 0; i < N; ++i) { const float z = 1 - 2 * (float(i) + .5f) / float(N), q = std::sqrt(std::max(0.f, 1 - z * z)), a = float(i) * 2.39996323f; V3 d{q * std::cos(a), q * std::sin(a), z}; const float j = gap / R * .38f; d = norm(d + V3{g.range(-j, j), g.range(-j, j), g.range(-j, j)}); if (h.edge(d) > margin * k) o.push_back(d); } return o;
}
std::vector<V3> Coat::brim(float gap, float a0, float a1, float in, uint32_t seed) {
	std::vector<V3> o; Rng g(seed); float left = 0; V3 last{}; const int N = 720; for (int i = 0; i <= N; ++i) { const float a = mix(a0, a1, float(i) / float(N)); const float x = (wrapPi(a) + kPi) / kTau * Head::NA - .5f; const int q = int(std::floor(x)); auto L = [&](int j) { return h.line[size_t((j % Head::NA + Head::NA) % Head::NA)]; }; const V3 d = polar(a, mix(L(q), L(q + 1), x - float(q)) + (in + g.range(-.0025f, .0035f)) / .092f); if (i) left -= dist(d, last) * .092f; last = d; if (left <= 0) { o.push_back(d); left += gap * g.range(.75f, 1.25f); } } return o;
}
} // namespace aether::hair
