// Dornenwald: verschlungene Rosenstaemme, armdick bis turmdick, Heckenwaende, Bluetenkoepfe gross wie Schirme.
// Darunter Dornfarn, Fallobst und ein Teppich aus Bluetenblaettern. Farben: Rosenholz, dunkles Laub, Rosa, Weinrot, Elfenbein, Hagebuttenorange.
#include "Grow.h"
#include "Sculpt.h"

namespace aether::sculpt::dorn {
static const Col kLeafLo = hex(0x1d3220), kLeafHi = hex(0x4c6c30), kHorn = hex(0xa48c68), kHornLo = hex(0x33241c);
static Col wood(V3 p, V3 n) { const float c = vnoise3(p * V3{5, 5, 1.1f}, 4), m = vnoise3(p * 1.7f, 9); Col b = mix(hex(0x1a1411), hex(0x55412f), sat(.10f + .55f * c + .2f * n.z)); return mix(b, hex(0x38451f), .7f * smooth(.45f, .7f, m) * smooth(.1f, .8f, n.z)); } // Rosenholz: dunkel, laengs gerieft, auf den Oberseiten Moos
static Col green(V3 p, V3) { return mix(hex(0x243a1c), hex(0x587434), sat(.2f + .8f * vnoise3(p * 6.f, 3))); } // junger Trieb
static Col stone(V3 p, V3 n) { const float q = vnoise3(p * 1.4f, 5), w = vnoise3(p * 5.f, 9); Col c = mix(hex(0x22211e), hex(0x5c574e), sat(.5f * q + .5f * w)); c = mix(c, hex(0x33431e), .8f * smooth(.35f, .8f, n.z) * smooth(.3f, .6f, q)); c.a = shade(p, n); return c; }
static Col slate(V3 p, V3 n) { const float q = vnoise3(p * V3{.8f, .8f, 6}, 7), w = vnoise3(p * 3.f, 2); Col c = mix(hex(0x1c1d22), hex(0x50505a), sat(.6f * q + .4f * w)); c = mix(c, hex(0x7c7a5a), .5f * smooth(.6f, .8f, w) * smooth(-.2f, .6f, n.z)); c.a = shade(p, n); return c; } // Schiefer mit Flechten
static Col moss(V3 p, V3 n) { Col c = mix(hex(0x1e2b14), hex(0x4c6226), sat(.3f + .7f * vnoise3(p * 3.f, 4))); c.a = clampf(.6f + .4f * n.z, .4f, 1); return c; }
static float span(const Pts& p) { float s = 0; for (size_t i = 1; i < p.size(); ++i) s += len(p[i] - p[i - 1]); return s; }

// Dornen entlang einer Linie, im Wechsel gedreht; in der mittleren Stufe jeder dritte, dafuer groesser
static void thorns(Kit& k, uint32_t seed, const Pts& p, float r0, float r1, float per, float L, int lod) {
	Rng r(seed); const int n = std::max(1, int(span(p) * per));
	for (int i = 0; i < n; ++i) { const float t = (float(i) + r.range(.2f, .8f)) / float(n), a = 2.4f * float(i) + r.range(-.5f, .5f), q = r.range(.7f, 1.3f); if (lod && i % 3) continue; V3 d; const V3 c = along(p, t, &d); const V3 s = across(d), u = cross(d, s), o = s * std::cos(a) + u * std::sin(a); shard(k, Mat::Bark, c + o * (mix(r0, r1, t) * .8f), norm(o + d * .35f), L * q * (lod ? 1.5f : 1.f), L * q * (lod ? .30f : .22f), 3, kHornLo, kHorn, .3f, a); }
}
// Rosenbluete: drei Kraenze, aussen offen und zurueckgeschlagen, innen zur Knospe geschlossen
static void bloom(Mesh& M, uint32_t seed, V3 c, V3 ax, float R, Col deep, Col rim, int lod, float mob = .5f) {
	Rng r(seed); ax = norm(ax); const V3 s = across(ax), u = cross(ax, s); const float ph = r.range(0, kTau); struct Ring { int n; float tilt, L, W, curl, lit; };
	const Ring A[3] = {{6, 1.08f, 1.f, .98f, -.3f, 1.f}, {5, .68f, .78f, .84f, .3f, .66f}, {4, .30f, .54f, .62f, .7f, .36f}};
	for (int g = 0; g < 3; ++g) { if (lod && g == 1) continue; const Ring& a = A[g]; const int n = lod ? (g ? 3 : 5) : a.n; for (int i = 0; i < n; ++i) { const float w = ph + float(g) * .6f + kTau * float(i) / float(n); const V3 e = s * std::cos(w) + u * std::sin(w), d = norm(ax * std::cos(a.tilt) + e * std::sin(a.tilt)); leaf(M, {c + e * (R * .05f * float(2 - g)), d, ax, R * a.L, R * a.W * (lod ? 1.3f : 1.f), mix(deep * .62f, deep, a.lit), mix(deep, rim, a.lit), lod ? 2 : 3, a.curl, .2f, .74f, mob * .6f, mob, 2.8f}); } }
}
// gefiedertes Rosenblatt: Stiel und fuenf gezaehnte Blaettchen; in der mittleren Stufe ein einziges breites Blatt
static void spray(Mesh& M, V3 p, V3 d, float L, Col lo, Col hi, int lod, float mob, int nl = 5) {
	d = norm(d); if (lod) { leaf(M, {p, d, {0, 0, 1}, L, L * .62f, lo, hi, 2, -.4f, .2f, .5f, mob * .4f, mob, 1.4f}); return; }
	const V3 s = across(d); strand(M, {p, p + d * (L * .8f)}, .004f, .002f, lo, mob * .4f, mob);
	for (int j = 5 - nl; j < 5; ++j) { const float t = j == 4 ? .8f : .22f + .26f * float(j / 2), side = j == 4 ? 0.f : j % 2 ? 1.f : -1.f; leaf(M, {p + d * (L * t), norm(d * (j == 4 ? 1.f : .45f) + s * side - V3{0, 0, .15f}), {0, 0, 1}, L * .40f, L * .22f, lo, hi, 2, -.3f, .25f, .5f, mob * .5f, mob, 1.3f}); }
}
// Hagebutte oder Beere: ein kurzer, dicker, glaenzender Tropfen
static void hip(Kit& k, V3 p, V3 d, float R, Col lo, Col hi) { shard(k, Mat::Glaze, p, d, R * 2.2f, R, 5, lo, hi, .45f); }

// Laub aus Zweigkarten statt grosser Flaechen: kleiner, heller Kern, Unterseite belaubt, einzelne Blaetter am Rand; das Licht faellt in die Krone
struct Laub { std::vector<flora::Ball> B; void add(V3 c, V3 r) { B.push_back({c, r}); } void wachse(Geo& g, int lod, uint32_t seed, Col hi, float card, int nah, int mittel, int blaetter) const { flora::Grow w(g, lod, seed); flora::Leafage L; L.core = hex(0x354a28); L.lo = hex(0x2c4426); L.hi = hi; L.card = card; L.slim = .64f; L.leafL = card * .42f; L.leafSlim = .56f; L.leaves = 4; L.body = lod ? .46f : .20f; L.seg = 6; L.rows = 4; L.sway = .45f; flora::foliage(w, B, L, lod ? mittel : nah, lod ? 0 : blaetter); } };
static const Col kLaub[3] = {hex(0x5f7a3a), hex(0x52703f), hex(0x7c5a38)}; // dunkelgruen, graugruen, rostig

// ------------------------------------------------------------------ Baeume
static void rosenriese(int v, int lod, Geo& g) { // Rosenriese: Staemme dick wie Tuerme, umeinander gewunden; die Krone traegt Blueten gross wie Schirme
	Kit k = bench(g, 4101u + uint32_t(v) * 17u); Rng& r = k.rng; Mesh& M = g[Mat::Foliage]; const float H = v == 0 ? 11.f : v == 1 ? 13.5f : 8.5f, R0 = v == 2 ? .58f : .47f; const int ns = v == 2 ? 2 : 3;
	const Col deep = v == 1 ? hex(0x74223f) : hex(0xa04064), rim = v == 1 ? hex(0xcf7494) : v == 2 ? hex(0xead2c4) : hex(0xe89ab2); std::vector<V3> tips;
	for (int s = 0; s < ns; ++s) {
		const float a0 = kTau * float(s) / float(ns) + r.range(-.3f, .3f), turn = r.range(2.2f, 3.4f) * (v == 1 ? -1.f : 1.f), fl = r.range(.9f, 1.25f), hs = 1 - .10f * float(s);
		Pts p; const int n = 12; for (int i = 0; i <= n; ++i) { const float t = float(i) / float(n), a = a0 + turn * t, rad = mix(1.2f, .52f, smooth(0.f, .45f, t)) + 1.7f * smooth(.6f, 1.f, t) * fl; p.push_back({std::cos(a) * rad, std::sin(a) * rad, -.5f + (H * .78f * hs + .5f) * t}); }
		Limb o; o.r0 = R0 * fl; o.r1 = R0 * .34f; o.slim = .85f; o.seg = lod ? 5 : 10; o.root = 1.1f; o.ribs = 5; o.flute = .18f; o.twist = turn; o.lump = .22f; o.seed = uint32_t(v * 7 + s); limb(k, Mat::Bark, thin(p, lod ? 2 : 1), o, wood); thorns(k, 400u + uint32_t(v * 10 + s), p, o.r0, o.r1, 1.5f, .5f, lod);
		for (int b = 0; b < 3; ++b) { const float t = mix(.60f, 1.f, float(b) / 2), a = a0 + turn * t + r.range(-.6f, .6f), L = r.range(2.2f, 3.6f); V3 d; const V3 at = along(p, t, &d); const Pts q = wander(r, at, norm(V3{std::cos(a), std::sin(a), .5f} + d * .4f), L, 5, .12f, {0, 0, -.10f}); Limb e; e.r0 = mix(o.r0, o.r1, t) * .55f; e.r1 = .035f; e.seg = lod ? 4 : 6; e.lump = .15f; e.seed = uint32_t(b + s * 5); limb(k, Mat::Bark, thin(q, lod ? 2 : 1), e, wood); tips.push_back(q.back()); tips.push_back(along(q, .5f)); }
	}
	Laub laub; for (size_t i = 0; i < tips.size(); ++i) { const float S = r.range(1.05f, 1.55f), tn = r.range(.45f, 1.f), BR = r.range(.8f, 1.3f); const V3 o = onBall(r), c = tips[i] + V3{0, 0, .25f}; laub.add(c, V3{1, 1, .60f} * (S * (1.02f + .16f * tn)));
		const V3 od = norm(V3{c.x, c.y, 0} + V3{o.x, o.y, 0} * .6f); if (lod && i % 3 == 2) continue; if (i % 3 != 1) bloom(M, uint32_t(i) + 31u, c + od * (S * .95f) + V3{0, 0, std::fabs(o.z) * S * .3f}, od + V3{0, 0, .35f + .5f * std::fabs(o.z)}, BR, deep, rim, lod);
		else { const float dz = 1.6f + 2.2f * std::fabs(o.x); const V3 a = c + od * (S * .7f), e = a + od * .9f - V3{0, 0, dz}; const Pts q{a, a + od * .8f + V3{0, 0, .15f}, mix(a, e, .6f) + od * .5f, e}; Limb h; h.r0 = .05f; h.r1 = .02f; h.seg = 3; h.seed = uint32_t(i); limb(k, Mat::Bark, q, h, green); if (!lod) thorns(k, 450u + uint32_t(i), q, .05f, .02f, 2.5f, .12f, 0); bloom(M, uint32_t(i) + 31u, e, V3{od.x * .4f, od.y * .4f, -1}, BR * .7f, deep, rim, lod, .7f); } } // jeder dritte Trieb haengt herab und traegt seine Bluete kopfueber
	laub.wachse(g, lod, 4110u + uint32_t(v) * 7u, kLaub[v], .86f, 430, 120, 70);
}
static void dornbogen(int v, int lod, Geo& g) { // Dornbogen: Triebe, schenkeldick, steigen auf, neigen sich und wurzeln drueben wieder ein; darunter geht man durch
	Kit k = bench(g, 4151u + uint32_t(v) * 19u); Rng& r = k.rng; Mesh& M = g[Mat::Foliage]; const float W = v == 0 ? 6.4f : v == 1 ? 8.6f : 5.f, H = v == 0 ? 4.4f : v == 1 ? 5.8f : 3.4f; const int nc = v == 1 ? 3 : 2;
	const Col deep = v == 2 ? hex(0x74223f) : hex(0xa04064), rim = v == 2 ? hex(0xcf7494) : hex(0xeab4c0); Laub laub;
	for (int c = 0; c < nc; ++c) {
		const float R0 = r.range(.17f, .25f) * (v == 1 ? 1.25f : 1.f), ph = r.range(0, kTau), amp = r.range(.22f, .40f), hk = r.range(.86f, 1.1f); Pts p; const int n = 14; for (int i = 0; i <= n; ++i) { const float t = float(i) / float(n); p.push_back({(t - .5f) * W + .2f * std::sin(t * 7 + ph), amp * std::sin(t * 6.5f + ph + float(c) * 2.1f), -.45f + (H * hk + .45f) * std::pow(std::max(0.f, std::sin(kPi * t)), .75f)}); }
		Limb o; o.r0 = R0; o.r1 = R0 * .62f; o.seg = lod ? 5 : 8; o.root = .8f; o.ribs = 5; o.flute = .16f; o.twist = 2.5f; o.lump = .18f; o.seed = uint32_t(v * 5 + c); limb(k, Mat::Bark, thin(p, lod ? 2 : 1), o, wood); thorns(k, 500u + uint32_t(v * 10 + c), p, R0, R0 * .62f, 2.4f, .24f, lod);
		for (int j = 0; j < 5; ++j) { const float t = .16f + .17f * float(j) + r.range(-.04f, .04f), S = r.range(.55f, .9f), BR = r.range(.30f, .52f), dx = r.range(-.4f, .4f), dy = r.range(-.5f, .5f), dz = r.range(.5f, 1.1f); const V3 at = along(p, t); if ((j + c) % 2) laub.add(at + V3{0, dy * .5f, .2f}, {S * 1.35f, S, S * .62f});
			else { const V3 e = at + V3{dx, dy, -dz}; strand(M, {at, mix(at, e, .5f) + V3{dx * .2f, 0, .05f}, e}, .012f, .006f, hex(0x2a3a1c), .2f, .7f); bloom(M, uint32_t(j * 7 + c) + 3u, e, V3{dx, dy, -1.2f}, BR, deep, rim, lod, .7f); } } // die Blueten haengen in den Durchgang
	}
	laub.wachse(g, lod, 4160u + uint32_t(v) * 7u, kLaub[v], .50f, 200, 64, 40);
	for (float sx : {-1.f, 1.f}) solid(k, Mat::Rock, Poly::prism(5, .34f, -.5f, 1.9f).move({{sx * (W * .5f - .25f), 0, 0}, Quat{}}));
}
static void schlehdorn(int v, int lod, Geo& g) { // Schwarzdorn: knorrig und sperrig; im dunklen Laub sitzen weisse Bluetenwolken
	Kit k = bench(g, 4201u + uint32_t(v) * 23u); Rng& r = k.rng; Mesh& M = g[Mat::Foliage]; const float H = v == 0 ? 4.4f : v == 1 ? 5.6f : 3.4f; const int ns = v == 1 ? 2 : 1; const Col fl = v == 2 ? hex(0xe6b4c4) : hex(0xe8e4d8); Laub laub;
	for (int s = 0; s < ns; ++s) {
		const float ln = ns > 1 ? (s ? .45f : -.4f) : r.range(-.2f, .2f), R0 = r.range(.19f, .26f), ly = r.range(-.15f, .15f); const Pts p = wander(r, {ln * .4f, 0, -.4f}, {ln, ly, 1}, H * (s ? .8f : 1.f) * .72f, 8, .13f, {0, 0, .3f}); Limb o; o.r0 = R0; o.r1 = R0 * .42f; o.seg = lod ? 5 : 8; o.root = 1.f; o.ribs = 4; o.flute = .2f; o.twist = 3; o.lump = .25f; o.seed = uint32_t(v * 3 + s); limb(k, Mat::Bark, thin(p, lod ? 2 : 1), o, wood); thorns(k, 600u + uint32_t(v * 10 + s), p, R0, R0 * .42f, 3.f, .16f, lod);
		const int nb = 5; for (int b = 0; b < nb; ++b) { const float t = mix(.42f, 1.f, float(b) / float(nb - 1)), a = 2.4f * float(b) + float(s) * 1.7f + r.range(-.4f, .4f), L = r.range(1.3f, 2.3f) * (1.15f - .4f * t), S = r.range(.95f, 1.45f), tn = r.range(.3f, 1.f); V3 d; const V3 at = along(p, t, &d); const Pts q = wander(r, at, norm(V3{std::cos(a), std::sin(a), mix(.25f, 1.1f, t)}), L, 4, .2f, {0, 0, .1f}); Limb e; e.r0 = mix(R0, R0 * .42f, t) * .6f; e.r1 = .02f; e.seg = lod ? 3 : 5; if (lod && b % 2) e.seg = 3; e.lump = .2f; e.seed = uint32_t(b); limb(k, Mat::Bark, thin(q, lod ? 2 : 1), e, wood);
			const V3 c = q.back(); laub.add(c, V3{1, 1, .70f} * (S * (.92f + .16f * tn)));
			Rng e2(uint32_t(b * 11 + s) + 41u); const int nf = lod ? 2 : 12; for (int i = 0; i < nf; ++i) { const V3 w = onBall(e2); star(M, c + V3{w.x * S, w.y * S, std::fabs(w.z) * S * .68f}, V3{w.x, w.y, std::fabs(w.z) + .2f}, lod ? .2f : .10f, 5, .3f, hex(0xd8c070), fl, .5f, e2.range(0, 3)); } }
	}
	laub.wachse(g, lod, 4210u + uint32_t(v) * 7u, kLaub[(v + 1) % 3], .58f, 250, 84, 50);
}

// ------------------------------------------------------------------ Straeucher
static void dornicht(int v, int lod, Geo& g) { // Dornicht: niedriges Gewirr aus blauschwarzen Trieben mit fingerlangen bleichen Dornen. Steht genau dort, wo der Boden sticht (dornAt), und warnt: hueft- bis kniehoch, man kann darueber springen
	Kit k = bench(g, 4311u + uint32_t(v) * 13u); Rng& r = k.rng; const Col tief = hex(0x1d1622), holz = v == 1 ? hex(0x4b2b3c) : hex(0x3c2a3a), bein = hex(0xe2d2b4), wurzel = hex(0x6a4a42); const int n = 11;
	for (int i = 0; i < n; ++i) { const float a = kTau * float(i) / float(n) + r.range(-.4f, .4f), d = r.range(0, .8f), W = r.range(1.0f, 1.9f), b = a + r.range(.9f, 2.2f), h = r.range(.42f, .92f), ph = r.range(0, kTau), R0 = r.range(.026f, .046f); const V3 o{std::cos(a) * d, std::sin(a) * d, -.12f}, e{std::cos(b), std::sin(b), 0}; Rng q = Rng(uint32_t(i * 7 + v) + 91u); if (lod && i % 2) continue; Pts p; const int m = 7; for (int j = 0; j <= m; ++j) { const float t = float(j) / float(m); p.push_back(o + e * ((t - .5f) * W) + V3{.10f * std::sin(t * 9 + ph), .10f * std::cos(t * 7 + ph), (h + .12f) * std::pow(std::max(0.f, std::sin(kPi * t)), .7f)}); }
		Limb l; l.r0 = R0 * (lod ? 1.5f : 1.f); l.r1 = l.r0 * .55f; l.seg = 3; l.seed = uint32_t(i); limb(k, Mat::Bark, thin(p, lod ? 2 : 1), l, [&](V3 x, V3) { return mix(tief, holz, sat(x.z * 1.6f)); });
		const int nd = lod ? 3 : 7; for (int j = 0; j < nd; ++j) { const float t = mix(.12f, .90f, (float(j) + q.f()) / float(nd)); V3 ax; const V3 c = along(p, t, &ax); const V3 s = across(ax), u = cross(s, ax); const float w = q.range(0, kTau), L = q.range(.17f, .31f) * (lod ? 1.5f : 1.f), rr = lod ? .030f : .021f; const V3 z = norm(s * std::cos(w) + u * std::sin(w) + V3{0, 0, .35f}); Limb st; st.r0 = rr; st.r1 = .001f; st.seg = 3; st.seed = uint32_t(j); limb(k, Mat::Bark, {c, c + z * L}, st, [&](V3 x, V3) { return mix(wurzel, bein, sat(.35f + len(x - c) / L * 1.5f)); }); } }
}
static void rankenwand(int v, int lod, Geo& g) { // Rankenwand: armdicke Dornentriebe, die sich ueber- und durcheinander biegen und wieder einwurzeln. Mannshoch und hoeher, laengs gewachsen
	Kit k = bench(g, 4251u + uint32_t(v) * 13u); Rng& r = k.rng; Mesh& M = g[Mat::Foliage]; const float L = v == 1 ? 7.2f : 6.f, H = v == 0 ? 3.2f : v == 1 ? 4.2f : 2.5f; const Col deep = v == 1 ? hex(0x74223f) : hex(0xa04064), rim = v == 1 ? hex(0xcf7494) : hex(0xeab4c0); Laub laub; const int n = v == 1 ? 13 : 11;
	for (int i = 0; i < n; ++i) { const float W = r.range(2.4f, 4.6f), xm = mix(-L * .5f + W * .42f, L * .5f - W * .42f, (float(i) + r.f()) / float(n)), y0 = r.range(-.75f, .75f), y1 = r.range(-.75f, .75f), hh = H * r.range(.50f, 1.f), ph = r.range(0, kTau), sg = i & 1 ? 1.f : -1.f, R0 = r.range(.055f, .125f); const V3 e0 = onBall(r); if (lod && i % 3 == 2) continue;
		Pts p; const int m = 9; for (int j = 0; j <= m; ++j) { const float t = float(j) / float(m); p.push_back({xm + sg * (t - .5f) * W + .22f * std::sin(t * 8 + ph), mix(y0, y1, t) + .30f * std::sin(t * 6 + ph * 2), -.3f + (hh + .3f) * std::pow(std::max(0.f, std::sin(kPi * t)), .62f)}); }
		Limb o; o.r0 = R0; o.r1 = R0 * .45f; o.seg = lod ? 3 : 4; o.ribs = 3; o.flute = .14f; o.twist = 2; o.lump = .15f; o.seed = uint32_t(i + v * 20); limb(k, Mat::Bark, thin(p, lod ? 3 : 1), o, i % 3 ? wood : green); if (!lod) thorns(k, 700u + uint32_t(i + v * 20), p, R0, R0 * .45f, 1.7f, .15f, 0);
		for (int j = 0; j < 2; ++j) { const float t = .30f + .36f * float(j) + .10f * e0.x, S = .52f + .20f * std::fabs(e0.y); const V3 c = along(p, sat(t)); laub.add(c + V3{0, 0, -.10f}, {S * 1.25f, S * .85f, S * .72f}); if (j == 0 && i % 2 == 0) bloom(M, uint32_t(i) + 71u, c + V3{e0.x * .3f, (e0.y > 0 ? 1.f : -1.f) * S * .8f, .22f}, V3{e0.x * .4f, e0.y > 0 ? 1.f : -1.f, .5f}, .20f, deep, rim, 1); } }
	laub.wachse(g, lod, 4260u + uint32_t(v) * 7u, kLaub[(v + 2) % 3], .52f, 170, 70, 26);
}
static void jungdorn(int v, int lod, Geo& g) { // Jungdorn: schlanke Schosse, die zwischen den Riesen zum Licht draengen, unten kahl und bewehrt
	Kit k = bench(g, 4281u + uint32_t(v) * 13u); Rng& r = k.rng; Laub laub; const float H = v == 0 ? 4.6f : v == 1 ? 6.2f : 3.2f; const int ns = v == 1 ? 2 : 3;
	for (int s = 0; s < ns; ++s) { const float a = kTau * float(s) / float(ns) + r.range(-.5f, .5f), h = H * r.range(.72f, 1.f), ln = r.range(.10f, .30f), R0 = .055f + .008f * H; const Pts p = wander(r, {std::cos(a) * .16f, std::sin(a) * .16f, -.2f}, {std::cos(a) * ln, std::sin(a) * ln, 1}, h, 7, .10f, {0, 0, .12f}); Limb o; o.r0 = R0; o.r1 = .016f; o.seg = lod ? 3 : 5; o.root = .5f; o.seed = uint32_t(s + v * 5); limb(k, Mat::Bark, thin(p, lod ? 3 : 1), o, wood); if (!lod) thorns(k, 760u + uint32_t(s + v * 5), p, R0, .02f, 3.2f, .11f, 0);
		for (int b = 0; b < 4; ++b) { const float t = .46f + .18f * float(b), w = 2.4f * float(b) + a, l = (1.15f - t * .55f) * r.range(.55f, .95f), S = r.range(.42f, .64f) * (.8f + .05f * H); const V3 q = along(p, t), e = q + V3{std::cos(w) * l, std::sin(w) * l, l * .45f}; if (!lod) { Limb z; z.r0 = .022f; z.r1 = .008f; z.seg = 3; z.seed = uint32_t(b); limb(k, Mat::Bark, Pts{q, mix(q, e, .5f) + V3{0, 0, .05f}, e}, z, green); } laub.add(e, {S, S, S * .66f}); } }
	laub.wachse(g, lod, 4290u + uint32_t(v) * 7u, kLaub[v], .46f, 190, 64, 36);
}
static void heckenrose(int v, int lod, Geo& g) { // Heckenrose: eine Wand aus Bogentrieben, laengs gewachsen, voller offener Blueten und Hagebutten
	Kit k = bench(g, 4301u + uint32_t(v) * 13u); Rng& r = k.rng; Mesh& M = g[Mat::Foliage]; const float L = v == 1 ? 6.f : 4.6f, Hh = v == 2 ? 2.8f : 2.1f; const Col pet = v == 1 ? hex(0xe8dcd0) : hex(0xe08aa8), heart = hex(0xd8b450);
	const int n = 10; for (int i = 0; i < n; ++i) { const float x0 = mix(-L * .5f, L * .5f, (float(i) + r.f()) / float(n)), y0 = r.range(-.3f, .3f), dx = r.range(-.8f, .8f), dy = r.range(-.35f, .35f), l = Hh * r.range(1.1f, 1.6f); const Pts p = wander(r, {x0, y0, -.05f}, {dx, dy, 1.4f}, l, 6, .08f, {0, 0, -.45f}); if (lod && i % 2) continue; Limb o; o.r0 = .045f; o.r1 = .012f; o.seg = lod ? 3 : 4; o.seed = uint32_t(i); limb(k, Mat::Bark, thin(p, lod ? 2 : 1), o, green); if (!lod && i % 4 == 0) thorns(k, 300u + uint32_t(i), p, .045f, .012f, 1.2f, .07f, 0); }
	Laub laub; const int nc = 7; for (int j = 0; j < nc; ++j) { const float x = mix(-L * .5f + .6f, L * .5f - .6f, float(j) / float(nc - 1)) + r.range(-.2f, .2f), y = r.range(-.25f, .25f), z = Hh * r.range(.42f, .78f), S = r.range(.8f, 1.1f), tn = r.range(.4f, 1.f); laub.add({x, y, z}, V3{1, .80f, .80f} * (S * (.94f + .1f * tn)));
		Rng e(uint32_t(j * 7 + v) + 21u); const int nf = lod ? 2 : 4; for (int i = 0; i < nf; ++i) { const V3 o = onBall(e); const V3 at{x + o.x * S, y + o.y * S * .8f, z + std::fabs(o.z) * S * .7f}; star(M, at, V3{o.x * .4f, o.y, std::fabs(o.z) + .3f}, lod ? .22f : .11f, 5, .28f, heart, pet, .5f, e.range(0, 3)); if (!lod && i < 2) hip(k, at + V3{e.range(-.3f, .3f), e.range(-.2f, .2f), -e.range(.2f, .6f)}, {e.range(-.3f, .3f), 0, -1}, .035f, hex(0x8a3a12), hex(0xe08a2a)); } }
	laub.wachse(g, lod, 4310u + uint32_t(v) * 7u, kLaub[v], .56f, 82, 48, 11);
}
static void brombeere(int v, int lod, Geo& g) { // Brombeere: Bogenranken, die sich selbst wieder einwurzeln; schwarze Beeren, rot ueberlaufenes Laub
	Kit k = bench(g, 4351u + uint32_t(v) * 13u); Rng& r = k.rng; Mesh& M = g[Mat::Foliage]; const Col red = hex(0x6a2a2a); const int n = 8 + v;
	for (int i = 0; i < n; ++i) { const float a = kTau * float(i) / float(n) + r.range(-.3f, .3f), L = r.range(1.5f, 2.4f), up = r.range(.8f, 1.5f); const Pts p = wander(r, {std::cos(a) * .12f, std::sin(a) * .12f, -.04f}, {std::cos(a), std::sin(a), up}, L, 6, .08f, {0, 0, -.55f}); Rng e(uint32_t(i * 5 + v) + 13u); if (lod && i % 2) continue;
		Limb o; o.r0 = .026f; o.r1 = .008f; o.seg = 3; o.seed = uint32_t(i); limb(k, Mat::Bark, thin(p, lod ? 2 : 1), o, [&](V3 q, V3) { return mix(hex(0x3a1c22), hex(0x4a5a2a), sat(q.z)); }); if (!lod && i % 3 == 0) thorns(k, 350u + uint32_t(i), p, .026f, .008f, 2.f, .05f, 0);
		const int nl = lod ? 2 : 3; for (int j = 0; j < nl; ++j) { const float t = .25f + .72f * float(j) / float(nl), w = e.range(0, kTau), l = e.range(.20f, .30f) * (lod ? 1.7f : 1.f), rd = e.range(0, .7f); spray(M, along(p, t), {std::cos(w), std::sin(w), .3f}, l, mix(kLeafLo, red, rd * .6f), mix(kLeafHi, red, rd), lod, .5f, 3); if (!lod && j == 1 && i % 3 != 1) for (int b = 0; b < 3; ++b) hip(k, along(p, t) + V3{e.range(-.06f, .06f), e.range(-.06f, .06f), -.03f - .03f * float(b)}, {e.range(-.4f, .4f), e.range(-.4f, .4f), -1}, .022f, hex(0x120a1c), b == 2 ? hex(0x8a2a3a) : hex(0x3c2450)); } }
	Laub laub; laub.add({0, 0, .36f}, {.85f, .80f, .42f}); laub.add({.55f, -.45f, .26f}, {.55f, .5f, .32f}); laub.add({-.5f, .5f, .28f}, {.5f, .55f, .34f}); laub.wachse(g, lod, 4360u + uint32_t(v) * 7u, v == 2 ? hex(0x8a5a3a) : kLaub[v], .44f, 38, 24, 7);
}
static void schirmrose(int v, int lod, Geo& g) { // Schirmrose: ein einzelner Stiel, daran eine Bluete, unter der man im Regen steht
	Kit k = bench(g, 4401u + uint32_t(v) * 13u); Rng& r = k.rng; Mesh& M = g[Mat::Foliage]; const float H = v == 0 ? 1.8f : v == 1 ? 2.4f : 1.35f, BR = v == 0 ? .72f : v == 1 ? .95f : .58f; const Col deep = v == 1 ? hex(0x6c1f3c) : v == 2 ? hex(0xb89a7a) : hex(0xa04064), rim = v == 1 ? hex(0xc8688c) : v == 2 ? hex(0xf0e2cc) : hex(0xeaa0b8);
	const float lx = r.range(.15f, .4f), ly = r.range(-.2f, .2f); const Pts p = wander(r, {0, 0, -.05f}, {lx, ly, 1}, H, 6, .05f, {lx, ly, -.25f}); Limb o; o.r0 = .05f; o.r1 = .024f; o.seg = lod ? 4 : 6; o.root = .5f; o.seed = uint32_t(v); limb(k, Mat::Bark, thin(p, lod ? 2 : 1), o, green); if (!lod) thorns(k, 250u + uint32_t(v), p, .05f, .024f, 6.f, .06f, 0);
	for (int j = 0; j < 4; ++j) { const float t = .18f + .19f * float(j), w = 2.4f * float(j) + r.range(-.4f, .4f), l = r.range(.42f, .6f); if (lod && j % 2) continue; spray(M, along(p, t), {std::cos(w), std::sin(w), .35f}, lod ? l * 1.3f : l, kLeafLo, kLeafHi, lod, .5f); }
	const V3 t = p.back(), ax = norm(V3{lx * 1.6f, ly * 1.6f, .8f}); for (int j = 0; j < 5; ++j) { const float w = kTau * float(j) / 5; const V3 s = across(ax), u = cross(ax, s), e = s * std::cos(w) + u * std::sin(w); if (lod && j % 2) continue; leaf(M, {t - ax * .03f, norm(e - ax * .5f), ax, BR * .5f, BR * .14f, kLeafLo, kLeafHi, 2, .4f, .2f, .4f, .3f, .6f}); } // Kelchblaetter
	bloom(M, 61u + uint32_t(v), t, ax, BR, deep, rim, lod, .6f); if (!lod) disc(M, t + ax * (BR * .2f), ax, BR * .10f, 7, hex(0xb08a2a, .5f), hex(0xe8c860, .6f));
	if (v == 1) { const V3 b = along(p, .62f), e = b + V3{-.25f, .3f, .45f}; strand(M, {b, mix(b, e, .5f) + V3{0, 0, -.03f}, e}, .012f, .008f, hex(0x2a3a1c), .3f, .6f); for (int j = 0; j < 3; ++j) { const float w = kTau * float(j) / 3; leaf(M, {e, V3{std::cos(w) * .25f, std::sin(w) * .25f, 1}, V3{std::cos(w), std::sin(w), 0}, .30f, .20f, deep * .7f, deep, 2, -.7f, .3f, .7f, .5f, .6f, 1.2f}); } } // Knospe
}

// ------------------------------------------------------------------ Bodendecker
static void dornfarn(int v, int lod, Geo& g) { // Dornfarn: Wedel mit harten, gezaehnten Fiedern und purpurner Rippe
	Kit k = bench(g, 4501u + uint32_t(v)); Rng& r = k.rng; Mesh& M = g[Mat::Foliage]; const Col lo = hex(0x14261a), hi = v == 2 ? hex(0x5a6a2c) : hex(0x3c6230), rib = hex(0x4a2038); const int n = 6 + v;
	for (int i = 0; i < n; ++i) { const float a = kTau * float(i) / float(n) + r.range(-.3f, .3f), L = r.range(.6f, .95f), up = r.range(.5f, 1.2f); const V3 d0 = norm(V3{std::cos(a), std::sin(a), up}); const Pts p{{0, 0, 0}, d0 * (L * .5f), d0 * (L * .5f) + norm(V3{std::cos(a), std::sin(a), up * .2f}) * (L * .5f)}; if (lod && i % 2) continue;
		if (lod) { leaf(M, {p[0], d0, {0, 0, 1}, L, L * .34f, lo, hi, 3, -.6f, .2f, .5f, .05f, .5f}); continue; }
		strand(M, p, .006f, .002f, rib, .05f, .5f); const V3 s = across(d0); for (int j = 0; j < 6; ++j) { const float t = .16f + .14f * float(j), w = L * .26f * (1 - t * .7f); V3 d; const V3 at = along(p, t, &d); for (float sd : {-1.f, 1.f}) leaf(M, {at, norm(s * sd + d * .5f), {0, 0, 1}, w, w * .34f, lo, hi, 1, -.2f, .3f, .35f, .1f + .4f * t, .2f + .4f * t, .6f}); } }
}
static void fallobst(int v, int lod, Geo& g) { // Fallobst: Hagebutten gross wie Aepfel, was die Riesen fallen lassen; manche schon weinrot und weich
	Kit k = bench(g, 4551u + uint32_t(v)); Rng& r = k.rng; Mesh& M = g[Mat::Foliage]; const int n = 6 + v;
	for (int i = 0; i < n; ++i) { const float a = 2.4f * float(i) + r.range(-.4f, .4f), d = .65f * std::sqrt((float(i) + .4f) / float(n)), R = r.range(.05f, .09f), old = r.f(); if (lod && i % 2) continue; const Col c0 = mix(hex(0xb4561a), hex(0x5a1c2a), old), c1 = mix(hex(0xe8983a), hex(0x8a3040), old); const V3 c{std::cos(a) * d, std::sin(a) * d, -R * .15f};
		mound(k, Mat::Glaze, c, {R, R, R * 1.25f}, lod ? 5 : 7, lod ? 1 : 2, [&](V3 q, V3 nn) { Col x = mix(c0, c1, sat(.3f + .7f * nn.z)); x.a = sat(.5f + (q.z - c.z) / R); return x; }, uint32_t(i) + 3u, .04f, 0); if (!lod) star(M, c + V3{0, 0, R * 1.22f}, {.1f, 0, 1}, R * .5f, 5, .5f, hex(0x2a2414), hex(0x4a3a1c), .1f, a); }
	for (int i = 0; i < 4; ++i) { const float a = r.range(0, kTau), d = r.range(.2f, .8f), w = r.range(0, kTau); if (lod && i % 2) continue; leaf(M, {{std::cos(a) * d, std::sin(a) * d, .012f}, {std::cos(w), std::sin(w), .05f}, {0, 0, 1}, .14f, .09f, hex(0x4a3a1c), hex(0x8a6a2c), 2, .2f, .2f, .5f, 0, .05f, 1.3f}); } // welkes Laub
}
static void rosenteppich(int v, int lod, Geo& g) { // abgefallene Bluetenblaetter, vom Wind zu einem Teppich geweht, dazwischen eine kriechende Rose
	Kit k = bench(g, 4601u + uint32_t(v)); Rng& r = k.rng; Mesh& M = g[Mat::Foliage]; const Col p0 = v == 1 ? hex(0xd8c4b4) : v == 2 ? hex(0x7a2a48) : hex(0xc46a8c), p1 = v == 1 ? hex(0xf0e6da) : v == 2 ? hex(0xb85a7c) : hex(0xeab0c4);
	for (int i = 0; i < 26; ++i) { const float a = r.range(0, kTau), d = .95f * std::sqrt(r.f()), w = r.range(0, kTau), L = r.range(.05f, .09f), cu = r.range(.1f, .8f), tn = r.f(); if (lod && i % 3) continue; leaf(M, {{std::cos(a) * d, std::sin(a) * d, .012f}, {std::cos(w), std::sin(w), .08f}, {0, 0, 1}, lod ? L * 2.2f : L, (lod ? L * 2.2f : L) * .8f, mix(p0, p1, tn * .5f), mix(p0, p1, tn), 2, cu, .2f, .6f, 0, .08f, 1.8f}); }
	for (int i = 0; i < 2; ++i) { const float a = r.range(0, kTau), d = r.range(.2f, .6f); const V3 c{std::cos(a) * d, std::sin(a) * d, .07f}; if (lod && i) continue; for (int j = 0; j < 3; ++j) { const float w = 2.1f * float(j) + a; leaf(M, {c - V3{0, 0, .05f}, {std::cos(w), std::sin(w), .25f}, {0, 0, 1}, .13f, .08f, kLeafLo, kLeafHi, 2, -.3f, .25f, .5f, 0, .2f, 1.3f}); } star(M, c, {.1f, .1f, 1}, lod ? .09f : .06f, 5, .3f, hex(0xd8b450), p1, .3f, a); }
}
static void taubnessel(int v, int lod, Geo& g) { // Taubnessel: gezaehnte Blaetter in Stockwerken, obenauf purpurne Lippen; steht, wo es unter den Rosen dunkel ist
	Kit k = bench(g, 4651u + uint32_t(v)); Rng& r = k.rng; Mesh& M = g[Mat::Foliage]; const Col lo = hex(0x16281a), hi = hex(0x466a30), f0 = v == 1 ? hex(0xd8d0c0) : hex(0x7a3a8a), f1 = v == 1 ? hex(0xf0ece0) : hex(0xc88ad0); const int n = 5 + v;
	for (int i = 0; i < n; ++i) { const float a = 2.4f * float(i) + r.range(-.4f, .4f), d = i ? r.range(.08f, .30f) : 0.f, H = r.range(.26f, .48f), lx = r.range(-.06f, .06f), ly = r.range(-.06f, .06f); const V3 b{std::cos(a) * d, std::sin(a) * d, 0}, t = b + V3{lx, ly, H}; if (lod && i % 2) continue; strand(M, {b, t}, .005f, .003f, mix(lo, hi, .4f), .05f, .6f);
		const int nl = lod ? 1 : 3; for (int j = 0; j < nl; ++j) { const float u = .30f + .28f * float(j), w = a + 1.57f * float(j), l = .11f * (1.15f - .3f * u) * (lod ? 2.f : 1.f); for (float sd : {0.f, kPi}) leaf(M, {mix(b, t, u), {std::cos(w + sd), std::sin(w + sd), .2f}, {0, 0, 1}, l, l * .62f, lo, hi, 2, -.4f, .25f, .45f, u * .4f, u * .6f, 1.2f}); }
		star(M, t, {lx, ly, 1}, lod ? .07f : .045f, lod ? 4 : 6, .5f, f0, f1, .6f, a); }
}
static void schlinge(int v, int lod, Geo& g) { // Schlingdorn: Ranken, die flach ueber den Boden laufen und in Boegen wieder aufsteigen; wer nicht hinsieht, bleibt haengen
	Kit k = bench(g, 4701u + uint32_t(v)); Rng& r = k.rng; Mesh& M = g[Mat::Foliage]; const int n = 3 + (v == 1);
	for (int i = 0; i < n; ++i) { const float a = kTau * float(i) / float(n) + r.range(-.4f, .4f), L = r.range(1.1f, 1.7f), bow = r.range(.18f, .34f), ph = r.range(0, kTau), sw = r.range(.15f, .3f); Pts p; const int m = 8; for (int j = 0; j <= m; ++j) { const float t = float(j) / float(m), x = L * t, y = sw * std::sin(t * 5 + ph); p.push_back({std::cos(a) * x - std::sin(a) * y, std::sin(a) * x + std::cos(a) * y, -.03f + bow * std::fabs(std::sin(t * kPi * (v == 2 ? 3.f : 2.f)))}); }
		Rng e(uint32_t(i * 3 + v) + 19u); if (lod && i % 2) continue; Limb o; o.r0 = .024f; o.r1 = .010f; o.seg = 3; o.seed = uint32_t(i); limb(k, Mat::Bark, thin(p, lod ? 2 : 1), o, [&](V3 q, V3) { return mix(hex(0x2c1c1c), hex(0x4a4a26), sat(q.z * 3)); }); if (!lod) thorns(k, 200u + uint32_t(i), p, .024f, .010f, 3.f, .05f, 0);
		const int nl = lod ? 2 : 3; for (int j = 0; j < nl; ++j) { const float t = .2f + .75f * float(j) / float(nl), w = e.range(0, kTau), l = e.range(.14f, .2f) * (lod ? 1.6f : 1.f); spray(M, along(p, t), {std::cos(w), std::sin(w), .5f}, l, kLeafLo, mix(kLeafHi, hex(0x6a2a2a), e.range(0, .5f)), lod, .4f, 3); } }
}

// ------------------------------------------------------------------ Fels
static void dornfels(int v, int lod, Geo& g) { // bemooster Block, den eine Ranke umklammert haelt
	Kit k = bench(g, 4801u + uint32_t(v) * 7u); Rng& r = k.rng; const V3 h = v == 0 ? V3{1.5f, 1.2f, 1.1f} : v == 1 ? V3{2.2f, 1.5f, .85f} : V3{1.1f, 1.f, 1.9f};
	Poly q = Poly::box({-h.x, -h.y, -.6f}, {h.x, h.y, h.z}); { Rng e(uint32_t(v) + 3u); q.chip(e, 12, h.x * .55f, -.2f); } q.move({{0, 0, 0}, qYaw(float(v) * .8f) * Quat::axis({1, .3f, 0}, .08f)}); solid(k, Mat::Rock, q); if (!lod) { Rng ch(7u); q.chamfer(ch, .06f, .7f); } put(k, Mat::Leather, q, stone); cover(k, Mat::Leather, q, .10f, .85f, lod ? 6 : 10, lod ? 1 : 3, moss, uint32_t(v) + 5u, .35f);
	Poly s = Poly::box({-h.x * .4f, -h.y * .4f, -.3f}, {h.x * .4f, h.y * .4f, h.z * .36f}); { Rng e(uint32_t(v) + 9u); s.chip(e, 8, h.x * .25f, -.2f); } s.move({{h.x * 1.05f, -h.y * .5f, 0}, qYaw(1.f + float(v))}); put(k, Mat::Leather, s, stone);
	const float ph = r.range(0, kTau), R0 = r.range(.07f, .10f); Pts p; const int n = 10; for (int i = 0; i <= n; ++i) { const float t = float(i) / float(n), w = kPi * t; const V3 d{std::cos(ph), std::sin(ph), 0}; p.push_back(d * (-std::cos(w) * (h.x + .25f)) + V3{-d.y, d.x, 0} * (.3f * std::sin(t * 7)) + V3{0, 0, -.2f + (h.z + .32f) * std::pow(std::max(0.f, std::sin(w)), .6f)}); }
	Limb o; o.r0 = R0; o.r1 = R0 * .5f; o.seg = lod ? 4 : 6; o.root = .6f; o.lump = .2f; o.ribs = 4; o.flute = .15f; o.seed = uint32_t(v); limb(k, Mat::Bark, thin(p, lod ? 2 : 1), o, wood); thorns(k, 800u + uint32_t(v), p, R0, R0 * .5f, 3.f, .13f, lod);
	if (!lod) for (int i = 0; i < 4; ++i) spray(g[Mat::Foliage], along(p, .2f + .2f * float(i)), {std::cos(ph + 1.5f + float(i)), std::sin(ph + 1.5f + float(i)), .6f}, .26f, kLeafLo, kLeafHi, 0, .4f);
}
static void rippe(int v, int lod, Geo& g) { // Schieferrippe: Platten, die schraeg aus dem Waldboden stehen, alle nach derselben Seite geneigt
	Kit k = bench(g, 4851u + uint32_t(v) * 7u); Rng& r = k.rng; const int n = 4 + v; const float tilt = v == 1 ? .55f : .32f;
	for (int i = 0; i < n; ++i) { const float L = r.range(.8f, 1.7f), T = r.range(.14f, .26f), H = r.range(1.1f, 2.6f) * (v == 2 ? 1.3f : 1.f), y = (float(i) - float(n - 1) * .5f) * .62f + r.range(-.1f, .1f), x = r.range(-.6f, .6f), yw = r.range(-.18f, .18f), tl = tilt + r.range(-.08f, .08f); Poly q = Poly::box({-L, -T, -.8f}, {L, T, H}); Rng e(uint32_t(i * 5 + v) + 3u); q.chip(e, 6, L * .5f, .1f); q.move({{x, y, 0}, qYaw(yw) * Quat::axis({1, 0, 0}, tl)}); if (H > 1.5f) solid(k, Mat::Rock, q); if (lod && i % 2 && H < 1.5f) continue; put(k, Mat::Leather, q, slate, {0, 1, 0}); if (!lod && i % 2 == 0) cover(k, Mat::Leather, q, .06f, .8f, 6, 2, moss, uint32_t(i) + 5u, .3f); }
}

// ------------------------------------------------------------------ Wahrzeichen
static void dornkrone(int v, int lod, Geo& g) { // Dornkrone: turmdicke Triebe steigen im Kreis auf, drehen sich ineinander und schliessen sich zur Krone; in ihrer Mitte haengt eine Rose, die leuchtet
	Kit k = bench(g, 4901u + uint32_t(v) * 31u); Rng& r = k.rng; Mesh& M = g[Mat::Foliage]; const int n = v ? 5 : 7; const float R = v ? 5.6f : 6.6f, H = v ? 13.5f : 11.5f; const Col deep = v ? hex(0x74223f) : hex(0xa04064), rim = v ? hex(0xd88aa4) : hex(0xf0b8c8);
	for (int i = 0; i < n; ++i) {
		const float a0 = kTau * float(i) / float(n) + r.range(-.15f, .15f), tw = (v ? -1.f : 1.f) * r.range(1.3f, 1.9f), R0 = r.range(.55f, .78f), ph = r.range(0, kTau); Pts p; const int m = 14; for (int j = 0; j <= m; ++j) { const float t = float(j) / float(m), a = a0 + tw * t * t, rad = R * (1 - smooth(.25f, 1.f, t) * .93f) + .45f * std::sin(t * 9 + ph) * (1 - t); p.push_back({std::cos(a) * rad, std::sin(a) * rad, -.8f + (H + .8f) * std::pow(t, .8f)}); }
		Limb o; o.r0 = R0; o.r1 = R0 * .30f; o.seg = lod ? 6 : 10; o.root = 1.2f; o.ribs = 5; o.flute = .2f; o.twist = tw * 2; o.lump = .22f; o.seed = uint32_t(i) + 3u; limb(k, Mat::Bark, thin(p, lod ? 2 : 1), o, wood); thorns(k, 700u + uint32_t(i), p, R0, R0 * .3f, .8f, .9f, lod);
		solid(k, Mat::Rock, Poly::prism(5, R0 * 1.05f, -.8f, 3.4f).move({{std::cos(a0) * R, std::sin(a0) * R, 0}, Quat{}}));
		for (int j = 0; j < 2; ++j) { const float t = j ? r.range(.55f, .7f) : r.range(.3f, .45f), S = r.range(1.1f, 1.6f), BR = r.range(.6f, .9f); const V3 at = along(p, t), out = norm(V3{at.x, at.y, 0}); clump(k, at + out * .6f + V3{0, 0, .4f}, {S, S, S * .6f}, hex(0x17291b), mix(kLeafLo, kLeafHi, .7f), lod ? 5 : 12, lod ? S : S * .7f, .5f, uint32_t(i * 2 + j) + 11u); if ((i + j) % 2 == 0) bloom(M, uint32_t(i * 2 + j) + 51u, at + out * (.6f + S * .8f) + V3{0, 0, .7f}, out + V3{0, 0, .6f}, BR, deep, rim, lod); }
	}
	const float BR = v ? 2.0f : 2.5f; const Pts st{{0, 0, H - .1f}, {.12f, 0, H - 1.3f}, {0, .1f, H - 2.5f}}; Limb o; o.r0 = .2f; o.r1 = .12f; o.seg = lod ? 4 : 6; o.seed = 9; limb(k, Mat::Bark, st, o, green); const V3 c{0, .1f, H - 2.55f};
	for (int j = 0; j < 5; ++j) { const float w = kTau * float(j) / 5; leaf(M, {c + V3{0, 0, .05f}, V3{std::cos(w), std::sin(w), .2f}, {0, 0, -1}, BR * .55f, BR * .15f, kLeafLo, kLeafHi, 2, .3f, .2f, .4f, .2f, .4f}); }
	bloom(M, 99u, c, {0, 0, -1}, BR, deep, rim, lod, .35f); disc(g[Mat::Crystal], c - V3{0, 0, BR * .22f}, {0, 0, -1}, BR * .16f, 8, hex(0xffe6b0, 1.f), hex(0xf0a8b8, .5f)); disc(g[Mat::Crystal], c - V3{0, 0, BR * .22f}, {0, 0, 1}, BR * .16f, 8, hex(0xffe6b0, 1.f), hex(0xf0a8b8, .5f));
	for (int i = 0; i < 18; ++i) { const float a = r.range(0, kTau), d = 3.2f * std::sqrt(r.f()), w = r.range(0, kTau), L = r.range(.3f, .5f); if (lod && i % 3) continue; leaf(M, {{std::cos(a) * d, std::sin(a) * d, .03f}, {std::cos(w), std::sin(w), .08f}, {0, 0, 1}, L, L * .8f, deep, rim, 2, .5f, .2f, .6f, 0, .08f, 1.8f}); } // was die Rose verliert, liegt darunter
}
} // namespace aether::sculpt::dorn

