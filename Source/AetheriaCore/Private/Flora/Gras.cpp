// Grasmeer: mannshohes Gras in Wellen, einzelne Hutbuchen, Steine der alten Hirten.
// Leitbild ist der Riesenhalm: goldene Horste mit Rispen, in Baendern quer zum Wind (+X). Darueber stehen breit die Hutbuchen, in den Hainen Silberpappeln,
// an den Haengen Weissdorn, Ginster und Felsrippen, damit auch ferne Huegel nicht kahl sind. Farben: Gold, Oliv, Silbergruen, dazu Blau, Weiss und Violett der Blumenwolken.
#include "Grow.h"

namespace aether::flora {
static const V3 kUp{0, 0, 1};
static const Col kGrasLo = hex(0x5e5c2a), kGrasHi = hex(0xb8a452), kRispeLo = hex(0xb09a62), kRispeHi = hex(0xe6d6a0), kSilber = hex(0xd6d2ba), kSilberHi = hex(0xf2eede);
static V3 sideY(V3 o) { return {-o.y, o.x, 0}; }
// Flechten: ockergelbe und blassgruene Flecken, oben mehr als an den Seiten
static const std::function<Col(V3, V3, Col)>& flechte() {
	static const std::function<Col(V3, V3, Col)> f = [](V3 p, V3 n, Col c) { const float top = smooth(-.2f, .8f, n.z), a = vnoise3(p * 2.7f, 91), b = vnoise3(p * 1.9f + V3{7, 3, 1}, 92); Col o = c;
		if (a > .72f - .10f * top) o = mix(c, hex(0x86702c), .7f); else if (b > .70f - .08f * top) o = mix(c, hex(0x7c8670), .6f); else if (b < .30f) o = tone(c, .82f); o.a = c.a; return o; };
	return f;
}
// Halm mit Rispe: nah ein Faecher aus drei schmalen Fahnen, mittel eine
static void rispe(Grow& w, V3 p, float yaw, float H, float bow, Col stem, Col lo, Col hi, float len, float wide) {
	Mesh& M = w[Mat::Grass]; const V3 o = yawDir(yaw); std::vector<V3> L; for (int i = 0; i <= 3; ++i) { const float t = float(i) / 3; L.push_back(p + kUp * (H * t * (1 - .12f * bow * t)) + o * (H * bow * .45f * t * t)); }
	ribbon(M, L, sideY(o), [&](float t) { return mix(.022f, .010f, t) * (w.lod ? 1.7f : 1.f); }, stem, lo, 0, .9f); const V3 d = norm(L[3] - L[2]), q = L[3] - d * (len * .12f), e = norm(d + o * .35f - kUp * .2f), nn = norm(kUp - o * .5f);
	leaf(M, q, e, nn, len, wide, lo, hi, 1, .35f, .45f); if (w.lod) return; leaf(M, q, norm(e + sideY(o) * .22f + kUp * .12f), nn, len * .8f, wide * .8f, lo, tone(hi, 1.06f), 1, .35f, .4f); leaf(M, q, norm(e - sideY(o) * .22f - kUp * .1f), nn, len * .72f, wide * .8f, tone(lo, .92f), hi, 1, .35f, .5f);
}

// ------------------------------------------------------------------ Baeume
// Hutbuche: Weidebaum, kurzer dicker Stamm, die Krone breit wie ein Hut und unten vom Vieh waagrecht gekappt
static void hutbuche(int v, int lod, Geo& out) {
	Grow w(out, lod, 6100u + uint32_t(v) * 37u); Rng& r = w.r; const float H = v == 0 ? 10.5f : v == 1 ? 9.4f : 8.6f, RR = v == 0 ? 5.6f : 5.0f; const int nt = v == 1 ? 2 : 1;
	Hide b; b.lo = hex(0x46463f); b.hi = hex(0x9c988a); b.ribs = 6; b.rib = .09f; b.flare = .9f; b.flareL = 1.3f; b.bump = .06f; b.moss = hex(0x66763a); b.mossLow = 1.3f;
	Hide q = b; q.flare = 0; q.mossLow = 0; q.ribs = 4; Hide dead = q; dead.jag = 2.5f; dead.lo = hex(0x5a564e); dead.hi = hex(0xb8b2a4); std::vector<Ball> B;
	for (int t = 0; t < nt; ++t) { const float g = nt == 2 ? (t ? 1.f : -1.f) : 0.f, zf = H * .26f; const V3 fork{g * 1.0f + r.range(-.2f, .2f), g * .5f + r.range(-.2f, .2f), zf};
		const std::vector<V3> T = bend({{g * .28f, g * .1f, -.5f}, {g * .5f, g * .22f, zf * .5f}, fork}, w.n(6, 3)); limb(w, T, nt == 2 ? .52f : .74f, nt == 2 ? .36f : .52f, w.n(10, 6), b, .9f);
		const int nl = nt == 2 ? 4 : 6;
		for (int i = 0; i < nl; ++i) { const float a = (nt == 2 ? (g > 0 ? 0.f : kPi) + (float(i) - 1.5f) * .85f : kTau * float(i) / float(nl)) + r.range(-.25f, .25f), l = RR * r.range(.72f, .95f), rise = r.range(.28f, .48f), R = r.range(2.3f, 2.9f) * RR / 5.6f, a2 = r.range(.5f, 1.1f); const bool bare = v == 2 && std::cos(a) < -.3f;
			const std::vector<V3> L = arc(fork - kUp * .2f, yawDir(a) * std::cos(rise) + kUp * std::sin(rise), l * (bare ? .62f : 1.f), -.08f, .10f, r, w.n(6, 3)); limb(w, L, .30f, bare ? .05f : .11f, w.n(7, 4), bare ? dead : q);
			if (bare) { if (w.fine()) limb(w, bend({along(L, .6f), along(L, .6f) + yawDir(a + a2) * .7f + kUp * .5f, along(L, .6f) + yawDir(a + a2) * 1.2f + kUp * 1.1f}, 3), .08f, .025f, 4, dead); continue; } B.push_back({L.back() + kUp * (R * .1f), {R, R, R * .52f}}); }
		B.push_back({V3{fork.x * .6f + (v == 2 ? 1.2f : 0.f), fork.y * .6f, H * .67f}, {RR * (nt == 2 ? .52f : .64f), RR * (nt == 2 ? .52f : .64f), H * .30f}}); }
	Leafage L; L.core = hex(0x35491f); L.lo = hex(0x38541f); L.hi = hex(0x7d9a42); L.body = lod ? .66f : .48f; L.card = 1.35f; L.slim = .7f; L.leafL = .42f; L.leafSlim = .55f; L.leaves = 5; L.flat = .85f; L.sway = .5f; L.hang = .1f; foliage(w, B, L, w.n(440, 180), w.n(200, 30));
}
// Silberpappel: schlanke Saeule, das Laub zeigt im Wind die helle Unterseite; steht in Hainen
static void silberpappel(int v, int lod, Geo& out) {
	Grow w(out, lod, 6200u + uint32_t(v) * 37u); Rng& r = w.r; const float H = v == 0 ? 15.f : v == 1 ? 12.5f : 17.5f, wide = v == 1 ? 1.25f : 1.f;
	Hide b; b.lo = hex(0x4c4e46); b.hi = hex(0xb0ae9e); b.ribs = 5; b.rib = .08f; b.flare = .5f; b.flareL = 1; b.bump = .08f;
	const std::vector<V3> T = bend({{0, 0, -.5f}, {r.range(-.25f, .25f), r.range(-.25f, .25f), H * .4f}, {.5f + r.range(-.2f, .2f), r.range(-.2f, .2f), H * .93f}}, w.n(9, 4)); limb(w, T, .44f, .07f, w.n(8, 5), b, .8f);
	std::vector<Ball> B; const int nb = 8; for (int i = 0; i < nb; ++i) { const float f = float(i) / float(nb - 1), t = mix(.26f, .95f, f), R = H * .12f * wide * std::pow(std::max(0.f, std::sin(kPi * mix(.16f, .90f, f))), .6f) * r.range(.94f, 1.06f), a = r.range(0, kTau); const V3 c = along(T, t) + yawDir(a) * (R * .15f); if (i < 3) limb(w, {along(T, t - .08f), c + yawDir(a) * (R * .5f)}, .07f, .03f, w.n(4, 3), b); B.push_back({c, {R, R, H * .085f}}); }
	Leafage L; L.core = hex(0x47603a); L.lo = hex(0x4c683a); L.hi = hex(0xa3b872); L.card = .72f; L.slim = .7f; L.leafL = .34f; L.leafSlim = .6f; L.leaves = 5; L.sway = .85f; L.body = lod ? .74f : .60f; foliage(w, B, L, w.n(400, 160), w.n(170, 26));
}
// Weissdorn: knorrig, vom Wind zur Fahne gekaemmt; im Fruehjahr weiss, sonst mit dunklen Fruechten
static void weissdorn(int v, int lod, Geo& out) {
	Grow w(out, lod, 6300u + uint32_t(v) * 37u); Rng& r = w.r; Mesh& M = w[Mat::Foliage]; const float H = v == 0 ? 4.2f : v == 1 ? 3.4f : 4.9f, lean = v == 0 ? 2.0f : v == 1 ? 2.8f : 1.6f;
	Hide b; b.lo = hex(0x2c2620); b.hi = hex(0x726658); b.ribs = 5; b.rib = .22f; b.twist = 1.2f; b.flare = .7f; b.flareL = .5f; b.bump = .16f;
	const std::vector<V3> T = bend({{0, 0, -.3f}, {.15f, r.range(-.2f, .2f), H * .3f}, {lean * .45f, r.range(-.35f, .35f), H * .6f}, {lean, 0, H * .8f}}, w.n(8, 4)); limb(w, T, .25f, .09f, w.n(8, 5), b, .9f);
	std::vector<Ball> B; const int nb = v == 2 ? 5 : 4; for (int i = 0; i < nb; ++i) { const float R = (1.35f - .15f * float(i)) * r.range(.9f, 1.1f) * (v == 1 ? .88f : 1.f); const V3 c = T.back() + V3{.3f + 1.0f * float(i), r.range(-.55f, .55f), .25f - .13f * float(i)}; if (i) limb(w, {along(T, .78f), c - V3{.3f, 0, R * .2f}}, .06f, .03f, w.n(4, 3), b); B.push_back({c, {R, R * .9f, R * .56f}}); }
	Leafage L; L.core = hex(0x384c24); L.body = lod ? .62f : .46f; L.lo = hex(0x3a5426); L.hi = hex(0x7c9a40); L.card = .72f; L.slim = .6f; L.leafL = .25f; L.leafSlim = .6f; L.leaves = 5; L.flat = .4f; L.sway = .5f; foliage(w, B, L, w.n(170, 76), w.n(70, 10));
	Rng d(w.seed * 131u + 5u); const int nf = v == 1 ? 40 : 76; const Col f0 = v == 1 ? hex(0x4a161c) : hex(0xc4c0b0), f1 = v == 1 ? hex(0x8a2c34) : hex(0xf6f2e6);
	for (int i = 0; i < nf; ++i) { const Ball& q = B[d.next() % B.size()]; const V3 o = norm(V3{d.range(-1, 1), d.range(-1, 1), d.range(-.2f, 1)}); const float s = (v == 1 ? .05f : .075f) * d.range(.8f, 1.2f); if (w.lod && i % 3) continue; berry(M, q.c + V3{o.x * q.r.x, o.y * q.r.y, o.z * q.r.z} * 1.02f, s * (w.lod ? 2.0f : 1.f), f0, f1, .5f); }
}

// Feldhecke: Schlehe, Hasel und Rose durcheinander, laengs gewachsen (+X); die Hirten haben sie als Zaun gelegt, das Vieh hat sie rund gefressen
static void feldhecke(int v, int lod, Geo& out) {
	Grow w(out, lod, 6330u + uint32_t(v) * 37u); Rng& r = w.r; Mesh& M = w[Mat::Foliage]; std::vector<Ball> B; const float H = v == 1 ? 2.3f : 1.8f; const int n = 7; Hide b; b.lo = hex(0x2c2620); b.hi = hex(0x726658); b.ribs = 2;
	for (int i = 0; i < n; ++i) { const float x = mix(-2.2f, 2.2f, float(i) / float(n - 1)) + r.range(-.2f, .2f), y = r.range(-.35f, .35f), h = H * r.range(.42f, .72f), R = r.range(.72f, .98f); B.push_back({{x, y, h}, {R, R * .85f, h * .62f}}); if (w.fine() && i % 2 == 0) limb(w, {{x * .9f, y, -.1f}, {x, y, h}}, .05f, .02f, 3, b); }
	Leafage L; L.core = v == 2 ? hex(0x4a4c2a) : hex(0x3c5028); L.lo = hex(0x3b5524); L.hi = v == 0 ? hex(0x88a04a) : v == 1 ? hex(0x7a9446) : hex(0xa69a4c); L.card = .55f; L.slim = .6f; L.leafL = .2f; L.leafSlim = .6f; L.leaves = 4; L.sway = .35f; L.seg = 6; L.rows = 3; L.body = lod ? .62f : .40f; foliage(w, B, L, w.n(170, 66), w.n(44, 0));
	Rng d(w.seed * 131u + 5u); const int nf = 44; for (int i = 0; i < nf; ++i) { const Ball& q = B[d.next() % B.size()]; const V3 o = norm(V3{d.range(-1, 1), d.range(-1, 1), d.range(0, 1)}); if (w.lod && i % 5) continue; const V3 p = q.c + V3{o.x * q.r.x, o.y * q.r.y, o.z * q.r.z} * 1.05f; if (v == 1) berry(M, p, w.lod ? .10f : .045f, hex(0x1c2440), hex(0x5a6a9a), .3f); else bloom(M, p, o, w.lod ? .16f : .075f, 4, .03f, hex(0xd8c890), hex(0xf6f2e6), .3f, .4f); }
}
// Hasel: vieltriebiger Busch am Rand und im Schatten der Haine
static void hasel(int v, int lod, Geo& out) {
	Grow w(out, lod, 6360u + uint32_t(v) * 37u); Rng& r = w.r; std::vector<Ball> B; Hide b; b.lo = hex(0x3a3026); b.hi = hex(0x8a7a64); b.ribs = 2; const int n = v == 1 ? 8 : 6; const float H = v == 0 ? 2.5f : v == 1 ? 3.1f : 1.8f;
	for (int i = 0; i < n; ++i) { const float a = 2.4f * float(i) + r.range(-.3f, .3f), o = i ? r.range(.25f, .55f) : .06f, l = H * r.range(.7f, 1.f), R = H * r.range(.24f, .32f); const std::vector<V3> T = arc(yawDir(a) * .12f - kUp * .1f, norm(yawDir(a) * o + kUp), l, .10f, .05f, r, w.n(4, 2)); limb(w, T, .035f, .012f, 3, b); B.push_back({along(T, .86f), {R, R, R * .8f}}); if (i % 2) B.push_back({along(T, .45f), {R * .8f, R * .8f, R * .7f}}); }
	Leafage L; L.core = hex(0x40562c); L.lo = hex(0x3f5c28); L.hi = v == 2 ? hex(0x9aa84e) : hex(0x86a24a); L.card = .62f; L.slim = .72f; L.leafL = .24f; L.leafSlim = .8f; L.leaves = 4; L.sway = .5f; L.seg = 6; L.rows = 3; L.body = lod ? .58f : .32f; foliage(w, B, L, w.n(150, 58), w.n(46, 0));
}

// ------------------------------------------------------------------ Straeucher und hohe Stauden
// Riesenhalm: der Horst, der dem Grasmeer den Namen gibt. Mannshoch, golden, die Rispen wehen ueber den Kopf
static void riesenhalm(int v, int lod, Geo& out) {
	Grow w(out, lod, 6400u + uint32_t(v) * 43u); Rng& r = w.r; const float H = v == 0 ? 1.8f : v == 1 ? 2.15f : 1.5f;
	Tuft t; t.n = v == 1 ? 34 : 40; t.L = H; t.W = .075f; t.spread = v == 2 ? .8f : .6f; t.lean = .22f; t.bow = .85f; t.wind = .6f; t.lo = kGrasLo; t.hi = kGrasHi; tuft(w, {0, 0, -.05f}, t, r);
	Tuft u = t; u.n = 24; u.L = H * .55f; u.spread = t.spread * 1.5f; u.lean = .5f; u.lo = hex(0x4c5226); u.hi = hex(0x98964a); tuft(w, {0, 0, -.04f}, u, r); // gruener Kragen am Fuss
	Rng d(w.seed * 131u + 3u); const int ne = v == 1 ? 11 : v == 0 ? 8 : 5; for (int i = 0; i < ne; ++i) { const float a = d.range(-.9f, .9f), q = d.range(0, .45f), h = H * d.range(1.0f, 1.22f), bw = d.range(.3f, .7f), at = d.range(0, kTau); if (w.lod && i % 2) continue; rispe(w, yawDir(at) * q, a, h, bw, tone(kGrasLo, 1.2f), kRispeLo, kRispeHi, w.lod ? .62f : .46f, w.lod ? .13f : .075f); }
}
// Ginster: gruene Ruten, im Fruehsommer gelb ueberschuettet; haelt die Haenge
static void ginster(int v, int lod, Geo& out) {
	Grow w(out, lod, 6500u + uint32_t(v) * 43u); Rng& r = w.r; const int n = v == 1 ? 9 : 7; const float H = v == 0 ? 1.7f : v == 1 ? 2.2f : 1.3f; std::vector<Ball> G, P;
	Hide b; b.lo = hex(0x28381c); b.hi = hex(0x587232); b.ribs = 3; b.rib = .1f;
	for (int i = 0; i < n; ++i) { const float a = kTau * float(i) / float(n) + r.range(-.3f, .3f), l = H * r.range(.75f, 1.1f), o = i ? r.range(.3f, .75f) : .05f, R = l * r.range(.18f, .23f); const std::vector<V3> L = arc(yawDir(a) * .1f, norm(yawDir(a) * o + kUp), l, .08f, .05f, r, w.n(4, 2)); limb(w, L, .03f, .010f, 3, b);
		G.push_back({along(L, .5f), {R * .9f, R * .9f, R * 1.7f}}); if (w.lod && i % 2) continue; /* von weitem traegt jede zweite Rute die Bluete, dafuer groesser */ const float k = w.lod ? 1.3f : 1.f; if (v != 2 || i % 2 == 0) P.push_back({along(L, .86f), V3{R, R, R * 1.3f} * k}); else G.push_back({along(L, .88f), {R * .8f, R * .8f, R}}); }
	Leafage L; L.core = hex(0x2a3c1e); L.lo = hex(0x34501f); L.hi = hex(0x6c8a34); L.card = .5f; L.slim = .18f; L.leafL = .2f; L.leafSlim = .14f; L.leaves = 3; L.sway = .5f; L.seg = 6; L.rows = 3; L.body = .34f; foliage(w, G, L, w.n(76, 23), 0);
	L.core = hex(0x9a7c16); L.lo = hex(0xa88a18); L.hi = hex(0xdcb82c); L.card = .36f; L.slim = .42f; L.body = .30f; foliage(w, P, L, w.n(72, 21), 0);
}
// Eselsdistel: uebermannshoch, silbergrau, stachlig, mit violetten Koepfen
static void eselsdistel(int v, int lod, Geo& out) {
	Grow w(out, lod, 6600u + uint32_t(v) * 43u); Rng& r = w.r; Mesh& M = w[Mat::Foliage]; const float H = v == 0 ? 1.8f : v == 1 ? 2.3f : 1.4f; const Col lo = hex(0x4a5e4a), hi = hex(0x9cae94), v0 = hex(0x5c347c), v1 = hex(0xa878c8); const int ns = v == 1 ? 3 : 2;
	auto head = [&](V3 p, V3 up, float s, uint32_t seed) { blob(M, p, {.075f * s, .075f * s, .085f * s}, w.n(6, 4), w.n(4, 3), seed, tone(lo, .8f), hi, .2f, .5f); bloom(M, p + up * (.07f * s), up, .11f * s, w.n(7, 5), .72f, v0, v1, .6f, .3f); };
	for (int s = 0; s < ns; ++s) { const float a0 = kTau * float(s) / float(ns) + r.range(-.5f, .5f), h = H * (s ? r.range(.7f, .9f) : 1.f); const V3 o = yawDir(a0), top = o * (h * .18f) + kUp * h; const std::vector<V3> L = bend({o * .05f, o * (h * .05f) + kUp * (h * .5f), top}, w.n(4, 2)); stalk(M, L, .032f, .016f, lo, hi, .05f, .5f, w.n(4, 3));
		const int nl = w.n(5, 3); for (int i = 0; i < nl; ++i) { const float t = .08f + .78f * float(i) / float(nl), a = a0 + float(i) * 2.4f, len = (.6f - .38f * t) * H / 1.8f; const V3 e = yawDir(a), dd = norm(e + kUp * (.2f + .6f * t)), nn = norm(kUp - e * .4f); if (w.lod) leaf(M, along(L, t), dd, nn, len * 1.1f, len * .5f, lo, hi, .4f, .2f, .3f); else jagLeaf(M, along(L, t), dd, nn, len, len * .42f, 4, lo, hi, .4f, .4f, .7f); }
		head(top, norm(kUp + o * .2f), 1, uint32_t(s)); for (int i = 0; i < 2; ++i) { const float t = .62f + .16f * float(i), a = a0 + 1.9f + 2.6f * float(i), l = r.range(.18f, .32f); const V3 q = along(L, t), e = q + yawDir(a) * (l * .7f) + kUp * l; if (w.lod && i) continue; stalk(M, {q, mix(q, e, .5f) + yawDir(a) * .04f, e}, .014f, .010f, lo, hi, .3f, .6f, 2); head(e, norm(kUp + yawDir(a) * .3f), .75f, uint32_t(s * 3 + i + 5)); } }
	for (int i = 0; i < w.n(4, 3); ++i) { const float a = float(i) * (w.lod ? 2.1f : 1.6f) + r.range(-.2f, .2f), len = r.range(.4f, .6f) * H / 1.8f; const V3 e = yawDir(a); if (w.lod) leaf(M, e * .05f, norm(e + kUp * .25f), kUp, len * 1.1f, len * .5f, lo, hi, .2f, .2f, .3f); else jagLeaf(M, e * .05f, norm(e + kUp * .25f), kUp, len, len * .45f, 4, lo, hi, .2f, .5f, .7f); } // Rosette am Boden
}

// ------------------------------------------------------------------ Boden
// Blumenwolke: viele Blueten auf duennen Stielen, die als Fleck einer Farbe im Gras stehen. art 0 Kornblume, 1 Margerite, 2 Wiesensalbei
static void wolke(int art, int v, int lod, Geo& out) {
	Grow w(out, lod, 6700u + uint32_t(art) * 101u + uint32_t(v) * 47u); Rng& r = w.r; Mesh& M = w[Mat::Foliage]; const int n = v == 0 ? 14 : v == 1 ? 10 : 18; const float R = v == 2 ? .95f : .75f, S = w.lod ? 1.8f : 1.f; const Col s0 = hex(0x4a5a2a), s1 = hex(0x8a9a4a);
	for (int i = 0; i < n; ++i) { const float a = float(i) * 2.39996f + r.range(-.4f, .4f), q = std::sqrt((float(i) + .4f) / float(n)) * R, h = art == 1 ? r.range(.5f, .8f) : art == 0 ? r.range(.6f, .95f) : r.range(.55f, .9f), tl = r.range(-.25f, .25f), k = r.range(.85f, 1.15f), ya = r.range(0, kTau); const V3 p = yawDir(a) * q, top = p + kUp * h + V3{.12f * h, tl * h * .3f, 0}, up = norm(kUp + yawDir(ya) * .35f); if (w.lod && i % 2) continue;
		stalk(M, {p, mix(p, top, .5f) + V3{0, tl * .05f, 0}, top}, .007f * S, .005f * S, s0, s1, .1f, .8f, 2);
		if (art == 0) bloom(M, top, up, .075f * S, w.n(8, 5), .35f, tone(hex(0x2a3c92), k), tone(hex(0x6484dc), k), .8f, .5f);
		else if (art == 1) { bloom(M, top, up, .09f * S, w.n(7, 5), .12f, hex(0xd4d0c0), tone(hex(0xf4f0e4), k), .8f, .45f); disc(M, top + up * .012f, up, .03f * S, .5f, w.n(5, 4), hex(0xdcae2c), hex(0xb4841c), .8f); }
		else { const V3 d = norm(top - p); spray(M, top - d * (.16f * S), d, yawDir(ya), .30f * S, .075f * S, tone(hex(0x48327e), k), tone(hex(0x9674cc), k), .8f, .1f, 1); if (w.fine()) spray(M, top - d * .16f, d, yawDir(ya + 1.6f), .28f, .065f, tone(hex(0x48327e), k), tone(hex(0x9674cc), k), .8f, .1f, 1); } }
	if (w.fine()) for (int i = 0; i < 5; ++i) { const float a = float(i) * 1.3f, l = r.range(.14f, .24f); const V3 e = yawDir(a); leaf(M, e * (R * .3f), norm(e + kUp * .8f), norm(kUp - e * .5f), l, l * .4f, s0, s1, .4f, .3f, .3f); }
}
static void kornblume(int v, int lod, Geo& out) { wolke(0, v, lod, out); }
static void margerite(int v, int lod, Geo& out) { wolke(1, v, lod, out); }
static void wiesensalbei(int v, int lod, Geo& out) { wolke(2, v, lod, out); }
// Federgras: niedriger Horst, darueber lange silberne Grannen, die im Wind liegen
static void federgras(int v, int lod, Geo& out) {
	Grow w(out, lod, 6800u + uint32_t(v) * 47u); Rng& r = w.r; Tuft t; t.n = v == 2 ? 9 : 12; t.L = v == 1 ? .75f : .55f; t.W = .02f; t.spread = .13f; t.lean = .22f; t.bow = 1.0f; t.wind = .6f; t.lo = kGrasLo; t.hi = kGrasHi; tuft(w, {0, 0, -.02f}, t, r);
	const int na = v == 0 ? 4 : 6; for (int i = 0; i < na; ++i) { const float a = r.range(-.7f, .7f), h = t.L * r.range(1.3f, 1.8f), bw = r.range(.7f, 1.2f), at = r.range(0, kTau); if (w.lod && i % 2) continue; rispe(w, yawDir(at) * .05f, a, h, bw, kGrasHi, kSilber, kSilberHi, w.lod ? .55f : .40f, w.lod ? .06f : .035f); }
}
// Wiesenhalm: hueftehohes Gras zwischen den Horsten, damit nirgends kurzer Rasen offen liegt
static void wiesenhalm(int v, int lod, Geo& out) {
	Grow w(out, lod, 6850u + uint32_t(v) * 47u); Rng& r = w.r; Tuft t; t.n = v == 2 ? 14 : 18; t.L = v == 0 ? .85f : v == 1 ? 1.1f : .7f; t.W = .034f; t.spread = .34f; t.lean = .25f; t.bow = .95f; t.wind = .6f; t.lo = v == 2 ? hex(0x4c5226) : kGrasLo; t.hi = v == 2 ? hex(0x98964a) : kGrasHi; tuft(w, {0, 0, -.03f}, t, r);
	for (int i = 0; i < 3; ++i) { const float a = r.range(-.8f, .8f), h = t.L * r.range(1.05f, 1.3f), bw = r.range(.3f, .7f), at = r.range(0, kTau); if (v == 2 || (w.lod && i)) continue; rispe(w, yawDir(at) * .12f, a, h, bw, tone(kGrasLo, 1.2f), kRispeLo, kRispeHi, w.lod ? .4f : .28f, w.lod ? .08f : .05f); }
}
// Erdhuegel: Ameisen und Maulwuerfe werfen sie auf, das Gras waechst schon wieder darueber
static void erdhuegel(int v, int lod, Geo& out) {
	Grow w(out, lod, 6900u + uint32_t(v) * 47u); Rng& r = w.r; Mesh& P = w[Mat::Plaster]; const float R = v == 0 ? .45f : v == 1 ? .62f : .36f, h = v == 1 ? .26f : .32f; const Col e0 = hex(0x4a3a28), e1 = hex(0x8a7450);
	blob(P, {0, 0, -.03f}, {R, R * .9f, h}, w.n(9, 6), w.n(5, 3), 690u + uint32_t(v), e0, e1, .3f, 1); if (v == 1) blob(P, {.5f, .3f, -.03f}, {R * .6f, R * .55f, h * .7f}, w.n(8, 5), w.n(4, 3), 695u, e0, e1, .3f, 1);
	for (int i = 0; i < 7; ++i) { const float a = float(i) * 2.39996f, q = R * r.range(.7f, 1.3f), s = r.range(.03f, .06f); if (w.fine()) blob(P, yawDir(a) * q + kUp * (s * .4f), {s, s * .8f, s * .6f}, 5, 3, uint32_t(i), e0, e1, .2f, 1); }
	Tuft t; t.n = 9; t.L = .4f; t.W = .018f; t.spread = .1f; t.bow = 1; t.wind = .5f; t.lo = kGrasLo; t.hi = kGrasHi; tuft(w, {-R * .5f, R * .3f, h * .45f}, t, r); if (v != 2) tuft(w, {R * .4f, -R * .5f, h * .35f}, t, r);
}

// ------------------------------------------------------------------ Fels
// Findling: vom Eis hergetragen, rund, mit Flechten; einer ist vom Frost gespalten
static void findling(int v, int lod, Geo& out) {
	Grow w(out, lod, 7000u + uint32_t(v) * 53u); Rng& r = w.r; Rubble s; s.lo = hex(0x343632); s.hi = hex(0x666660); s.top = hex(0x76756c); s.vary = .10f; s.bevel = .07f; s.paint = &flechte(); float R = 1.7f;
	if (v == 0) pebble(w, {0, 0, .85f}, {1.75f, 1.4f, 1.2f}, 701u, s, w.n(16, 8), w.n(10, 5), .30f);
	else if (v == 1) { R = 1.9f; stone(w, chisel({.95f, 1.25f, 1.15f}, 13, .32f, 711u), Xf{{-.85f, 0, .85f}, Quat::axis({0, 1, 0}, -.14f)}, s); stone(w, chisel({.8f, 1.15f, 1.0f}, 13, .32f, 712u), Xf{{.85f, .1f, .7f}, qYaw(.15f) * Quat::axis({0, 1, 0}, .22f)}, s); Rubble t = s; t.collide = false; stone(w, chisel({.3f, .4f, .22f}, 8, .3f, 713u), Xf{{.1f, -1.5f, .1f}, qYaw(.9f)}, t); }
	else { R = 2.1f; pebble(w, {0, 0, .65f}, {1.45f, 1.2f, .95f}, 721u, s, w.n(15, 8), w.n(9, 5), .30f); Rubble t = s; pebble(w, {1.7f, .6f, .35f}, {.75f, .6f, .5f}, 722u, t, w.n(10, 6), w.n(6, 4), .2f); t.collide = false; pebble(w, {-1.3f, -1.1f, .2f}, {.45f, .4f, .3f}, 723u, t, w.n(8, 5), w.n(5, 3), .2f); }
	if (w.fine()) for (int i = 0; i < 5; ++i) { Tuft t; t.n = 10; t.L = r.range(.5f, .9f); t.W = .024f; t.spread = .14f; t.bow = 1; t.wind = .5f; t.lo = kGrasLo; t.hi = kGrasHi; const float a = float(i) * 1.3f + float(v); tuft(w, yawDir(a) * (R * r.range(.85f, 1.0f)) - kUp * .03f, t, r); }
}
// Steinmann: die Hirten schichten sie an den Wegen auf, damit man im hohen Gras die Richtung nicht verliert
static void steinmann(int v, int lod, Geo& out) {
	Grow w(out, lod, 7100u + uint32_t(v) * 53u); Rng& r = w.r; Rubble s; s.lo = hex(0x403e38); s.hi = hex(0x7a766a); s.top = hex(0x928e80); s.bevel = .04f; s.vary = .16f; s.paint = &flechte(); const int n = v == 0 ? 6 : v == 1 ? 8 : 5; float z = -.1f, R = v == 1 ? .62f : .5f; V3 off;
	for (int i = 0; i < n; ++i) { const float h = r.range(.10f, .17f) * (i ? 1.f : 1.4f), e = r.range(.7f, 1.f), yaw = r.range(0, kTau), tilt = r.range(-.09f, .09f), dx = r.range(-.05f, .05f), dy = r.range(-.05f, .05f), k = r.range(.78f, .9f); Rubble t = s; t.collide = i < 2; stone(w, chisel({R, R * e, h}, 6, .28f, 730u + uint32_t(v * 10 + i), .8f), Xf{{off.x, off.y, z + h}, qYaw(yaw) * Quat::axis({0, 1, 0}, tilt)}, t); z += h * 1.85f; R *= k; off.x += dx; off.y += dy; }
	Rubble t = s; t.collide = false; if (v == 2) stone(w, chisel({.11f, .2f, .36f}, 7, .3f, 745u), Xf{{off.x, off.y, z + .3f}, qYaw(.6f) * Quat::axis({0, 1, 0}, .08f)}, t); // Zeigestein obenauf
	for (int i = 0; i < (v == 1 ? 7 : 3); ++i) { const float a = float(i) * (v == 1 ? .9f : 2.1f) + .4f, q = (v == 1 ? .95f : .75f) * r.range(.9f, 1.1f), sz = r.range(.12f, .2f); if (w.fine()) stone(w, chisel({sz, sz * .8f, sz * .5f}, 6, .3f, 750u + uint32_t(i)), Xf{yawDir(a) * q + kUp * (sz * .3f), qYaw(a * 3)}, t); }
}
// Felsrippe: harte Baenke stehen schraeg aus dem Hang, alle im selben Streichen (+X)
static void felsrippe(int v, int lod, Geo& out) {
	Grow w(out, lod, 7200u + uint32_t(v) * 53u); Rng& r = w.r; Rubble s; s.lo = hex(0x343632); s.hi = hex(0x686860); s.top = hex(0x84827a); s.bevel = .06f; s.paint = &flechte(); const int n = v == 0 ? 4 : v == 1 ? 3 : 5; const float dip = v == 1 ? .5f : .34f;
	for (int i = 0; i < n; ++i) { const float L = r.range(1.3f, 2.5f) * (v == 1 ? 1.2f : 1.f), H = r.range(.8f, 1.5f) * (v == 1 ? 1.4f : 1.f), th = r.range(.17f, .3f), y = (float(i) - float(n - 1) * .5f) * .8f + r.range(-.15f, .15f), x = r.range(-.9f, .9f), yw = r.range(-.12f, .12f), dd = dip + r.range(-.08f, .08f); Rubble t = s; t.collide = i % 2 == 0 || n < 4; stone(w, chisel({L, th, H}, 10, .30f, 760u + uint32_t(v * 10 + i)), Xf{{x, y, H * .42f - .3f}, qYaw(yw) * Quat::axis({1, 0, 0}, dd)}, t); }
	if (w.lod) return; for (int i = 0; i < 4; ++i) { Tuft t; t.n = 10; t.L = r.range(.5f, .85f); t.W = .024f; t.spread = .14f; t.bow = 1; t.wind = .5f; t.lo = kGrasLo; t.hi = kGrasHi; tuft(w, {r.range(-1.8f, 1.8f), (float(i) - 1.5f) * .8f + .4f, -.03f}, t, r); }
}

// ------------------------------------------------------------------ Wahrzeichen
// Hirtenkreis: neun stehende Steine um einen flachen Tisch, einer traegt eine eingeschlagene Spirale. Kein Bau: nur Fels, wie ihn die ersten Hirten aufgerichtet haben
static void hirtenkreis(int v, int lod, Geo& out) {
	Grow w(out, lod, 7300u + uint32_t(v) * 61u); Rng& r = w.r; Rubble s; s.lo = hex(0x383834); s.hi = hex(0x706e68); s.top = hex(0x8a887e); s.bevel = .07f; s.vary = .12f; s.paint = &flechte(); const float R = 7.2f; const int n = 9; const float a0 = .35f, kingH = 2.7f;
	const V3 kp = yawDir(a0) * R, ks = sideY(yawDir(a0)); const std::function<Col(V3, V3, Col)> spiral = [&](V3 p, V3 nn, Col c) { Col o = flechte()(p, nn, c); const float u = dot(p - kp, ks), z = p.z - (kingH * 1.25f), rad = std::sqrt(u * u + z * z), ang = std::atan2(z, u); if (rad < .85f && std::sin(rad * 24.f - ang) > .3f) o = tone(o, .45f); o.a = c.a; return o; };
	for (int i = 0; i < n; ++i) { const float a = a0 + kTau * float(i) / float(n) + (i ? r.range(-.09f, .09f) : 0.f), H = i ? r.range(1.25f, 1.95f) : kingH, wd = i ? r.range(.7f, 1.05f) : 1.25f, th = r.range(.34f, .5f), tilt = r.range(-.1f, .1f), fy = r.range(-.5f, .5f); const bool fallen = v == 1 ? (i == 3 || i == 4 || i == 7) : i == 5; const V3 p = yawDir(a) * R;
		if (fallen) { const V3 d = yawDir(a + 1.2f + fy); stone(w, chisel({H, wd, th}, 11, .3f, 770u + uint32_t(v * 10 + i)), Xf{p + d * (H * .7f) + kUp * (th * .6f), qYaw(a + 1.2f + fy) * Quat::axis({0, 1, 0}, -.07f)}, s); continue; }
		Rubble t = s; if (!i) t.paint = &spiral; stone(w, chisel({th, wd, H}, 11, .3f, 770u + uint32_t(v * 10 + i)), Xf{{p.x, p.y, H - .5f}, qYaw(a) * Quat::axis({0, 1, 0}, i ? tilt : (v ? -.2f : -.04f))}, t); }
	pebble(w, {0, 0, .28f}, {1.5f, 1.15f, .42f}, 790u + uint32_t(v), s, w.n(12, 7), w.n(6, 4), .14f); Rubble t = s; t.collide = false; // Tisch in der Mitte, darauf Gaben aus kleinen Steinen
	for (int i = 0; i < 5; ++i) { const float a = float(i) * 1.4f, sz = r.range(.09f, .16f); if (w.lod && i > 1) continue; pebble(w, yawDir(a) * .55f + kUp * (.66f + sz * .5f), {sz, sz * .85f, sz * .7f}, 795u + uint32_t(i), t, 6, 4, .15f); }
	if (w.lod) return; for (int i = 0; i < 12; ++i) { Tuft g; g.n = 10; g.L = r.range(.5f, .9f); g.W = .024f; g.spread = .14f; g.bow = 1; g.wind = .5f; g.lo = kGrasLo; g.hi = kGrasHi; const float a = a0 + kTau * float(i % n) / float(n) + r.range(-.12f, .12f); tuft(w, yawDir(a) * (R + r.range(-.7f, .7f)) - kUp * .03f, g, r); }
}

void addGras(std::vector<PlantKind>& L) {
	const auto T = PlantLayer::Tree, S = PlantLayer::Shrub, R = PlantLayer::Rock, K = PlantLayer::Mark;
	{ Habit h; h.per = 4; h.size = {.8f, 1.2f}; h.wood = {0, .3f}; h.slope = {0, .35f}; h.group = 3; h.lean = 0; h.way = 4; put(L, {"gras.hutbuche", kGras, 3, 6.5f, 12, true, true, 640, .7f, T}, hutbuche, h); }
	{ Habit h; h.per = 190; h.size = {.7f, 1.1f}; h.wood = {.3f, 1}; h.slope = {0, .5f}; h.lean = 0; h.way = 3; put(L, {"gras.hainbuche", kGras, 3, 5.0f, 12, true, true, 640, .7f, T}, hutbuche, h); }
	{ Habit h; h.per = 60; h.size = {.75f, 1.2f}; h.wood = {.12f, .8f}; h.slope = {0, .45f}; h.lean = 0; h.group = 2; h.way = 3; put(L, {"gras.silberpappel", kGras, 3, 3.0f, 18, true, true, 640, .42f, T}, silberpappel, h); }
	{ Habit h; h.per = 20; h.size = {.7f, 1.05f}; h.wood = {0, .55f}; h.slope = {0, .5f}; h.lean = 0; h.way = 3; h.wall = 1; h.grain = 120; h.saat = 3; put(L, {"gras.pappelreihe", kGras, 3, 3.0f, 18, true, true, 640, .42f, T}, silberpappel, h); }
	{ Habit h; h.per = 85; h.size = {.8f, 1.3f}; h.wood = {0, .7f}; h.slope = {0, .9f}; h.lean = .25f; h.way = 1.4f; h.wall = 1; h.grain = 120; h.saat = 3; h.under = true; put(L, {"gras.feldhecke", kGras, 3, 2.9f, 3.0f, false, true, 420, 0, S}, feldhecke, h); }
	{ Habit h; h.per = 300; h.size = {.7f, 1.3f}; h.wood = {.28f, 1}; h.slope = {0, .8f}; h.lean = .1f; h.way = 1.4f; h.group = 2; h.under = true; put(L, {"gras.hasel", kGras, 3, 1.7f, 3.4f, false, true, 380, 0, S}, hasel, h); }
	{ Habit h; h.per = 16; h.size = {.75f, 1.25f}; h.slope = {.1f, 1.3f}; h.wind = 1; h.lean = .1f; h.way = 2; put(L, {"gras.weissdorn", kGras, 3, 3.0f, 5.2f, true, true, 480, .22f, T}, weissdorn, h); }
	{ Habit h; h.per = 760; h.size = {.75f, 1.3f}; h.slope = {0, 1.1f}; h.patch = .45f; h.grain = 26; h.band = 4; h.wave = .3f; h.wind = .8f; h.lean = .3f; h.way = 1.5f; put(L, {"gras.riesenhalm", kGras, 3, 1.2f, 2.4f, false, true, 240, 0, S}, riesenhalm, h); }
	{ Habit h; h.per = 150; h.size = {.7f, 1.3f}; h.slope = {.1f, 1.5f}; h.patch = .6f; h.grain = 34; h.group = 3; h.lean = .2f; put(L, {"gras.ginster", kGras, 3, 1.4f, 2.3f, false, true, 380, 0, S}, ginster, h); }
	{ Habit h; h.per = 90; h.size = {.7f, 1.3f}; h.slope = {0, .8f}; h.patch = .7f; h.grain = 20; h.group = 2; h.lean = .15f; put(L, {"gras.eselsdistel", kGras, 3, .7f, 2.4f, false, true, 200, 0, S}, eselsdistel, h); }
	{ Habit h; h.per = 13; h.size = {.6f, 1.5f}; h.slope = {0, 1.2f}; h.group = 2; h.sink = .3f; h.lean = .3f; h.hue = 0; put(L, {"gras.findling", kGras, 3, 2.3f, 2.4f, true, false, 520, 0, R}, findling, h); }
	{ Habit h; h.per = 22; h.size = {.8f, 1.25f}; h.slope = {0, .6f}; h.way = -9; h.sink = .05f; h.lean = .1f; h.hue = 0; put(L, {"gras.steinmann", kGras, 3, .8f, 2.0f, true, false, 420, 0, R}, steinmann, h); }
	{ Habit h; h.per = 1.6f; h.size = {.9f, 1.4f}; h.slope = {0, .8f}; h.sink = .05f; h.lean = .1f; h.way = 3; h.hue = 0; put(L, {"gras.hirtenmal", kGras, 3, .8f, 2.0f, true, false, 520, 0, R}, steinmann, h); }
	{ Habit h; h.per = 45; h.size = {.7f, 1.4f}; h.slope = {.2f, 1.8f}; h.patch = .4f; h.grain = 40; h.wind = 1; h.sink = .2f; h.lean = .25f; h.hue = 0; put(L, {"gras.felsrippe", kGras, 3, 3.2f, 2.6f, true, false, 520, 0, R}, felsrippe, h); }
	{ Habit h; h.per = .3f; h.size = {.9f, 1.1f}; h.slope = {0, .16f}; h.lean = .3f; h.way = 3; h.hue = 0; put(L, {"gras.hirtenkreis", kGras, 2, 9.5f, 5.6f, true, false, 640, 0, K}, hirtenkreis, h); }
	{ Habit h; h.per = 560; h.size = {.7f, 1.3f}; h.patch = 1; h.grain = 15; h.lean = .5f; h.slope = {0, .9f}; put(L, {"gras.kornblume", kGras, 3, .8f, 1.0f, false, true, 130}, kornblume, h); }
	{ Habit h; h.per = 560; h.size = {.7f, 1.3f}; h.patch = 1; h.grain = 19; h.lean = .5f; h.slope = {0, .9f}; put(L, {"gras.margerite", kGras, 3, .8f, .9f, false, true, 130}, margerite, h); }
	{ Habit h; h.per = 520; h.size = {.7f, 1.3f}; h.patch = 1; h.grain = 12; h.lean = .5f; h.slope = {0, .9f}; put(L, {"gras.wiesensalbei", kGras, 3, .9f, 1.0f, false, true, 130}, wiesensalbei, h); }
	{ Habit h; h.per = 800; h.size = {.7f, 1.4f}; h.patch = .5f; h.grain = 18; h.band = 3; h.wave = .2f; h.wind = .8f; h.lean = .4f; h.slope = {0, 1.4f}; put(L, {"gras.federgras", kGras, 3, .45f, 1.2f, false, true, 110}, federgras, h); }
	{ Habit h; h.per = 50; h.size = {.7f, 1.4f}; h.patch = .5f; h.grain = 22; h.group = 2; h.lean = .9f; h.slope = {0, .5f}; h.hue = .06f; put(L, {"gras.erdhuegel", kGras, 3, .6f, .4f, false, false, 90}, erdhuegel, h); }
	{ Habit h; h.per = 2050; h.size = {.7f, 1.4f}; h.patch = .1f; h.grain = 20; h.band = 3; h.wave = .25f; h.wind = .8f; h.lean = .4f; h.slope = {0, 1.6f}; put(L, {"gras.wiesenhalm", kGras, 3, .5f, 1.3f, false, true, 100}, wiesenhalm, h); }
}
} // namespace aether::flora
