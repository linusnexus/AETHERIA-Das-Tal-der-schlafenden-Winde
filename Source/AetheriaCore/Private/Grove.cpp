// Der schlafende Lichtbaum: Spiegelgesetz, Regeln, Erwachen, Lichtwege und alles, was man dafuer anfasst.
#include "Aether/Grove.h"
#include "Aether/Game.h"
#include "Aether/Story.h"
#include "Arch.h"
#include <cmath>

namespace aether {
using namespace layout;
static const V3 kUp{0, 0, 1};
static const Col kWhiteM = hex(0xeee6da), kWarmM = hex(0xe4d3b8), kGoldM = hex(0xd9a445), kSilverM = hex(0xe2ebf4), kIce = hex(0x9fd8ff), kSun = hex(0xffd68a);
static V3 on(size_t isle, float x, float y, float up = 0) { return {x, y, isleTop(isle, x, y) + up}; }

// ------------------------------------------------------------------ Spiegel
const MirrorDef& mirrorDef(int i) { // Die Sichtlinien zwischen den Spiegeln sind frei, ein Test rechnet sie nach
	static const std::vector<MirrorDef> M = {
		{{395.2f, 128.9f, 341.20f}, -2.35f, {344, 150, 331.05f}, on(9, 438.6f, 16.f, 3.2f), 1, 9, "spiegel.0", "kristall.wach.0"},
		{{344.f, 150.f, 331.05f}, .55f, {330, 6, 342.17f}, on(10, 311.6f, 210.f, 3.2f), 1, 10, "spiegel.1", "kristall.wach.1"},
		{{330.f, 6.f, 342.17f}, -.45f, kBud, on(6, 275.6f, -45.6f, 3.2f), 19, 6, "spiegel.2", "kristall.wach.2"} };
	return M[size_t(std::clamp(i, 0, kMirrors - 1))];
}
static V3 comesFrom(int i) { return i ? mirrorDef(i - 1).c : kLens; }
float mirrorYaw(const Facts& f, int i) { const float v = f.get(mirrorDef(i).key); return v == 0 ? mirrorDef(i).yaw0 : wrapPi(v - 10); }
V3 mirrorDir(int i, float yaw) {
	const MirrorDef& M = mirrorDef(i); float w = 1.5f, e = .07f * 1.5f, best = 9, exact = 0; for (V3 t : {M.goal, M.wake}) { const V3 d = norm(t - M.c); const float a = std::fabs(wrapPi(yaw - yawOf(d))), el = std::asin(clampf(d.z, -1, 1)), k = 1 / (a * a + .01f); w += k; e += k * el; if (a < best) { best = a; exact = el; } }
	e = mix(exact, e / w, smooth(0, .14f, best)); return V3{std::cos(yaw) * std::cos(e), std::sin(yaw) * std::cos(e), std::sin(e)};
}
V3 mirrorNormal(int i, float yaw) { const MirrorDef& M = mirrorDef(i); const V3 in = norm(M.c - comesFrom(i)), out = mirrorDir(i, yaw); return norm(out - in, out); }
V3 lensNormal() { return norm(norm(mirrorDef(0).c - kLens) + V3{0, 0, .9f}); }
std::vector<BeamLeg> beamPath(const Collision& c, const Facts& f, const float yaw[kMirrors], float tol) {
	std::vector<BeamLeg> o; if (int(f.get("garten.linse")) < 2) return o; o.push_back({kLens, mirrorDef(0).c, 0});
	for (int i = 0; i < kMirrors; ++i) {
		const MirrorDef& M = mirrorDef(i); auto near_ = [&](V3 t) { return std::fabs(wrapPi(yaw[i] - yawOf(t - M.c))) < tol; }; if (near_(M.goal)) { o.push_back({M.c, M.goal, i + 1}); continue; } if (near_(M.wake)) { o.push_back({M.c, M.wake, 4 + i}); break; }
		const V3 d = mirrorDir(i, yaw[i]); const RayHit h = c.ray(M.c + d * 1.2f, d, 160); o.push_back({M.c, h.hit ? h.p : M.c + d * 160.f, h.hit ? -2 : -1}); break; }
	return o;
}

// ------------------------------------------------------------------ Zeitplan
float wakeBloom(float t) { return .42f * smooth(kWake.climb0, kWake.climb1, t) + .58f * smooth(kWake.crown0, kWake.crown1, t); }
float wakeOpen(float t) { const float u = sat((t - kWake.petal0) / (kWake.petal1 - kWake.petal0)), e = u * u * (3 - 2 * u); return t >= kWake.petal1 ? 1 + .05f * std::exp(-(t - kWake.petal1) * 1.6f) * std::sin((t - kWake.petal1) * 5.f) : e; } // federt am Ende leicht nach
float groveLamp(V3 p, float open) { return p.z > 326 && p.z < 374 && distXY(p, kLightTree) < 24 ? mix(.10f, 1.f, sat(open - 2)) : 1.f; }

// ------------------------------------------------------------------ Lichtwege
V3 LightWay::at(float d) const { const float x = clampf(d, 0, L); size_t i = 1; while (i + 1 < s.size() && s[i] < x) ++i; const float a = s[i - 1], b = s[i]; return mix(pts[i - 1], pts[i], b > a ? (x - a) / (b - a) : 0.f); }
const std::vector<LightWay>& lightWays() {
	static const std::vector<LightWay> W = [] {
		std::vector<LightWay> o; auto way = [&](const char* name, std::vector<V3> c) { LightWay w; w.name = name; const int n = int(c.size()); for (int i = 0; i + 1 < n; ++i) for (int k = 0; k < 14; ++k) w.pts.push_back(catmull(c[size_t(std::max(0, i - 1))], c[size_t(i)], c[size_t(i + 1)], c[size_t(std::min(n - 1, i + 2))], float(k) / 14)); w.pts.push_back(c.back()); w.s.push_back(0); for (size_t i = 1; i < w.pts.size(); ++i) w.s.push_back(w.s.back() + dist(w.pts[i], w.pts[i - 1])); w.L = w.s.back(); o.push_back(std::move(w)); };
		way("Wiese zum Spiegelfels", {on(1, 349.5f, 52, .05f), {344.5f, 42, 335.2f}, {341, 31, 338.1f}, {337, 22.5f, 340.4f}, on(19, 333.f, 14.4f, .07f)});
		way("Tempelhügel zur Morgeninsel", {on(1, 414.6f, 154.4f, .05f), {424, 163.5f, 342.9f}, {432.5f, 174, 347.4f}, {438, 183, 351.2f}, on(20, 442.4f, 190.6f, .07f)});
		way("Seeufer zur Rastinsel", {on(1, 326, 114.5f, .05f), {313, 125, 331.4f}, {304.5f, 138, 335.8f}, {301, 150, 339.8f}, on(21, 298.4f, 158.4f, .07f)});
		way("Rastinsel zum Abendgarten", {on(21, 292.6f, 168.6f, .05f), {284, 179, 345.3f}, {281, 190.5f, 350.3f}, {285.2f, 202.2f, 353.7f}, on(10, 291.5f, 211.5f, .07f)});
		way("Spiegelfels zur Dämmerinsel", {on(19, 321.6f, 1.2f, .05f), {309, -5.5f, 342.0f}, {294.5f, -14.5f, 344.6f}, {281.5f, -26, 346.9f}, on(6, 272.4f, -36.6f, .07f)}); return o; }(); return W;
}
const std::vector<PetalSpot>& wayPetals() {
	static const std::vector<PetalSpot> P = [] {
		std::vector<PetalSpot> o; Rng r(417); const float far = 122.f; for (const LightWay& w : lightWays()) { int k = 0; for (float s = .25f; s < w.L; s += .56f, ++k) { const V3 a = w.at(s - .4f), b = w.at(s + .4f), d = norm(b - a), side = norm(V3{-d.y, d.x, 0}); const float e = k % 2 ? 1.f : -1.f; const V3 c = w.at(s) + side * (e * r.range(.26f, .74f)) + d * r.range(-.14f, .14f) + kUp * (.02f * float(k % 3)); const Quat q = lookQuat(d) * qYaw(e * r.range(.15f, 1.15f) + (r.f() < .22f ? kPi : 0.f)) * qPitch(r.range(-.03f, .09f)) * qRoll(-e * r.range(.02f, .13f)); o.push_back({{c, q}, r.range(.74f, 1.18f), 0}); } }
		for (PetalSpot& p : o) p.t0 = kWake.way0 + (kWake.way1 - kWake.way0 - kPetalFly) * sat((distXY(p.x.p, kLightTree) - 40) / (far - 40)) + r.range(-.1f, .1f); return o; }(); return P;
}
void petalGeo(Kit& k, const Xf& at, float size, uint32_t seed) { // ein Bluetenblatt, flach in der Luft: Spitze nach +X, leicht geschalt
	Mesh& M = k.g[Mat::Crystal]; Rng r(seed * 7 + 3); const float hue = r.f(); const Col honey = hue < .45f ? hex(0xffb84e) : hue < .75f ? hex(0xff9c86) : hex(0x7fdcc4), cream = hue < .45f ? hex(0xffeec8) : hue < .75f ? hex(0xffe2dc) : hex(0xe6fbf0), rim = hue < .45f ? hex(0xffd0b8) : hue < .75f ? hex(0xffb3b8) : hex(0xa4efdc); const float b = r.range(.86f, 1.f); const uint32_t o = uint32_t(M.v.size()); const int N = 6, Q = 4; const Xf X = k.xf * at;
	for (int i = 0; i <= N; ++i) for (int j = 0; j <= Q; ++j) { const float t = float(i) / N, v = float(j) / Q * 2 - 1, w = .60f * std::pow(std::max(0.f, std::sin(kPi * std::min(1.f, .10f + .90f * std::pow(t, .72f)))), .62f) * (1 - .10f * t); const float x = (t - .5f) * 1.62f, notch = i == N ? .07f * (1 - std::fabs(v)) : 0.f; const V3 p{(x - notch) * size, v * w * size, (.055f * v * v + .07f * sqr(t - .35f)) * size}; const V3 n = norm(V3{-.10f * (t - .35f), -.16f * v, 1}); Col c = t < .4f ? mix(honey, cream, smooth(0, .4f, t)) : mix(cream, rim, smooth(.55f, 1.f, t) * .7f + .3f * v * v * smooth(.3f, .8f, t)); const float vein = 1 - .16f * std::fabs(std::sin(v * 7.f + t * 2)); c = c * (b * vein); c.a = mix(.85f, .55f, t); M.add({X.at(p), X.dir(n), t + 4, v, c}); /* u ab 4: Blatt statt Kristall */ }
	for (uint32_t i = 0; i < uint32_t(N); ++i) for (uint32_t j = 0; j < uint32_t(Q); ++j) { const uint32_t a = o + i * uint32_t(Q + 1) + j; M.quad(a, a + uint32_t(Q) + 1, a + uint32_t(Q) + 2, a + 1); M.quad(a, a + 1, a + uint32_t(Q) + 2, a + uint32_t(Q) + 1); } // von unten sieht man sie auch
}

// ------------------------------------------------------------------ Die Bluete: geschlossen eine Knospe, offen eine Glocke, die nach oben laeutet
void blossomGeo(Kit& k, float open) {
	const float O = clampf(open, 0, 1.06f); Mesh& M = k.g[Mat::Crystal]; const Col heart = hex(0xffac42), cream = hex(0xfff2de), tip = hex(0xd2fbee), rose = hex(0xffc9c4);
	auto petals = [&](int n, float scale, float turn, float lag, float lift) { const int N = 14, Q = 8; const float u = sat((O - lag) / std::max(.05f, 1 - lag)) * (O > 1 ? O : 1.f); for (int l = 0; l < n; ++l) { const uint32_t o = uint32_t(M.v.size()); const float a0 = turn + kTau * float(l) / float(n); std::vector<V3> P(size_t((N + 1) * (Q + 1)));
		for (int i = 0; i <= N; ++i) for (int j = 0; j <= Q; ++j) { const float t = float(i) / N, v = float(j) / Q * 2 - 1; // Laengsschnitt der Knospe und der offenen Glocke, dazwischen gemischt
			const float rc = .30f + 1.34f * std::pow(std::max(0.f, std::sin(kPi * std::min(1.f, .06f + .94f * std::pow(t, .82f)))), .85f) * (1 - .15f * t), zc = 5.4f * t, ro = .34f + 1.75f * smooth(0, .42f, t) + 2.55f * std::pow(t, 2.6f), zo = 4.7f * (1 - std::pow(1 - t, 1.55f)) - .85f * smooth(.80f, 1.f, t); const float r = mix(rc, ro, u), z = mix(zc, zo, u);
			const float shape = std::pow(std::max(0.f, std::sin(kPi * std::min(1.f, .20f + .80f * std::pow(t, 1.15f)))), .55f), wide = (kPi / float(n)) * mix(1.42f, 1.16f, u) * mix(shape, std::min(1.f, shape * 1.12f), u); const float a = a0 + v * wide + .22f * (1 - u) * t /* die Knospe ist gedreht */, bow = (1 - v * v) * mix(.10f, .16f, u) + .05f * u * std::sin(v * 5 + float(l)) * t; const float R = (r + bow) * scale; P[size_t(i * (Q + 1) + j)] = {std::cos(a) * R, std::sin(a) * R, z * scale + lift}; }
		for (int i = 0; i <= N; ++i) for (int j = 0; j <= Q; ++j) { auto at = [&](int x, int y) { return P[size_t(std::clamp(x, 0, N) * (Q + 1) + std::clamp(y, 0, Q))]; }; const V3 nn = norm(cross(at(i, j + 1) - at(i, j - 1), at(i + 1, j) - at(i - 1, j)), kUp); const float t = float(i) / N, v = float(j) / Q * 2 - 1; Col c = mix(mix(heart, cream, smooth(.0f, .38f, t)), l % 2 ? tip : rose, smooth(.55f, 1.f, t) * .75f); c = c * (1 - .14f * std::fabs(std::sin(v * 9.f)) * (1 - t * .5f)); c.a = mix(.42f, 1.f, u) * mix(1.f, .80f, smooth(.4f, 1, t)); M.add({k.xf.at(at(i, j)), k.xf.dir(nn), t + 4, v, c}); }
		for (uint32_t i = 0; i < uint32_t(N); ++i) for (uint32_t j = 0; j < uint32_t(Q); ++j) { const uint32_t a = o + i * uint32_t(Q + 1) + j; M.quad(a, a + 1, a + uint32_t(Q) + 2, a + uint32_t(Q) + 1); M.quad(a, a + uint32_t(Q) + 1, a + uint32_t(Q) + 2, a + 1); } } };
	petals(7, 1.28f, 0, 0, 0); petals(5, .98f, .4f, .22f, .30f); const bool c0 = k.collide; k.collide = false;
	k.lathe(Mat::Bark, {0, 0, -.55f}, {{0, 0}, {.42f, 0}, {.60f, .35f}, {.52f, .78f}, {.30f, .95f}, {0, 1.0f}}, 16, hex(0xb7c79a)); for (int i = 0; i < 7; ++i) { const float a = kTau * (float(i) + .5f) / 7, d = mix(.62f, 1.25f, sat(O)); std::vector<V3> p; for (int j = 0; j <= 5; ++j) { const float t = float(j) / 5; p.push_back({std::cos(a) * (.42f + d * t), std::sin(a) * (.42f + d * t), -.15f + mix(1.5f, .55f, sat(O)) * t - .5f * t * t * sat(O)}); } k.path(Mat::Bark, p, .13f, 6, hex(0x9db488), .02f); } // Kelch
	{ Col g = hex(0xffe0a0); const float s = mix(.42f, 1.f, sat(O)); k.path(Mat::Crystal, {{0, 0, .3f}, {0, 0, 1.3f * s}, {0, 0, 2.3f * s}}, .11f, 8, Col{g.r, g.g, g.b, .9f}, .07f); k.sphere(Mat::Glow, {0, 0, 2.55f * s}, V3{.34f, .34f, .46f} * mix(.6f, 1.f, sat(O)), 14, g); // Stempel: der Kloeppel der Glocke
		for (int i = 0; i < 12; ++i) { const float a = kTau * float(i) / 12, r1 = mix(.35f, 1.15f, sat(O)); std::vector<V3> p; for (int j = 0; j <= 5; ++j) { const float t = float(j) / 5; p.push_back({std::cos(a + .3f * t) * r1 * std::pow(t, 1.6f), std::sin(a + .3f * t) * r1 * std::pow(t, 1.6f), .3f + (2.0f + .25f * float(i % 3)) * s * t}); } k.path(Mat::Crystal, p, .024f, 5, Col{1.f, .86f, .6f, .8f}, .016f); k.sphere(Mat::Glow, p.back(), {.085f, .085f, .12f}, 8, i % 3 ? hex(0xffd27a) : hex(0xa8f0dc)); } }
	k.collide = c0;
}

// ------------------------------------------------------------------ Spiegel und Linse
void mirrorForkGeo(Kit& k) { // Gabel: dreht um Z, Achse der Scheibe entlang Y
	const float R = kMirrorR + .16f; std::vector<V3> p; for (int i = 0; i <= 18; ++i) { const float a = kPi + kPi * float(i) / 18; p.push_back({0, std::cos(a) * R, std::sin(a) * R}); } k.path(Mat::Brass, p, .045f, 8, kGoldM); for (float s : {-1.f, 1.f}) { k.tube(Mat::Brass, {0, s * (R + .05f), 0}, {0, s * (R - .20f), 0}, .038f, .038f, 10, kGoldM); k.sphere(Mat::Brass, {0, s * (R + .06f), 0}, {.075f, .06f, .075f}, 10, kGoldM); std::vector<V3> c; for (int i = 0; i <= 8; ++i) { const float t = float(i) / 8, a = t * 4.2f; c.push_back({0, s * (R + .02f + .16f * std::sin(a) * (1 - .45f * t)), -.10f - .34f * t + .05f * std::cos(a)}); } k.path(Mat::Brass, c, .016f, 6, kGoldM, .008f); }
	k.lathe(Mat::Brass, {0, 0, -R}, {{0, -.16f}, {.10f, -.16f}, {.16f, -.08f}, {.10f, .02f}, {.05f, .06f}, {0, .06f}}, 16, kGoldM);
}
void mirrorDiscGeo(Kit& k) { // Scheibe: Vorderseite nach +X, Strahlenkranz aus Messing, auf der Rueckseite das alte Zeichen
	const Quat q = Quat::between(kUp, {1, 0, 0}); const float R = kMirrorR; k.lathe(Mat::Brass, {}, {{0, -.055f}, {R * .90f, -.050f}, {R, -.02f}, {R, .035f}, {R * .955f, .055f}, {R * .93f, .030f}}, 48, kGoldM, q); k.lathe(Mat::Brass, {}, {{R * .935f, .028f}, {R * .5f, .040f}, {0, .046f}}, 48, kSilverM, q);
	for (int i = 0; i < 24; ++i) { const float a = kTau * float(i) / 24, L = i % 2 ? .07f : .14f, w = i % 2 ? .035f : .05f; const V3 u{0, std::cos(a), std::sin(a)}, s{0, -u.z, u.y}; for (float x : {-1.f, 1.f}) { const V3 A = u * (R - .02f) - s * w + V3{.012f * x, 0, 0}, B = u * (R - .02f) + s * w + V3{.012f * x, 0, 0}, T = u * (R + L); if (x > 0) k.triFace(Mat::Brass, A, B, T, kGoldM); else k.triFace(Mat::Brass, B, A, T, kGoldM); } }
	signOn(k.g[Mat::Brass], k.xf * Xf{{-.056f, 0, 0}, qYaw(kPi)}, {0, 1, 0}, kUp, .50f, .045f, .006f, hex(0xf2cf86));
}
void lensGeo(Kit& k, V3 c, V3 n) { const Quat q = Quat::between(kUp, norm(n)); Mesh& M = k.g[Mat::Crystal]; auto tone = [](float r) { // vom Himmelblau am Rand weich zum Morgenrot in der Mitte
		static const float X[5] = {0, .28f, .55f, .82f, 1}; static const Col C[5] = {hex(0xffd9a0), hex(0xff9a62), hex(0xf6cfa8), hex(0x9fd4ec), hex(0x5fa8d8)}; static const float A[5] = {.95f, .80f, .48f, .28f, .18f}; int i = 0; while (i < 3 && r > X[i + 1]) ++i; const float t = smooth(X[i], X[i + 1], r); Col o = mix(C[i], C[i + 1], t); o.a = mix(A[i], A[i + 1], t); return o; };
	for (float s : {-1.f, 1.f}) { const uint32_t o = uint32_t(M.v.size()); const int R = 10, N = 36; for (int i = 0; i <= R; ++i) for (int j = 0; j <= N; ++j) { const float r = float(i) / R, a = kTau * float(j) / N; const V3 d{std::cos(a), std::sin(a), 0}; M.add({k.xf.at(c + rot(q, d * (.385f * r) + kUp * (s * .15f * (1 - r * r)))), k.xf.dir(rot(q, norm(d * (.78f * r) + kUp * s))), r * .8f, float(j) / N, tone(r)}); } for (uint32_t i = 0; i < uint32_t(R); ++i) for (uint32_t j = 0; j < uint32_t(N); ++j) { const uint32_t a = o + i * uint32_t(N + 1) + j, b = a + uint32_t(N) + 1; if (s > 0) M.quad(a, b, b + 1, a + 1); else M.quad(a, a + 1, b + 1, b); } }
	std::vector<V3> p; for (int i = 0; i <= 36; ++i) { const float a = kTau * float(i) / 36; p.push_back(c + rot(q, V3{std::cos(a) * .40f, std::sin(a) * .40f, 0})); } k.path(Mat::Brass, p, .026f, 8, kGoldM); }

std::vector<V3> lakeStones() { return {{345.6f, 134.4f, 328.84f}, {344.5f, 136.7f, 328.88f}, {345.4f, 139.0f, 328.86f}, {344.3f, 141.3f, 328.90f}, {345.1f, 143.6f, 328.88f}, {344.2f, 145.8f, 328.92f}}; }
static V3 mirrorFoot(int i) { const V3 c = mirrorDef(i).c; return i == 1 ? V3{c.x, c.y, 328.95f} : on(mirrorDef(i).isle, c.x, c.y, -.02f); }
static const float kSteleYaw[kMirrors] = {2.05f, -1.35f, .75f};
static V3 steleAt(int i) { const V3 w = mirrorDef(i).wake; const V3 s = yawDir(kSteleYaw[i] + 1.15f) * 3.1f; return on(mirrorDef(i).wakeIsle, w.x + s.x, w.y + s.y); }
static const V3 kMural{390.35f, 92.05f, 0};

bool groveSite(size_t isle, float x, float y, float m) { // frei bleiben: Spiegel, Kristalle, Tafeln; unter den Lichtbahnen und auf den Lichtwegen steht kein Baum
	auto off = [&](V3 c, float r) { return len(V2{x - c.x, y - c.y}) < r + m; }; auto line = [&](V3 a, V3 b, float r) { const V2 d{b.x - a.x, b.y - a.y}, q{x - a.x, y - a.y}; const float t = sat(dot(q, d) / dot(d, d)); return len(q - d * t) < r; };
	for (int i = 0; i < kMirrors; ++i) { const MirrorDef& M = mirrorDef(i); if (M.isle == isle && off(M.c, 1.5f)) return true; if (M.wakeIsle == isle && (off(M.wake, 1.8f) || off(steleAt(i), .7f))) return true; if (m > 2 && (line(M.c, M.goal, 3.2f) || line(M.c, M.wake, 3.2f))) return true; }
	for (const LightWay& w : lightWays()) for (size_t i = 0; i + 1 < w.pts.size(); i += 3) { const size_t j = std::min(i + 3, w.pts.size() - 1); if (line(w.pts[i], w.pts[j], m > 2 ? 3.4f : i < 6 || j + 6 > w.pts.size() ? 1.2f : 0.f)) return true; } return false;
}

static void stele(Kit& w, V3 at, float yaw) { // kleine Tafel der Gaertner: blasser Stein, das Zeichen, eine Kante Moos
	Kit k = w; k.xf = {at, qYaw(yaw)}; const Quat lean = qPitch(-.10f); k.box(Mat::Marble, {0, 0, .08f}, {.34f, .66f, .16f}, k.vary(kWarmM, .05f), .05f); k.box(Mat::Marble, {-.02f, 0, .88f}, {.13f, .50f, .74f}, k.vary(kWhiteM, .04f), .06f, lean); signOn(k.g[Mat::Brass], k.xf * Xf{V3{-.02f, 0, 1.10f} + rot(lean, V3{.13f, 0, 0}), lean}, {0, 1, 0}, kUp, .30f, .026f, .008f, hex(0xe8b85a));
	const bool c0 = k.collide; k.collide = false; for (int i = 0; i < 6; ++i) k.box(Mat::Brass, V3{-.02f, 0, .62f - .085f * float(i)} + rot(lean, V3{.133f, 0, 0}), {.004f, .32f - .05f * float((i * 5) % 3), .008f}, hex(0xb98c4c), 0, lean); for (int i = 0; i < 5; ++i) k.sphere(Mat::Rock, {.30f + k.rng.range(-.03f, .05f), k.rng.range(-.6f, .6f), .10f}, {.07f, .15f, .05f}, 7, Col{0, 0, 0, 1}); k.collide = c0;
}

void buildGrove(World& w) {
	Geo& g = w.geo("himmel.hain"); Kit k(g, {}, 841); Arch A{w};
	for (int i = 0; i < kMirrors; ++i) { const V3 f = mirrorFoot(i), c = mirrorDef(i).c; const float H = c.z - kMirrorR - .30f - f.z; // Sockel, Saeule, Handrad
		if (i == 1) { k.lathe(Mat::Marble, {f.x, f.y, 0}, {{0, 323.6f}, {2.7f, 323.6f}, {2.55f, 325.f}, {2.55f, 328.3f}, {3.05f, 328.62f}, {3.05f, 328.95f}, {0, 328.95f}}, 40, kWhiteM, {}, 32); const bool c0 = k.collide; k.collide = false; k.lathe(Mat::Brass, {f.x, f.y, 0}, {{2.70f, 328.952f}, {2.82f, 328.952f}, {2.82f, 328.966f}, {2.70f, 328.966f}}, 48, kGoldM); k.collide = c0; }
		else k.lathe(Mat::Marble, f, {{0, -.5f}, {1.5f, -.5f}, {1.5f, .06f}, {1.42f, .10f}, {0, .10f}}, 32, k.vary(kWarmM, .04f), {}, 20);
		k.lathe(Mat::Marble, f, {{0, .08f}, {.62f, .08f}, {.62f, .20f}, {.46f, .28f}, {.36f, .34f}, {.24f, .52f}, {.20f, H - .24f}, {.28f, H - .10f}, {.30f, H}, {0, H}}, 24, kWhiteM); const bool c0 = k.collide; k.collide = false; k.lathe(Mat::Brass, f, {{.21f, H * .62f}, {.25f, H * .62f + .02f}, {.25f, H * .62f + .07f}, {.21f, H * .62f + .09f}}, 20, kGoldM); k.lathe(Mat::Brass, f, {{.10f, H}, {.22f, H}, {.22f, H + .035f}, {.10f, H + .035f}}, 20, kGoldM);
		k.collide = c0; if (i != 1) for (int j = 0; j < 9; ++j) { const float a = kTau * float(j) / 9 + .3f; const size_t I = mirrorDef(i).isle; const float x = f.x + std::cos(a) * 2.0f, y = f.y + std::sin(a) * 2.0f, z = isleTop(I, x, y); const V3 n = norm(V3{isleTop(I, x - .3f, y) - isleTop(I, x + .3f, y), isleTop(I, x, y - .3f) - isleTop(I, x, y + .3f), .6f}); k.box(Mat::Marble, V3{x, y, z} - n * .05f, {.30f, .22f, .09f}, k.vary(kWarmM, .1f), .03f, Quat::between(kUp, n) * qYaw(a + .2f)); } }
	{ // Stiel der Bluete: waechst aus dem Herzen des Baums durch die Krone, zwei Ranken winden sich hinauf
		const V3 T = kLightTree; const bool c0 = k.collide; k.collide = false; std::vector<V3> m, r[2]; const float z0 = 18.5f, z1 = kBlossom.z - T.z - .35f; for (int i = 0; i <= 16; ++i) { const float t = float(i) / 16; m.push_back(T + V3{.35f * std::sin(t * 5) * std::sin(kPi * t), .30f * std::cos(t * 4 + 1) * std::sin(kPi * t), mix(z0, z1, t)}); for (int j = 0; j < 2; ++j) { const float a = t * 9 + kPi * float(j), R = mix(1.0f, .40f, t); r[j].push_back(m.back() + V3{std::cos(a) * R, std::sin(a) * R, 0}); } } k.path(Mat::Bark, m, .62f, 12, hex(0xd6ccbe), .30f); for (int j = 0; j < 2; ++j) { Col c = j ? hex(0xaef2dc) : hex(0xffd27a); c.a = .9f; k.path(Mat::Crystal, r[j], .10f, 7, c, .05f); } k.collide = c0; }
	{ const auto S = lakeStones(); for (size_t i = 0; i < S.size(); ++i) { const V3 s = S[i]; k.lathe(Mat::Marble, s, {{0, -5.2f}, {.42f, -5.2f}, {.36f, -.7f}, {.95f, -.32f}, {1.12f, -.22f}, {1.12f, -.04f}, {1.06f, 0}, {0, 0}}, 28, k.vary(kWhiteM, .05f), {}, 20); } }
	{ // Fassung auf dem Podest des Tempels: ein Ring ohne Glas
		const V3 T = kSkyTemple; const float top = T.z + 2.30f; const Quat q = Quat::between(kUp, lensNormal()); const bool c0 = k.collide; k.collide = false; std::vector<V3> p; for (int i = 0; i <= 40; ++i) { const float a = kTau * float(i) / 40; p.push_back(kLens + rot(q, V3{std::cos(a) * .455f, std::sin(a) * .455f, 0})); } k.path(Mat::Brass, p, .034f, 8, kGoldM); const V3 ax = norm(cross(lensNormal(), kUp), {0, 1, 0}); for (float s : {-1.f, 1.f}) k.path(Mat::Brass, {V3{T.x, T.y, top} + ax * (s * .16f), V3{T.x, T.y, top + .14f} + ax * (s * .40f), kLens + ax * (s * .56f) - kUp * .20f, kLens + ax * (s * .47f)}, .03f, 8, kGoldM); k.lathe(Mat::Brass, {T.x, T.y, top}, {{0, 0}, {.30f, 0}, {.26f, .05f}, {.12f, .08f}, {0, .08f}}, 24, kGoldM); k.collide = c0; }
	{ // Wurzelhalle: Sockel der Linse, dahinter die Wandtafel mit Baum, drei Spiegeln und dem Weg des Lichts
		const V3 b{kLensRest.x, kLensRest.y, kRootHallZ - .1f}; k.lathe(Mat::Marble, b, {{0, -.2f}, {.62f, -.2f}, {.62f, .16f}, {.42f, .22f}, {.27f, .36f}, {.23f, .58f}, {.36f, .72f}, {.40f, .80f}, {0, .80f}}, 28, kWhiteM); const float yaw = yawOf(V3{385, 86, 0} - kMural); Kit s = k; s.xf = {{kMural.x, kMural.y, kRootHallZ - .15f}, qYaw(yaw)}; s.box(Mat::Marble, {0, 0, .15f}, {.42f, 1.62f, .22f}, k.vary(kWarmM, .04f), .05f); s.box(Mat::Marble, {-.05f, 0, 1.62f}, {.17f, 1.38f, 1.30f}, kWhiteM, .07f);
		const bool c0 = s.collide; s.collide = false; const float x = .135f; auto line = [&](std::vector<V2> l, float r, Col c, Mat m = Mat::Brass) { std::vector<V3> p; for (V2 q : l) p.push_back({x, q.x, q.y}); s.path(m, p, r, 6, c); }; auto ringAt = [&](V2 c, float r, float th, Col col, Mat m = Mat::Brass) { std::vector<V2> l; for (int i = 0; i <= 22; ++i) { const float a = kTau * float(i) / 22; l.push_back({c.x + std::cos(a) * r, c.y + std::sin(a) * r}); } line(l, th, col, m); };
		for (float e : {-.05f, .05f}) line({{e - .45f + e, .62f}, {-.45f + e * 1.6f, 1.2f}, {-.45f + e * .6f, 1.75f}}, .020f, kGoldM); for (int i = 0; i < 7; ++i) { const float a = kPi * (.08f + .84f * float(i) / 6); line({{-.45f, 1.65f}, {-.45f + std::cos(a) * .30f, 1.70f + std::sin(a) * .34f}, {-.45f + std::cos(a) * .52f, 1.72f + std::sin(a) * .56f}}, .013f, kGoldM); } for (int i = 0; i < 5; ++i) line({{-.45f, .66f}, {-.45f + .16f * float(i - 2), .56f}, {-.45f + .30f * float(i - 2), .48f}}, .013f, kGoldM); // der Baum
		const V2 temple{.98f, 2.42f}, m0{.62f, 2.05f}, m1{1.02f, 1.35f}, m2{.10f, .86f}, bud{-.45f, 2.38f}; for (V2 m : {m0, m1, m2}) { ringAt(m, .095f, .014f, kSilverM); ringAt(m, .045f, .008f, kSilverM); } ringAt(temple, .07f, .012f, kSun, Mat::Glow); ringAt(bud, .05f, .012f, kGoldM); line({{.98f, 2.80f}, temple, m0, m1, m2, bud}, .007f, hex(0xffe7b0), Mat::Glow); s.collide = c0; A.light(k, b + V3{-.9f, -.9f, 2.6f}, 6.f, .8f, hex(0xffe2b0), false); }
	for (int i = 0; i < kMirrors; ++i) { const V3 c = mirrorDef(i).wake, b = c - kUp * 3.2f; k.lathe(Mat::Marble, b, {{0, -.9f}, {1.35f, -.9f}, {1.35f, .10f}, {1.22f, .20f}, {.80f, .24f}, {0, .24f}}, 28, k.vary(kWarmM, .05f), {}, 20); stele(k, steleAt(i), kSteleYaw[i] + 1.15f + kPi + .35f); }
}

void groveWorks(World& w, const Facts& f, Kit& k) {
	const int lens = int(f.get("garten.linse")); const bool c0 = k.collide; k.collide = false; if (lens == 0) lensGeo(k, kLensRest, norm(V3{-.5f, -.5f, .35f})); else if (lens == 2) lensGeo(k, kLens, lensNormal()); k.collide = c0;
	for (int i = 0; i < kMirrors; ++i) { const bool lit = f.has(mirrorDef(i).lit); const V3 b = mirrorDef(i).wake - kUp * 3.1f; Col c = i == 1 ? hex(0xffb0a2) : i ? hex(0xb49cff) : kSun; if (!lit) c = mix(c, hex(0xcfd6e4), .60f); c.a = lit ? .95f : .20f; crystal(k, b, norm(V3{.04f * float(i - 1), .03f, 1}), 4.7f, .62f, c); for (int j = 0; j < 5; ++j) { const float a = kTau * float(j) / 5 + .4f * float(i); crystal(k, b + yawDir(a) * .72f, norm(kUp + yawDir(a) * .42f), 1.25f + .35f * float((j * 3) % 4), .20f, c); } if (lit) w.lights.push_back({mirrorDef(i).wake, c, 13.f, 1.2f, false}); }
	if (!f.has("garten.blueht")) return; uint32_t n = 0; k.collide = false; for (const PetalSpot& p : wayPetals()) petalGeo(k, p.x, p.size, ++n); k.collide = c0; const uint8_t fl = k.flags; k.flags = uint8_t(kTriThin | kTriNoClimb); for (const LightWay& W : lightWays()) { const int m = int(std::ceil(W.L / 1.7f)); for (int i = 0; i < m; ++i) { const V3 a = W.at(W.L * float(i) / float(m)), b = W.at(W.L * float(i + 1) / float(m)); const Quat q = lookQuat(b - a); k.colBox((a + b) * .5f - rot(q, V3{0, 0, .055f}), {dist(a, b) * .5f + .05f, kWayHalf, .06f}, Mat::Glow, q); } } k.flags = fl;
}
void groveDrafts(const Facts& f, std::vector<Updraft>& out) {
	if (!f.has("himmel.offen")) return; out.push_back({"lichtstrom.2", {347, 21, 326}, {347, 21, 349}, 6.8f, 8.f, true, 3.4f}); out.push_back({"lichtstrom.3", {384, -3, 276}, {384, -3, 347}, 8.f, 10.f, true, 4.2f});
	static const V3 a[kMirrors] = {{430, 34, 322}, {330, 203, 318}, {299, -24, 322}}, b[kMirrors] = {{430, 34, 390}, {330, 203, 368}, {299, -24, 364}}; static const char* const id[kMirrors] = {"wachstrom.0", "wachstrom.1", "wachstrom.2"}; for (int i = 0; i < kMirrors; ++i) if (f.has(mirrorDef(i).lit)) out.push_back({id[i], a[i], b[i], 8.f, 10.f, true, 4.2f}); // senkrechte Saeulen im Freien: der Gleiter kreist darin hinauf, wer nach aussen steuert, verlaesst sie
}

// ------------------------------------------------------------------ Regeln
static const char* const kTablet[4] = {"tafel.wurzel", "tafel.0", "tafel.1", "tafel.2"};
static V3 tabletAt(int i) { return i == 0 ? V3{kMural.x, kMural.y, kRootHallZ + 1.4f} + norm(V3{385, 86, 0} - kMural) * .55f : steleAt(i - 1) + V3{0, 0, 1.f}; }
void Game::tickGrove(float dt) {
	GroveState& S = grove; const float t0 = S.t; S.t = std::min(S.t + dt, 1e3f); if (!f.has("himmel.offen")) { S = {}; return; } auto hit = [&](float x) { return t0 < x && S.t >= x; };
	bool lit = int(f.get("garten.linse")) >= 2; for (int i = 0; i < kMirrors; ++i) { const MirrorDef& M = mirrorDef(i); const float y = mirrorYaw(f, i); auto on_ = [&](V3 t) { return lit && std::fabs(wrapPi(y - yawOf(t - M.c))) < .006f; }; const bool w = on_(M.wake), g = on_(M.goal); S.warm[i] = w ? std::min(S.warm[i] + dt, kWarm + .1f) : std::max(0.f, S.warm[i] - dt * 2);
		if (authority && S.warm[i] >= kWarm && !f.has(M.lit)) { f.set(M.lit, 1); emit(EvKind::Effect, -1, M.wake, "wachkristall", "", float(i)); emit(EvKind::Step, -1, M.wake, "Ein Kristall erwacht", i == 0 ? "Vor dem Sturmgarten steigt jetzt ein Aufwind auf. Er trägt einen Gleiter bis über den Rand." : i == 1 ? "Vor dem Abendgarten steigt jetzt ein Aufwind auf. Er trägt einen Gleiter bis über den Rand." : "Vor der Dämmerinsel steigt jetzt ein Aufwind auf. Er trägt einen Gleiter bis über den Rand."); } lit = g; }
	S.reach = lit && !f.has("garten.blueht") ? S.reach + dt : 0; if (!authority) return; if (S.reach > kReach && !S.waking()) { S.t = 0; emit(EvKind::Effect, -1, kBud, "baum"); } // bricht das Spiel mittendrin ab, steht das Licht noch und die Szene beginnt neu
	if (hit(kWake.title)) { f.set("garten.blueht", 1); emit(EvKind::Step, -1, kLightTree, "Die vierte Glocke", "Sie hing nie in einem Turm. Sie ist eine Blüte, und sie läutet nach oben. Lichtwege führen jetzt von Insel zu Insel."); }
}
void Game::turnMirror(int pl, int i, float dt) { // der Spiegel folgt dem Blick, nahe am Ziel rastet er ein
	if (!authority || grove.waking()) return; Player& P = players[size_t(pl)]; const MirrorDef& M = mirrorDef(i); const V3 a = flat(P.aim); if (len2(a) < .02f) return; const float now = mirrorYaw(f, i); float want = yawOf(P.m.p + norm(a) * 90.f - M.c); bool lock = false; for (V3 t : {M.goal, M.wake}) { const float y = yawOf(t - M.c); if (std::fabs(wrapPi(want - y)) < kMirrorCatch) { want = y; lock = true; } }
	const float d = wrapPi(want - now), v = kMirrorRate * smooth(0, .35f, std::fabs(d)) + .06f, s = clampf(d, -v * dt, v * dt); if (std::fabs(d) < 1e-5f) return; const bool there = std::fabs(d) <= v * dt + 1e-6f; const float n = there ? want : wrapPi(now + s); f.set(M.key, n + 10); if (std::floor(n / .085f) != std::floor(now / .085f)) emit(EvKind::Sound, -1, M.c, "spiegel.dreh"); if (there && lock) emit(EvKind::Effect, -1, M.c, "rast", "", float(i));
}
void Game::groveInteracts(int pl, const AddFn& add) const {
	const V3 p = players[size_t(pl)].m.p; if (!f.has("himmel.offen") || p.z < 280) return; const int lens = int(f.get("garten.linse"));
	if (lens == 0) { if (dist(p, kLensRest) < 6) add("linse.nehmen", "Linse vom Sockel heben", kLensRest, 1.7f, false, .4f, nullptr); if (dist(p, kLens) < 6) add("linse.leer", "Leere Fassung ansehen", kLens, 1.9f, false, .1f, nullptr); } else if (lens == 1 && dist(p, kLens) < 6) add("linse.setzen", "Linse in die Fassung setzen", kLens, 1.9f, false, .6f, nullptr);
	static const char* const id[kMirrors] = {"spiegel.0", "spiegel.1", "spiegel.2"}; if (!grove.waking()) for (int i = 0; i < kMirrors; ++i) if (dist(p, mirrorDef(i).c) < 6) add(id[i], "Halten: Spiegel folgt deinem Blick", mirrorDef(i).c - kUp * .9f, 1.8f, true, .3f, nullptr);
	static const char* const wk[kMirrors] = {"wach.0", "wach.1", "wach.2"}; for (int i = 0; i < kMirrors; ++i) if (dist(p, mirrorDef(i).wake) < 8) { const V3 c = mirrorDef(i).wake; add(wk[i], "Kristall ansehen", V3{c.x, c.y, c.z - 1.9f} + norm(flat(p - c), {1, 0, 0}) * .9f, 1.7f, false, -.1f, nullptr); }
	for (int i = 0; i < 4; ++i) if (const V3 q = tabletAt(i); dist(p, q) < 5) add(kTablet[i], "Inschrift lesen", q, 1.8f, false, 0, nullptr);
}
bool Game::groveUse(int pl, const std::string& id, V3 at, bool& ok) {
	auto say = [&](const char* t) { emit(EvKind::Dialog, pl, at, "", t); return ok = true; };
	if (id == "linse.nehmen") { f.set("garten.linse", 1); emit(EvKind::Sound, -1, at, "linse.heben"); emit(EvKind::Step, -1, at, "Die Linse", "Kühl, schwer, und darin schwimmt ein Rest Morgen. Im Tempel auf dem Hügel fehlt genau so ein Auge."); return ok = true; }
	if (id == "linse.setzen") { f.set("garten.linse", 2); emit(EvKind::Effect, -1, kLens, "linse"); emit(EvKind::Step, -1, at, "Das Auge ist wieder ganz", "Das Licht fällt durch die Kuppel, sammelt sich und springt hinaus auf den ersten Spiegel."); return ok = true; }
	if (id == "linse.leer") return say("Ein Messingring ohne Glas. Das Licht aus der Kuppel fällt hindurch und bleibt am Boden liegen. Am Rand steht: «Die Linse liegt, wo die Wurzeln schlafen.»");
	if (id.rfind("spiegel.", 0) == 0 && id.size() == 9) { Player& P = players[size_t(pl)]; P.holdUse = true; P.holdId = id; const std::string k = "p." + P.id + ".spiegel"; if (!f.has(k)) { f.set(k, 1); emit(EvKind::Toast, pl, at, "Halte fest und schau dorthin, wo das Licht hinsoll."); } return ok = true; }
	if (id.rfind("wach.", 0) == 0 && id.size() == 6) { const int i = std::clamp(id[5] - '0', 0, kMirrors - 1); return say(f.has(mirrorDef(i).lit) ? "Er ist warm wie eine Hand. Unter ihm steigt die Luft." : "Er ist kalt. Ganz innen schläft ein Rest Licht. Von hier sieht man einen der Spiegel."); }
	static const char* const text[4] = {"«Drei Spiegel tragen den Morgen zum Baum. Die Linse liegt, wo die Wurzeln schlafen.» Darunter, kleiner: «Wer nach uns gärtnert, der wecke ihn sanft.»", "«Sie stand auf der Himmelstreppe, die Schere in der Hand, und weinte. Keiner hielt sie auf. Keiner fragte sie auch.»", "«Fragt nicht, wer den Faden schnitt. Fragt, was an ihm hing.»", "«Wir gossen ihn mit Licht aus drei Reichen. Als der Faden riss, blieb uns nur eines. Da haben wir ihn schlafen gelegt, damit er nicht stirbt.»"};
	for (int i = 0; i < 4; ++i) if (id == kTablet[i]) { f.set(std::string("fund.") + kTablet[i], 1); return say(text[i]); } return false;
}
QuestStep groveStep(const Facts& f) {
	if (!f.has("himmel.betreten") || f.has("garten.blueht")) return {"", "", "", {}}; const int lens = int(f.get("garten.linse"));
	if (lens == 0) return {"garten.baum", "Der schlafende Baum", "Mitten in den Gärten steht ein Baum, in dem kaum noch Licht ist. Ein Gang führt unter seine Wurzeln.", kLensRest};
	if (lens == 1) return {"garten.linse", "Ein Auge für den Tempel", "Setz die Linse in die leere Fassung im Himmelstempel. Durch die Kuppel fällt dort immer Licht.", kLens};
	int i = 0; for (; i + 1 < kMirrors; ++i) if (std::fabs(wrapPi(mirrorYaw(f, i) - yawOf(mirrorDef(i).goal - mirrorDef(i).c))) > .006f) break;
	return {"garten.spiegel", "Drei Spiegel", i == 0 ? "Vor dem Tempel steht der erste Spiegel. Halt ihn fest und schau zum See, dort wartet der zweite." : i == 1 ? "Das Licht steht im See. Schick es von dort hinauf zum Fels über der Wiese." : "Der letzte Spiegel steht auf dem Fels. Von dort sieht man die Knospe über der Krone.", mirrorDef(i).c};
}
} // namespace aether