namespace aether::flora {
void addDorn(std::vector<PlantKind>& l) {
	using namespace sculpt::dorn; const auto T = PlantLayer::Tree, S = PlantLayer::Shrub, R = PlantLayer::Rock, K = PlantLayer::Mark, H = PlantLayer::Herb;
	{ Habit h; h.gefahr = true; h.size = {.85f, 1.25f}; h.lean = .9f; put(l, {"dorn.dornicht", kDorn, 3, 1.6f, .95f, false, false, 340, 0, R}, dornicht, h); }
	{ Habit h; h.skirt = .20f; h.per = 150; h.size = {.8f, 1.25f}; h.wood = {.24f, 1}; h.slope = {0, .7f}; h.lean = .04f; h.way = 3; h.hue = .06f; put(l, {"dorn.rosenriese", kDorn, 3, 5.4f, 14.5f, true, true, 800, 1.5f, T}, rosenriese, h); }
	{ Habit h; h.skirt = .22f; h.under = true; h.per = 60; h.size = {.8f, 1.2f}; h.wood = {.2f, 1}; h.slope = {0, .8f}; h.lean = .1f; h.way = 2.4f; h.hue = .06f; put(l, {"dorn.dornbogen", kDorn, 3, 5.4f, 6.6f, true, true, 600, 0, T}, dornbogen, h); }
	{ Habit h; h.skirt = .40f; h.under = true; h.per = 420; h.size = {.75f, 1.35f}; h.wood = {.08f, 1}; h.slope = {0, 1.4f}; h.lean = .08f; h.way = 1.3f; put(l, {"dorn.schlehdorn", kDorn, 3, 2.8f, 6.2f, true, true, 700, .26f, T}, schlehdorn, h); }
	{ Habit h; h.per = 260; h.size = {.75f, 1.35f}; h.wood = {.08f, 1}; h.slope = {0, 1.3f}; h.patch = .4f; h.grain = 26; h.group = 2; h.under = true; h.skirt = .40f; h.lean = .08f; h.way = 1.f; put(l, {"dorn.jungdorn", kDorn, 3, 1.9f, 6.4f, true, true, 420, .10f, T}, jungdorn, h); }
	{ Habit h; h.per = 420; h.skirt = .26f; h.size = {.75f, 1.25f}; h.wood = {.02f, 1}; h.slope = {0, 1.f}; h.patch = .30f; h.grain = 30; h.wall = 1; h.under = true; h.lean = .15f; h.way = 1.3f; put(l, {"dorn.rankenwand", kDorn, 3, 3.6f, 4.4f, false, true, 420, 0, T}, rankenwand, h); }
	{ Habit h; h.under = true; h.per = 150; h.size = {.8f, 1.25f}; h.wood = {0, 1}; h.slope = {0, .8f}; h.patch = .5f; h.grain = 34; h.wall = 1; h.lean = .2f; h.way = 1.6f; put(l, {"dorn.heckenrose", kDorn, 3, 3.3f, 3.f, false, true, 520, 0, S}, heckenrose, h); }
	{ Habit h; h.under = true; h.per = 560; h.size = {.7f, 1.3f}; h.slope = {0, 1.4f}; h.patch = .3f; h.grain = 20; h.group = 2; h.lean = .3f; h.way = .7f; put(l, {"dorn.brombeere", kDorn, 3, 2.f, 1.3f, false, true, 340, 0, S}, brombeere, h); }
	{ Habit h; h.under = true; h.per = 110; h.size = {.75f, 1.3f}; h.wood = {0, 1}; h.slope = {0, .9f}; h.patch = .5f; h.grain = 26; h.group = 2; h.lean = .1f; put(l, {"dorn.schirmrose", kDorn, 3, 1.f, 2.7f, false, true, 320, 0, S, hex(0xf0a2b8, .12f)}, schirmrose, h); }
	{ Habit h; h.per = 1500; h.size = {.7f, 1.4f}; h.wood = {.12f, 1}; h.slope = {0, 1.6f}; h.patch = .3f; h.grain = 18; h.lean = .5f; put(l, {"dorn.dornfarn", kDorn, 3, .85f, .8f, false, true, 110, 0, H}, dornfarn, h); }
	{ Habit h; h.per = 320; h.size = {.8f, 1.4f}; h.wood = {.3f, 1}; h.slope = {0, .9f}; h.patch = .5f; h.grain = 14; h.lean = .9f; put(l, {"dorn.fallobst", kDorn, 3, .75f, .2f, false, false, 70, 0, H}, fallobst, h); }
	{ Habit h; h.per = 480; h.size = {.8f, 1.5f}; h.slope = {0, 1.f}; h.patch = .6f; h.grain = 18; h.lean = 1; put(l, {"dorn.rosenteppich", kDorn, 3, 1.f, .15f, false, false, 75, 0, H}, rosenteppich, h); }
	{ Habit h; h.per = 1000; h.size = {.75f, 1.4f}; h.slope = {0, 1.6f}; h.patch = .3f; h.grain = 15; h.lean = .5f; put(l, {"dorn.taubnessel", kDorn, 3, .4f, .5f, false, true, 70, 0, H}, taubnessel, h); }
	{ Habit h; h.per = 420; h.size = {.75f, 1.4f}; h.slope = {0, 1.9f}; h.patch = .35f; h.grain = 22; h.lean = .9f; put(l, {"dorn.schlinge", kDorn, 3, 1.8f, .4f, false, false, 100, 0, H}, schlinge, h); }
	{ Habit h; h.per = 26; h.size = {.6f, 2.f}; h.slope = {0, 3.f}; h.lean = .5f; h.sink = .2f; h.group = 3; h.hue = 0; put(l, {"dorn.dornfels", kDorn, 3, 2.6f, 2.4f, true, false, 700, 0, R}, dornfels, h); }
	{ Habit h; h.per = 14; h.size = {.7f, 1.8f}; h.slope = {.06f, 3.f}; h.lean = .3f; h.sink = .2f; h.group = 3; h.hue = 0; put(l, {"dorn.rippe", kDorn, 3, 2.4f, 3.2f, true, false, 700, 0, R}, rippe, h); }
	{ Habit h; h.per = .30f; h.size = {.9f, 1.1f}; h.slope = {0, .16f}; h.lean = 0; h.way = 9; h.hue = 0; put(l, {"dorn.dornkrone", kDorn, 2, 8.f, 14.5f, true, true, 1600, 0, K, hex(0xf0a8b8, .5f)}, dornkrone, h); }
}
} // namespace aether::flora
