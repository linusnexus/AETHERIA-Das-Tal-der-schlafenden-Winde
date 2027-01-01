// Versunkene Kueste: alles beugt sich dem Seewind (+X). Schirmkiefern und Tamarisken im Hinterland, Strandhafer auf den Duenen,
// Muscheln, Tang und Treibholz am Strand, Mangroven und Brandungsfelsen im flachen Wasser. Farben: Sand, Silbergruen, Knochenweiss, Rosa.
// Standort «sea»: im Landesinnern liegt der Wasserspiegel bei -60, also z + 60. Strand 69 .. 70.7, Duenen und Hinterland ab 70.6, Sandbaenke .1 .. 2, Pfeilerkoepfe 5 .. 40.
#include "Grow.h"

namespace aether::flora {
static const V3 kUp{0, 0, 1};
static const Col kHalmLo = hex(0x626a42), kHalmHi = hex(0xc6c08c), kStroh = hex(0xd8c890), kBeinLo = hex(0x7d7464), kBeinHi = hex(0xd4ccb8), kTang = hex(0x3a3420), kTangGruen = hex(0x2e3c20);
static V3 sideY(V3 o) { return {-o.y, o.x, 0}; }
static Leafage pine(float size) { Leafage L; L.core = hex(0x2c4630); L.lo = hex(0x2a4630); L.hi = hex(0x5f7f46); L.card = 1.25f * size; L.slim = .55f; L.leafL = .52f * size; L.leafSlim = .16f; L.leaves = 6; L.flat = .30f; L.sway = .45f; L.body = .42f; return L; }
// Halm mit Aehre
static void aehre(Mesh& M, V3 p, float yaw, float H, float bow, Col stem, Col head, float len = .2f) {
	const V3 o = yawDir(yaw); std::vector<V3> L; for (int i = 0; i <= 3; ++i) { const float t = float(i) / 3; L.push_back(p + kUp * (H * t * (1 - .12f * bow * t)) + o * (H * bow * .45f * t * t)); }
	ribbon(M, L, sideY(o), [](float t) { return mix(.016f, .009f, t); }, stem, head, 0, .9f); const V3 d = norm(L[3] - L[2]); leaf(M, L[3] - d * .02f, d, norm(kUp - o * .4f), len, len * .17f, head, tone(head, 1.12f), 1, .3f, .25f);
}

// flaches Band auf dem Boden im Putzstoff: Laubstoff scheint durch und macht Tang orange. Vorderseite zeigt nach oben
static void lappen(Mesh& M, const std::vector<V3>& L, const std::function<float(float)>& width, Col lo, Col hi) {
	const int n = int(L.size()) - 1; const uint32_t o = uint32_t(M.v.size()); for (int i = 0; i <= n; ++i) { const float t = float(i) / float(n); const V3 T = norm(L[size_t(std::min(n, i + 1))] - L[size_t(std::max(0, i - 1))]), s{-T.y, T.x, 0}; const float w = width(t) * .5f; const Col c = alpha(mix(lo, hi, .5f + .5f * std::sin(t * 11)), .9f); M.add({L[size_t(i)] - s * w, kUp, 0, t, c}); M.add({L[size_t(i)] + s * w, kUp, 1, t, c}); }
	for (uint32_t i = 0; i < uint32_t(n); ++i) { const uint32_t q = o + i * 2; M.tri(q + 1, q, q + 2); M.tri(q + 1, q + 2, q + 3); }
}

// ------------------------------------------------------------------ Baeume
// Schirmkiefer: der Stamm lehnt sich mit dem Wind, die Krone ist ein flacher Schirm, der nach Lee auslaeuft
static void schirmkiefer(int v, int lod, Geo& out) {
	Grow w(out, lod, 4100u + uint32_t(v) * 37u); Rng& r = w.r; const float H = v == 0 ? 11.f : v == 1 ? 9.2f : 7.4f, lean = v == 0 ? 1.8f : v == 1 ? 3.0f : 4.2f, side = r.range(-.6f, .6f), k = H / 11.f + .18f;
	Hide b; b.lo = hex(0x33241e); b.hi = hex(0x7c5946); b.ribs = 7; b.rib = .16f; b.flare = .7f; b.flareL = 1.2f; b.bump = .10f; b.twist = .15f;
	const std::vector<V3> T = bend({{0, 0, -.5f}, {lean * .08f, side * .2f, H * .28f}, {lean * .40f, side * .6f, H * .56f}, {lean * .80f, side * .3f, H * .78f}, {lean, 0, H * .88f}}, w.n(12, 6)); limb(w, T, v == 2 ? .40f : .50f, .16f, w.n(10, 6), b, .9f);
	std::vector<Ball> B; const int nb = v == 0 ? 7 : 6; const V3 top = T.back();
	for (int i = 0; i < nb; ++i) { const float a = kTau * float(i) / float(nb) + r.range(-.3f, .3f), lee = .5f + .5f * std::cos(a), l = (1.5f + 1.9f * lee) * r.range(.85f, 1.15f) * k, t = r.range(.80f, .98f), R = (1.45f + .85f * lee) * r.range(.9f, 1.1f) * k;
		const V3 d = norm(yawDir(a) + V3{.35f, 0, 0} + kUp * r.range(.30f, .55f)); const std::vector<V3> L = arc(along(T, t), d, l, -.04f, .10f, r, w.n(5, 2)); limb(w, L, .15f, .05f, w.n(6, 3), b); B.push_back({L.back() + kUp * (R * .12f), {R, R * .92f, R * .36f}}); }
	{ const float R = 2.4f * k; B.push_back({top + V3{.9f, 0, R * .30f}, {R, R * .95f, R * .40f}}); } foliage(w, B, pine(1), w.n(400, 170), w.n(190, 30));
	Hide q = b; q.jag = 3; q.ribs = 3; q.lo = hex(0x4a4640); q.hi = hex(0xa39e92); // tote Aststummel auf der Windseite
	for (int i = 0; i < 3; ++i) { const float t = .45f + .12f * float(i), a = kPi + r.range(-.9f, .9f), l = r.range(.6f, 1.5f); const std::vector<V3> L = arc(along(T, t), yawDir(a) + kUp * .3f, l, .1f, .15f, r, w.n(3, 2)); if (w.lod && i) continue; limb(w, L, .07f, .03f, w.n(5, 3), q); }
}
// Krueppelkiefer: mannshoch, vom Wind zur Fahne gekaemmt; steht an Stufen, auf Duenen und oben auf den Brandungspfeilern
static void krueppelkiefer(int v, int lod, Geo& out) {
	Grow w(out, lod, 4200u + uint32_t(v) * 37u); Rng& r = w.r; const float H = v == 0 ? 3.0f : v == 1 ? 2.3f : 3.7f, lean = v == 0 ? 1.8f : v == 1 ? 2.5f : 1.4f;
	Hide b; b.lo = hex(0x30221c); b.hi = hex(0x775544); b.ribs = 5; b.rib = .2f; b.twist = 1.4f; b.flare = .8f; b.flareL = .5f; b.bump = .14f;
	const std::vector<V3> T = bend({{0, 0, -.3f}, {.1f, r.range(-.15f, .15f), H * .3f}, {lean * .45f, r.range(-.3f, .3f), H * .62f}, {lean, 0, H * .85f}}, w.n(8, 4)); limb(w, T, .20f, .07f, w.n(8, 5), b, .9f);
	std::vector<Ball> B; const int nb = v == 2 ? 4 : 3; for (int i = 0; i < nb; ++i) { const float R = (1.05f - .16f * float(i)) * r.range(.9f, 1.1f) * (v == 1 ? .9f : 1.f); const V3 c = T.back() + V3{.35f + .95f * float(i), r.range(-.45f, .45f), .15f - .16f * float(i)}; if (i) limb(w, {along(T, .8f), c - V3{.3f, 0, R * .2f}}, .05f, .025f, w.n(4, 3), b); B.push_back({c, {R, R * .85f, R * .40f}}); }
	foliage(w, B, pine(.6f), w.n(150, 70), w.n(80, 12));
	Hide q = b; q.jag = 3; q.ribs = 3; q.lo = hex(0x4a4640); q.hi = hex(0xaaa598); { const std::vector<V3> L = arc(along(T, .5f), V3{-.8f, r.range(-.4f, .4f), .6f}, H * .34f, .05f, .14f, r, w.n(3, 2)); limb(w, L, .05f, .02f, w.n(5, 3), q); }
}
// Jungkiefer: buschige Kiefer, bis fast zum Boden beastet; fuellt den Kiefernwald unter den Schirmen
static void jungkiefer(int v, int lod, Geo& out) {
	Grow w(out, lod, 4250u + uint32_t(v) * 37u); Rng& r = w.r; const float H = v == 0 ? 5.6f : v == 1 ? 4.3f : 3.2f, lean = H * r.range(.10f, .20f); Hide b; b.lo = hex(0x33241e); b.hi = hex(0x7c5946); b.ribs = 4; b.flare = .5f; b.flareL = .5f; b.bump = .08f; const std::vector<V3> T = bend({{0, 0, -.3f}, {lean * .25f, r.range(-.1f, .1f), H * .4f}, {lean, 0, H * .96f}}, w.n(6, 3)); limb(w, T, .04f + H * .014f, .018f, w.n(6, 4), b);
	std::vector<Ball> B; const int n = v == 0 ? 13 : v == 1 ? 11 : 9; for (int i = 0; i < n; ++i) { const float t = (float(i) + .4f) / float(n), a = float(i) * 2.39996f + r.range(-.3f, .3f), l = H * .27f * std::pow(1.05f - t, .7f) * r.range(.85f, 1.2f), R = H * .115f * (1.25f - .5f * t); const V3 p = along(T, mix(.16f, .95f, t)), d = norm(yawDir(a) + V3{.25f, 0, .35f + .5f * t}); if (w.fine()) limb(w, {p, p + d * l}, .028f, .012f, 3, b); B.push_back({p + d * l, {R, R, R * .74f}}); }
	Leafage L = pine(.62f); L.flat = 0; L.hang = -.15f; L.body = lod ? .46f : .22f; foliage(w, B, L, w.n(330, 120), w.n(90, 0));
}
// Macchia: hartlaubiges, windgeschorenes Gebuesch in dichten Kissen, dazwischen gelber Ginster
static void macchia(int v, int lod, Geo& out) {
	Grow w(out, lod, 4560u + uint32_t(v) * 43u); Rng& r = w.r; std::vector<Ball> B; const int n = v == 1 ? 8 : 7; for (int i = 0; i < n; ++i) { const float a = kTau * float(i) / float(n - 1) + r.range(-.3f, .3f), q = i ? r.range(.6f, 1.05f) : .1f, R = r.range(.52f, .74f), z = i ? r.range(.42f, .85f) : 1.12f; B.push_back({yawDir(a) * q + V3{.35f * z, 0, z}, {R, R * .95f, R * .78f}}); if (w.fine() && i < 5) { Hide b; b.lo = hex(0x2e2620); b.hi = hex(0x75675a); b.ribs = 2; limb(w, {yawDir(a) * .08f - kUp * .1f, B.back().c - kUp * (R * .2f)}, .035f, .018f, 3, b); } }
	Leafage L; L.core = v == 2 ? hex(0x4a5a34) : hex(0x35492c); L.lo = v == 2 ? hex(0x4e6034) : hex(0x2f4a2c); L.hi = v == 0 ? hex(0x6d8a4c) : v == 1 ? hex(0x7b8f63) : hex(0x93a256); L.card = .44f; L.slim = .55f; L.leafL = .15f; L.leafSlim = .5f; L.leaves = 6; L.sway = .3f; L.seg = 6; L.rows = 3; L.body = lod ? .56f : .34f; foliage(w, B, L, w.n(170, 78), w.n(50, 0));
	if (v == 2) { Rng d(w.seed * 131u + 5u); Mesh& M = w[Mat::Foliage]; for (int i = 0; i < 46; ++i) { const Ball& q = B[d.next() % B.size()]; const V3 o = norm(V3{d.range(-1, 1), d.range(-1, 1), d.range(0, 1)}); if (w.lod && i % 4) continue; bloom(M, q.c + o * q.r * 1.05f, o, w.lod ? .12f : .06f, 4, .03f, hex(0xc89a1c), hex(0xf4d448), .3f, .5f); } }
}
// Mangrove: steht auf einem Korb aus Stelzwurzeln im flachen Wasser, von den Aesten haengen Luftwurzeln
static void mangrove(int v, int lod, Geo& out) {
	Grow w(out, lod, 4300u + uint32_t(v) * 41u); Rng& r = w.r; Mesh& M = w[Mat::Foliage]; const float zc = v == 0 ? 2.5f : v == 1 ? 3.1f : 2.1f, wide = v == 2 ? 1.3f : 1.f; const int nr = v == 0 ? 10 : v == 1 ? 8 : 12;
	Hide b; b.lo = hex(0x2e261e); b.hi = hex(0x83715a); b.ribs = 4; b.rib = .14f; b.bump = .12f; b.moss = hex(0x3a4828); b.mossLow = 1.7f;
	for (int i = 0; i < nr; ++i) { const float a = kTau * float(i) / float(nr) + r.range(-.25f, .25f), R = r.range(1.5f, 3.0f) * wide, bow = r.range(.50f, .70f), tw = r.range(-.4f, .4f), z0 = zc + r.range(-.5f, .7f), fork = r.f(), g = r.f() < .5f ? -1.f : 1.f; const V3 d = yawDir(a), d2 = yawDir(a + tw);
		const std::vector<V3> P = bend({d * .10f + kUp * z0, d * .42f + kUp * (z0 - .15f), d2 * (R * bow) + kUp * (zc * .62f), d2 * (R * .92f) + kUp * (zc * .2f), d2 * (R * 1.02f) - kUp * .5f}, w.n(7, 3)); limb(w, P, .11f, .06f, w.n(5, 3), b); if (i % 3 == 0) solidLimb(out, bend(P, 3), .11f, .07f, 4);
		if (fork < .7f && w.fine()) { const V3 q = P[P.size() / 2], e = yawDir(a + tw + g * .6f); limb(w, bend({q, q + e * (R * .2f) - kUp * (zc * .15f), e * (R * 1.0f) + kUp * (zc * .1f), e * (R * 1.08f) - kUp * .4f}, 4), .06f, .04f, 4, b); } }
	const V2 off{r.range(-.4f, .4f), r.range(-.4f, .4f)}; const float zt = zc + (v == 1 ? 2.4f : 1.7f); const V3 top{off.x, off.y, zt}; Hide st = b; st.ribs = 5; st.mossLow = 0; const std::vector<V3> S = bend({{0, 0, zc - .6f}, {off.x * .4f, off.y * .3f, zc + .6f}, top}, w.n(5, 3)); limb(w, S, .30f, .20f, w.n(8, 5), st); solidLimb(out, bend(S, 3), .28f, .2f, 5); // gleiche Kollision in beiden Stufen
	std::vector<Ball> B; const int nl = v == 2 ? 5 : 4; Rng d(w.seed * 131u + 7u);
	for (int i = 0; i < nl; ++i) { const float a = kTau * float(i) / float(nl) + r.range(-.3f, .3f) + float(v), l = r.range(1.5f, 2.5f) * wide, rise = r.range(.25f, .65f), R = r.range(1.3f, 1.75f); const std::vector<V3> L = arc(top - kUp * .2f, yawDir(a) * std::cos(rise) + kUp * std::sin(rise), l, -.08f, .10f, r, w.n(4, 2)); limb(w, L, .15f, .06f, w.n(5, 3), b); B.push_back({L.back() + kUp * (R * .25f), {R, R, R * .72f}});
		for (int j = 0; j < 3; ++j) { const float u = d.range(.4f, 1.f), zb = d.range(.9f, 1.9f), sx = d.range(-.2f, .2f); const V3 q = along(L, u); if (w.lod && j) continue; stalk(M, {q, q + V3{sx * .5f, 0, (zb - q.z) * .5f}, V3{q.x + sx, q.y, zb}}, .022f, .010f, hex(0x3a3028), hex(0x7a6850), .05f, .6f, w.n(3, 2)); } }
	{ const float R = v == 1 ? 1.5f : 1.8f; B.push_back({top + V3{0, 0, 1.5f}, {R, R, R * .74f}}); if (v == 1) B.push_back({top + V3{.9f, -.6f, 2.9f}, {1.2f, 1.2f, .9f}}); }
	Leafage L; L.core = hex(0x27482a); L.lo = hex(0x22442a); L.hi = hex(0x5c8440); L.body = lod ? .50f : .26f; L.card = 1.0f; L.slim = .8f; L.leafL = .36f; L.leafSlim = .5f; L.leaves = 5; L.hang = .2f; L.flat = 0; L.sway = .5f; foliage(w, B, L, w.n(420, 170), w.n(190, 26));
	if (w.fine()) for (int i = 0; i < 16; ++i) { const float a = d.range(0, kTau), q = d.range(1.2f, 3.8f) * wide, h = d.range(.5f, 1.3f); thorn(w, yawDir(a) * q - kUp * .2f, kUp, h, .04f, b.lo, b.hi); } // Atemwurzeln stechen aus dem Schlick
}

// ------------------------------------------------------------------ Straeucher
// Tamariske: Ruten im Wind, unten federiges Graugruen, an den Enden blassrosa Rispenwolken
static void tamariske(int v, int lod, Geo& out) {
	Grow w(out, lod, 4400u + uint32_t(v) * 43u); Rng& r = w.r; Mesh& M = w[Mat::Foliage]; const int n = v == 1 ? 6 : 7; const float H = v == 0 ? 2.9f : v == 1 ? 3.5f : 2.3f; std::vector<Ball> G, P;
	Hide b; b.lo = hex(0x2e1e1a); b.hi = hex(0x6a4034); b.ribs = 3; b.rib = .1f;
	for (int i = 0; i < n; ++i) { const float a = kTau * float(i) / float(n) + r.range(-.3f, .3f), l = H * r.range(.75f, 1.1f), o = i ? r.range(.25f, .6f) : .05f, R = l * r.range(.17f, .22f); std::vector<V3> L = arc(yawDir(a) * .12f, norm(yawDir(a) * o + V3{.2f, 0, 0} + kUp), l, .20f, .06f, r, w.n(5, 3)); for (size_t j = 0; j < L.size(); ++j) L[j].x += .22f * l * sqr(float(j) / float(L.size() - 1)); limb(w, L, .032f, .010f, 3, b);
		G.push_back({along(L, .58f), {R * 1.0f, R * 1.0f, R * 1.7f}}); const V3 e = norm(L.back() - along(L, .85f)); const float k = w.lod ? 1.3f : 1.f; if (w.lod && i % 2) { /* von weitem traegt jede zweite Rute die Rispe, dafuer groesser */ } else if (v != 2 || i % 2 == 0) P.push_back({along(L, .93f) + e * (R * .3f), V3{R * .8f, R * .7f, R * 1.15f} * k}); else G.push_back({along(L, .9f), {R * .8f, R * .8f, R * .9f}});
		if (w.fine()) spray(M, L.back(), e, norm(kUp * .4f + sideY(yawDir(a))), .45f, .10f, hex(0xa06c84), hex(0xdcaabc), .8f, .2f, 1); }
	Leafage L; L.core = hex(0x3a5040); L.lo = hex(0x4a6650); L.hi = hex(0x90aa88); L.card = .46f; L.slim = .26f; L.leafL = .2f; L.leafSlim = .2f; L.leaves = 4; L.sway = .7f; L.seg = 6; L.rows = 3; L.body = .26f; L.hang = .3f; foliage(w, G, L, w.n(96, 26), 0);
	L.core = hex(0xa87c8e); L.lo = hex(0xa87890); L.hi = hex(0xe0b4c4); L.body = .22f; L.card = .40f; foliage(w, P, L, w.n(64, 21), 0);
}
// Sanddorn: sparrig, silbergruen, voll oranger Beeren
static void sanddorn(int v, int lod, Geo& out) {
	Grow w(out, lod, 4500u + uint32_t(v) * 43u); Rng& r = w.r; Mesh& M = w[Mat::Foliage]; std::vector<Ball> B; const int n = v == 1 ? 7 : 6; const float H = v == 2 ? 1.3f : 1.8f; Hide b; b.lo = hex(0x38322a); b.hi = hex(0x8a8070); b.ribs = 3;
	for (int i = 0; i < n; ++i) { const float a = kTau * float(i) / float(n) + r.range(-.4f, .4f), q = i ? r.range(.45f, .9f) : .1f, R = r.range(.42f, .62f), z = H * r.range(.5f, .9f) * (i ? .85f : 1.1f); const V3 c = yawDir(a) * q + V3{.25f * z, 0, z}; if (i < 4) limb(w, bend({yawDir(a) * .08f - kUp * .1f, yawDir(a) * (q * .4f) + kUp * (z * .5f), c - kUp * (R * .3f)}, w.n(4, 2)), .05f, .025f, w.n(4, 3), b); B.push_back({c, {R, R, R * .8f}}); }
	Leafage L; L.core = hex(0x3c4a38); L.lo = hex(0x50624a); L.hi = hex(0x8a9a76); L.card = .30f; L.slim = .34f; L.leafL = .17f; L.leafSlim = .2f; L.leaves = 5; L.sway = .4f; L.seg = 7; L.rows = 4; L.body = .86f; foliage(w, B, L, w.n(96, 40), w.n(12, 0));
	Rng d(w.seed * 131u + 5u); const int nb = v == 2 ? 14 : 24; for (int i = 0; i < nb; ++i) { const Ball& q = B[d.next() % B.size()]; const V3 o = norm(V3{d.range(-1, 1), d.range(-1, 1), d.range(-.3f, .8f)}); const float s = d.range(.045f, .07f); if (w.lod && i % 3) continue; berry(M, q.c + o * q.r * 1.0f, s * (w.lod ? 1.9f : 1.f), hex(0xa8500c), hex(0xf2a22e), .3f); }
}
// Duenenschopf: der grosse Horst Strandhafer, der die Duenen haelt
static void duenenschopf(int v, int lod, Geo& out) {
	Grow w(out, lod, 4600u + uint32_t(v) * 43u); Rng& r = w.r; Tuft t; t.n = v == 1 ? 40 : 46; t.L = v == 0 ? 1.15f : v == 1 ? 1.4f : .95f; t.W = .05f; t.spread = v == 2 ? .55f : .42f; t.lean = .26f; t.bow = .95f; t.wind = .55f; t.lo = hex(0x4a5a34); t.hi = v == 2 ? hex(0xbcb480) : hex(0xa4ac72); tuft(w, {0, 0, -.04f}, t, r);
	Rng d(w.seed * 131u + 3u); const int ne = v == 1 ? 9 : 6; for (int i = 0; i < ne; ++i) { const float a = d.range(-.9f, .9f), q = d.range(0, .3f), h = t.L * d.range(1.05f, 1.3f), bw = d.range(.3f, .7f), at = d.range(0, kTau); if (w.lod && i % 2) continue; aehre(w[Mat::Grass], yawDir(at) * q, a, h, bw, tone(kHalmLo, 1.2f), kStroh, w.lod ? .42f : .26f); }
}

// ------------------------------------------------------------------ Boden
static void strandhafer(int v, int lod, Geo& out) {
	Grow w(out, lod, 4650u + uint32_t(v) * 47u); Rng& r = w.r; Tuft t; t.n = v == 2 ? 10 : 14; t.L = v == 1 ? .82f : .62f; t.W = .022f; t.spread = .14f; t.lean = .25f; t.bow = 1.05f; t.wind = .5f; t.lo = kHalmLo; t.hi = v == 2 ? kStroh : kHalmHi; tuft(w, {0, 0, -.02f}, t, r);
	if (v != 0) for (int i = 0; i < w.n(2, 1); ++i) aehre(w[Mat::Grass], yawDir(float(i) * 2.2f) * .05f, r.range(-.8f, .8f), t.L * r.range(1.1f, 1.3f), r.range(.3f, .6f), tone(kHalmLo, 1.2f), kStroh, w.lod ? .3f : .2f);
}
// Stranddistel: stahlblau, stachlig, steht einzeln im Sand
static void stranddistel(int v, int lod, Geo& out) {
	Grow w(out, lod, 4700u + uint32_t(v) * 47u); Rng& r = w.r; Mesh& M = w[Mat::Foliage]; const Col lo = hex(0x48625a), hi = hex(0x98b2a8), bl = hex(0x355e78), bh = hex(0x7aa6ba); const int n = v == 1 ? 8 : 6;
	for (int i = 0; i < n; ++i) { const float a = float(i) * 2.39996f + r.range(-.2f, .2f), l = r.range(.22f, .36f), up = r.range(.25f, .8f); const V3 o = yawDir(a), d = norm(o + kUp * up), nn = norm(kUp - o * .5f); if (w.lod) { if (i % 2 == 0) leaf(M, o * .03f, d, nn, l * 1.2f, l * .6f, lo, hi, .3f, .2f, .3f); } else jagLeaf(M, o * .03f, d, nn, l, l * .55f, 3, lo, hi, .3f, .35f, .6f); }
	const int ns = v == 2 ? 4 : 3; for (int i = 0; i < ns; ++i) { const float a = r.range(0, kTau), h = r.range(.32f, .55f), q = r.range(.03f, .12f); const V3 o = yawDir(a), top = o * (q + h * .25f) + kUp * h; stalk(M, {o * q, o * (q + h * .1f) + kUp * (h * .55f), top}, .012f, .008f, lo, hi, .1f, .5f, 2); bloom(M, top, norm(kUp + o * .3f), .10f, w.n(9, 5), .10f, bl, hi, .5f, .38f); blob(M, top + kUp * .016f, {.020f, .020f, .028f}, w.n(6, 4), w.n(4, 3), uint32_t(i), bl, bh, .1f, .5f); }
}
// Grasnelke: Polster mit rosa Koepfchen, in Flecken ueber die Salzwiesen
static void grasnelke(int v, int lod, Geo& out) {
	Grow w(out, lod, 4750u + uint32_t(v) * 47u); Rng& r = w.r; Mesh& M = w[Mat::Foliage]; const Col p0 = v == 0 ? hex(0xb0608a) : v == 1 ? hex(0xc296b4) : hex(0x8668a4), p1 = v == 0 ? hex(0xecacc8) : v == 1 ? hex(0xf0d8e4) : hex(0xc4acdc);
	blob(M, {0, 0, -.02f}, {.26f, .24f, .11f}, w.n(8, 5), w.n(4, 3), uint32_t(v), hex(0x24381f), hex(0x54723a), .25f, 0);
	Tuft t; t.n = 14; t.L = .15f; t.W = .012f; t.spread = .24f; t.lean = .5f; t.bow = .8f; t.lo = hex(0x2c4226); t.hi = hex(0x6a8a44); t.sway = .5f; t.seg = 2; tuft(w, {0, 0, .04f}, t, r);
	const int n = v == 1 ? 7 : 10; for (int i = 0; i < n; ++i) { const float a = float(i) * 2.39996f, q = std::sqrt((float(i) + .5f) / float(n)) * .2f, h = r.range(.14f, .26f); const V3 p = yawDir(a) * q + kUp * .06f, top = p + kUp * h + yawDir(a) * (h * .25f); if (w.lod && i % 2) continue; stalk(M, {p, top}, .006f, .005f, hex(0x4a5a30), hex(0x7a8a50), .2f, .6f, 2); disc(M, top, norm(kUp + yawDir(a) * .3f), w.lod ? .055f : .036f, .55f, w.n(6, 4), p1, p0, .6f); }
}
// Muschelbank: Miesmuscheln, Herzmuscheln, ab und zu ein Seestern oder eine Kammmuschel
static void muschelbank(int v, int lod, Geo& out) {
	Grow w(out, lod, 4800u + uint32_t(v) * 47u); Rng& r = w.r; Mesh& P = w[Mat::Plaster]; const int n = v == 0 ? 14 : v == 1 ? 9 : 11; const Col m0 = hex(0x1a2032), m1 = hex(0x525f86), c0 = hex(0xa89a84), c1 = hex(0xddd3c0), rose = hex(0xd0a090);
	for (int i = 0; i < n; ++i) { const float a = float(i) * 2.39996f + r.range(-.4f, .4f), q = std::sqrt((float(i) + .3f) / float(n)) * .5f, s = r.range(.035f, .07f), t = r.range(0, kTau), kind = r.f(), tilt = r.range(-.3f, .3f), k = r.range(.8f, 1.1f); const V3 c = yawDir(a) * q; if (w.lod && i % 2) continue;
		if (kind < (v == 0 ? .7f : .3f)) blob(P, c + kUp * (s * .2f), i % 2 ? V3{s * 1.7f, s * .75f, s * .5f} : V3{s * .8f, s * 1.6f, s * .5f}, w.n(6, 4), w.n(4, 3), uint32_t(i), m0, tone(m1, k), .12f, 1);
		else disc(P, c + kUp * .012f, norm(kUp + yawDir(t) * tilt), s * 1.35f, .40f, w.n(7, 5), tone(kind > .85f ? rose : c1, k), c0, 1); }
	if (v == 1) bloom(P, {.08f, -.05f, .03f}, kUp, .14f, 5, .08f, hex(0xb05a20), hex(0xe09a4a), 1, .55f, 2); // Seestern
	if (v == 2) { const V3 u = norm(V3{.75f, .1f, .65f}); disc(P, {0, 0, .08f}, u, .17f, .30f, w.n(10, 6), hex(0xe0ccb6), hex(0xcf9684), 1); disc(P, V3{0, 0, .08f} - u * .01f, u * -1.f, .17f, -.25f, w.n(10, 6), hex(0xd8c8b8), hex(0xb89a8a), 1); }
}
// Spuelsaum: was die letzte Flut liegen liess, in Linien laengs zum Strand
static void spuelsaum(int v, int lod, Geo& out) {
	Grow w(out, lod, 4850u + uint32_t(v) * 47u); Rng& r = w.r; Mesh& M = w[Mat::Plaster]; const int n = v == 1 ? 11 : 8;
	for (int i = 0; i < n; ++i) { const float y0 = r.range(-.8f, .8f), x0 = r.range(-.22f, .22f), l = r.range(.5f, 1.3f), a = kPi * .5f + r.range(-.6f, .6f), wv = r.range(.04f, .12f), ph = r.range(0, kTau), wd = r.range(.025f, .055f) * (w.lod ? 1.8f : 1.f); const bool brown = r.f() < .6f; if (w.lod && i % 2) continue; std::vector<V3> L; const int S = w.n(7, 3);
		for (int k = 0; k <= S; ++k) { const float t = float(k) / float(S); L.push_back(V3{x0, y0, .025f + .015f * std::sin(t * 9 + ph)} + yawDir(a) * (l * (t - .5f)) + yawDir(a + kPi * .5f) * (wv * std::sin(t * 7 + ph))); } const Col c = brown ? kTang : kTangGruen; lappen(M, L, [&](float t) { return wd * (.5f + 1.0f * std::sin(kPi * t)); }, tone(c, .8f), tone(c, 1.5f)); }
	Hide b; b.lo = hex(0x6a645a); b.hi = hex(0xc0b8a8); b.ribs = 2; for (int i = 0; i < 3; ++i) { const float a = r.range(0, kTau), l = r.range(.3f, .8f); const V3 c{r.range(-.3f, .3f), r.range(-.7f, .7f), .03f}; const std::vector<V3> L = arc(c, yawDir(a), l, 0, .1f, r, 2); if (w.fine()) limb(w, L, .02f, .008f, 4, b); }
	if (w.fine()) for (int i = 0; i < (v == 2 ? 12 : 5); ++i) { const float x = r.range(-.3f, .3f), y = r.range(-.8f, .8f); berry(M, {x, y, .03f}, .024f, tone(kTang, .8f), tone(kTang, 1.6f), 1); }
}
static void kiesel(int v, int lod, Geo& out) {
	Grow w(out, lod, 4900u + uint32_t(v) * 47u); Rng& r = w.r; Mesh& P = w[Mat::Plaster]; static const uint32_t C[5] = {0x7c817c, 0xb4b1a5, 0x4c5356, 0x94735e, 0x98a19c}; const int n = v == 0 ? 7 : v == 1 ? 9 : 5;
	for (int i = 0; i < n; ++i) { const float a = float(i) * 2.39996f + r.range(-.5f, .5f), q = std::sqrt((float(i) + .2f) / float(n)) * .55f, s = v == 2 ? r.range(.07f, .16f) : r.range(.035f, .09f), e = r.range(.6f, 1.f), f = r.range(.4f, .7f); const Col c = hex(C[r.next() % 5]); if (w.lod && i % 2) continue; blob(P, yawDir(a) * q + kUp * (s * f * .4f), {s, s * e, s * f}, w.n(6, 5), w.n(4, 3), uint32_t(i * 7 + v), tone(c, .6f), c, .2f, 1); }
}

// Strandwinde: kriecht mit langen Trieben ueber den Sand, fleischige runde Blaetter, blassrosa Trichter
static void strandwinde(int v, int lod, Geo& out) {
	Grow w(out, lod, 4950u + uint32_t(v) * 47u); Rng& r = w.r; Mesh& M = w[Mat::Foliage]; const int n = v == 1 ? 6 : 5; const Col lo = hex(0x34522e), hi = hex(0x789a58), s0 = hex(0x4a4a2a), s1 = hex(0x7a7a4a);
	for (int i = 0; i < n; ++i) { const float a = kTau * float(i) / float(n) + r.range(-.4f, .4f), l = r.range(.6f, 1.15f), wv = r.range(-.3f, .3f), bt = r.range(.45f, .95f); const V3 o = yawDir(a), sd = sideY(o); std::vector<V3> L; for (int k = 0; k <= 4; ++k) { const float t = float(k) / 4; L.push_back(o * (l * t) + sd * (wv * std::sin(t * 5)) + kUp * .03f); } if (w.lod && i % 2) continue; ribbon(M, L, sd, [&](float) { return w.lod ? .03f : .016f; }, s0, s1, 0, .1f);
		const int nl = w.n(4, 2); for (int k = 0; k < nl; ++k) { const float t = (float(k) + .7f) / float(nl), g = k % 2 ? 1.f : -1.f, R = (.05f + .03f * t) * (w.lod ? 1.9f : 1.f); const V3 c = along(L, t) + sd * (g * .07f) + kUp * .03f; if (w.lod) disc(M, c, norm(kUp + sd * (g * .3f)), R, .1f, 5, lo, hi, .2f); else roundLeaf(M, c, norm(kUp + sd * (g * .35f)), sd * g, R, 5, lo, hi, .2f); }
		if (v != 2 || i % 2 == 0) bloom(M, along(L, bt) + kUp * .07f, norm(kUp + o * .3f), w.lod ? .09f : .06f, w.n(5, 4), .7f, hex(0xe8dcd8), hex(0xd89ab4), .3f, 1.3f); }
}
// Rippel: der Wind kaemmt den Sand in Wellen quer zur Kueste; flache dunklere Streifen, damit der Strand nicht glatt liegt
static void rippel(int v, int lod, Geo& out) {
	Grow w(out, lod, 4980u + uint32_t(v) * 47u); Rng& r = w.r; Mesh& M = w[Mat::Plaster]; const int n = v == 0 ? 7 : v == 1 ? 5 : 9; const float gap = v == 2 ? .26f : .36f; const Col c0 = hex(0xb0a074), c1 = hex(0xc2b488);
	for (int i = 0; i < n; ++i) { const float x = (float(i) - float(n - 1) * .5f) * gap + r.range(-.05f, .05f), l = r.range(1.0f, 2.2f), y0 = r.range(-.7f, .7f), ph = r.range(0, kTau), wd = r.range(.05f, .09f) * (w.lod ? 1.6f : 1.f); if (w.lod && i % 2) continue; std::vector<V3> L; const int S = w.n(6, 3); for (int k = 0; k <= S; ++k) { const float t = float(k) / float(S); L.push_back({x + .10f * std::sin(t * 7 + ph), y0 + l * (t - .5f), .012f}); } lappen(M, L, [&](float t) { return wd * std::sin(kPi * t); }, c0, c1); }
}

// ------------------------------------------------------------------ Fels, Treibholz, Korallen
// Tuempelfels: flache nasse Platten im Kreis, in der Mulde steht das Wasser der letzten Flut
static void tuempelfels(int v, int lod, Geo& out) {
	Grow w(out, lod, 5250u + uint32_t(v) * 53u); Rng& r = w.r; Mesh& P = w[Mat::Plaster]; Rubble s; s.lo = hex(0x232b2c); s.hi = hex(0x505c5a); s.top = hex(0x6e7a70); s.bevel = .07f; s.vary = .14f; const int n = v == 0 ? 5 : v == 1 ? 6 : 4; const float R = v == 1 ? 2.0f : 1.6f;
	for (int i = 0; i < n; ++i) { const float a = kTau * float(i) / float(n) + r.range(-.2f, .2f), q = R * r.range(.85f, 1.05f), lx = r.range(.7f, 1.2f), ly = r.range(.5f, .9f), h = r.range(.16f, .34f), tilt = r.range(.05f, .2f); Rubble t = s; t.collide = i % 2 == 0; stone(w, chisel({lx, ly, h}, 9, .3f, 560u + uint32_t(v * 10 + i), .7f), Xf{yawDir(a) * q + kUp * (h * .5f), qYaw(a + kPi * .5f) * Quat::axis({1, 0, 0}, -tilt)}, t); }
	disc(P, {0, 0, .10f}, kUp, R * .95f, 0, w.n(12, 7), hex(0x1e4a58), hex(0x6a9c9a), 1); // Tuempel: dunkel in der Mitte, hell am Rand
	if (w.lod) return; Mesh& M = w[Mat::Foliage]; for (int i = 0; i < 6; ++i) { const float a = r.range(0, kTau), q = R * r.range(.3f, .85f), l = r.range(.25f, .5f); const V3 c = yawDir(a) * q + kUp * .115f; ribbon(M, {c, c + yawDir(a + 1) * (l * .5f) + kUp * .02f, c + yawDir(a + 1.4f) * l}, yawDir(a + 2.6f), [](float t) { return .09f * (1 - .6f * t); }, tone(kTang, .9f), tone(kTangGruen, 1.5f), 0, .3f, .3f); }
	for (int i = 0; i < 8; ++i) { const float a = r.range(0, kTau), q = R * r.range(.2f, .9f), sz = r.range(.03f, .05f); blob(P, yawDir(a) * q + kUp * .12f, {sz, sz * .6f, sz * .5f}, 5, 3, uint32_t(i), hex(0x1a2032), hex(0x525f86), .1f, 1); }
}
// Klippenfels: gekippte Baenke aus gebrochenen Platten, zur See hin geneigt, oben Flechten und ein Schopf Gras
static void klippenfels(int v, int lod, Geo& out) {
	Grow w(out, lod, 5000u + uint32_t(v) * 53u); Rng& r = w.r; const float R = v == 0 ? 2.0f : v == 1 ? 2.5f : 1.5f, dip = v == 1 ? .15f : .25f, dir = r.range(-.3f, .3f); const int n = v == 0 ? 5 : v == 1 ? 4 : 6;
	Rubble a; a.lo = hex(0x373f3c); a.hi = hex(0x76817a); a.top = hex(0x949c90); a.bevel = .05f; Rubble c = a; c.lo = hex(0x4a483e); c.hi = hex(0x969280); c.top = hex(0xb0ac98); float z = -.35f, k = 1; V3 off;
	for (int i = 0; i < n; ++i) { const float h = r.range(.28f, .5f) * (v == 2 ? 1.25f : 1.f) * (i % 2 ? .6f : 1.f), e = r.range(.62f, .85f), yaw = dir + r.range(-.3f, .3f), sx = r.range(.1f, .4f), sy = r.range(-.25f, .25f); stone(w, chisel({R * k, R * k * e, h}, 9, .30f, 500u + uint32_t(v * 10 + i), .7f), Xf{{off.x, off.y, z + h}, qYaw(yaw) * Quat::axis({0, 1, 0}, dip)}, i % 2 ? c : a); z += h * 1.8f; off.x += sx * R * k * .5f; off.y += sy * R * k * .5f; k *= r.range(.72f, .88f); }
	stone(w, chisel({R * .5f, R * .32f, .22f}, 8, .25f, 505u + uint32_t(v), .8f), Xf{{-R * 1.05f, -R * .6f, .10f}, Quat::axis({0, 1, 0}, -.3f) * qYaw(float(v) * .8f)}, c); // abgerutschte Platte
	if (w.lod) return; const V3 top{off.x, off.y, z - .02f}; Mesh& P = w[Mat::Plaster]; for (int i = 0; i < 4; ++i) { const float q = R * k * r.range(.1f, .5f), fa = float(i) * 1.9f + float(v), rr = r.range(.10f, .2f); disc(P, top + yawDir(fa) * q + kUp * .03f, norm(kUp + V3{std::sin(dip), 0, 0}), rr, .04f, 7, hex(0xa8862e), hex(0x7d6d30), 1); }
	Tuft t; t.n = 12; t.L = .5f; t.W = .02f; t.spread = .12f; t.bow = 1; t.wind = .5f; t.lo = kHalmLo; t.hi = kHalmHi; tuft(w, top + V3{-R * k * .3f, R * k * .2f, -.05f}, t, r);
}
// Brandungsfels: steht im Wasser, unten nass und bewachsen, oben vom Vogelkot weiss
static void brandungsfels(int v, int lod, Geo& out) {
	Grow w(out, lod, 5100u + uint32_t(v) * 53u); Rng& r = w.r; Rubble s; s.lo = hex(0x1d2527); s.hi = hex(0x4c5857); s.top = hex(0x77847a); s.bevel = .08f; s.vary = .14f;
	const std::function<Col(V3, V3, Col)> wet = [](V3 p, V3 n, Col c) { const float q = vnoise3(p * 5.f, 71), band = smooth(3.0f, 2.3f, p.z + .5f * (vnoise3(p * 1.3f, 72) - .5f)); Col o = mix(c, tone(c, .55f), band); o = mix(o, hex(0x2f3d22), .55f * band * smooth(1.6f, 2.6f, p.z)); if (band > .5f && q > .64f) o = mix(o, hex(0x9c9c8c), .7f); if (n.z > .7f && p.z > 3.2f) o = mix(o, hex(0xc0c2b6), .7f * smooth(.42f, .62f, vnoise3(p * 2.1f, 73))); o.a = c.a; return o; }; s.paint = &wet;
	struct Bl { V3 c, h; float tilt, yaw; }; std::vector<Bl> bl;
	if (v == 0) bl = {{{0, 0, 1.6f}, {1.5f, 1.25f, 2.0f}, .10f, .3f}, {{.35f, .1f, 4.2f}, {1.0f, .85f, 1.4f}, .2f, 1.1f}, {{-1.5f, .9f, .9f}, {.9f, .8f, 1.3f}, -.15f, 2.f}};
	else if (v == 1) bl = {{{-1.1f, 0, 2.2f}, {.95f, .9f, 2.6f}, .08f, .5f}, {{1.3f, .3f, 1.6f}, {1.1f, .9f, 2.0f}, -.12f, 1.7f}, {{.2f, -1.4f, .8f}, {.8f, .7f, 1.1f}, .2f, .2f}};
	else bl = {{{0, 0, 1.5f}, {2.2f, 1.7f, 1.9f}, .05f, .4f}, {{.4f, -.2f, 3.7f}, {1.5f, 1.2f, .5f}, .1f, 1.3f}, {{2.2f, 1.2f, .8f}, {.8f, .9f, 1.2f}, .3f, 2.2f}};
	for (size_t i = 0; i < bl.size(); ++i) { const Bl& q = bl[i]; stone(w, chisel(q.h, 14, .34f, 510u + uint32_t(v * 10) + uint32_t(i)), Xf{q.c, Quat::axis({0, 1, 0}, q.tilt) * qYaw(q.yaw)}, s); }
	Mesh& M = w[Mat::Foliage]; const int nk = w.n(9, 4); for (int i = 0; i < nk; ++i) { const float a = kTau * float(i) / float(nk) + r.range(-.2f, .2f), l = r.range(1.0f, 1.8f), wd = r.range(.14f, .26f), z = r.range(2.3f, 2.9f); const V3 o = yawDir(a), p{bl[0].c.x + o.x * bl[0].h.x, bl[0].c.y + o.y * bl[0].h.y, z}; std::vector<V3> L; for (int k = 0; k <= 3; ++k) { const float t = float(k) / 3; L.push_back(p + o * (.08f + .12f * t) - kUp * (l * t) + V3{.25f * t * t, 0, 0}); } ribbon(M, L, sideY(o), [&](float t) { return wd * (1 - .6f * t); }, tone(kTang, .9f), tone(kTangGruen, 1.4f), .1f, .8f, .4f); }
}
// Strandblock: rund geschliffene Brocken, halb im Sand
static void strandblock(int v, int lod, Geo& out) {
	Grow w(out, lod, 5200u + uint32_t(v) * 53u); Rng& r = w.r; Rubble s; s.lo = hex(0x4a4f4a); s.hi = hex(0x8c9187); s.top = hex(0xacaea2); s.vary = .10f; const int n = v == 0 ? 3 : v == 1 ? 5 : 2;
	for (int i = 0; i < n; ++i) { const float a = float(i) * 2.3f + float(v), q = i ? r.range(.8f, 1.3f) : 0.f, R = i ? r.range(.3f, .6f) : (v == 2 ? 1.15f : .85f), e = r.range(.7f, 1.f), f = r.range(.5f, .8f); Rubble t = s; t.collide = i == 0; pebble(w, yawDir(a) * q + kUp * (R * f * .45f), {R, R * e, R * f}, 520u + uint32_t(v * 10 + i), t, w.n(10, 6), w.n(7, 4), .16f); }
}
// Treibholz: silbern gebleicht, mit Wurzelteller; als Stamm, als Wurzelstock, als Haufen
static void treibholz(int v, int lod, Geo& out) {
	Grow w(out, lod, 5300u + uint32_t(v) * 53u); Rng& r = w.r; Hide b; b.lo = hex(0x5c564e); b.hi = hex(0xbeb6a4); b.ribs = 7; b.rib = .10f; b.twist = .35f; b.bump = .10f; b.jag = 1.4f; Hide q = b; q.ribs = 3; q.jag = 2.5f;
	auto log = [&](V3 at, float yaw, float L, float r0, bool roots) { const V3 x = yawDir(yaw), y = sideY(x); const float j1 = r.range(-.3f, .3f), j2 = r.range(-.35f, .35f); const std::vector<V3> T = bend({at - x * (L * .5f), at - x * (L * .15f) + y * j1 + kUp * (r0 * .05f), at + x * (L * .2f) + y * j2 - kUp * (r0 * .05f), at + x * (L * .5f) + kUp * (r0 * .15f)}, w.n(9, 4)); limb(w, T, r0, r0 * .6f, w.n(9, 5), b); solidLimb(out, bend(T, 3), r0 * .95f, r0 * .6f, 6);
		if (roots) for (int i = 0; i < 7; ++i) { const float a = kTau * float(i) / 7 + r.range(-.2f, .2f), l = r.range(.6f, 1.5f) * (std::sin(a) < -.3f ? .5f : 1.f) * (r0 > .4f ? 1.5f : 1.f); const std::vector<V3> R = arc(T[0] + x * .1f + y * (std::cos(a) * r0 * .5f) + kUp * (std::sin(a) * r0 * .5f), norm(x * -.5f + y * std::cos(a) + kUp * std::sin(a)), l, .1f, .15f, r, w.n(4, 2)); if (w.lod && i % 2) continue; limb(w, R, r0 * .3f, .03f, w.n(5, 3), q); }
		for (int i = 0; i < 3; ++i) { const float t = .35f + .2f * float(i), a = r.range(.3f, 2.8f), l = r.range(.5f, 1.4f); const std::vector<V3> S = arc(along(T, t), norm(x * .4f + y * std::cos(a) + kUp * std::sin(a)), l, .05f, .12f, r, w.n(3, 2)); if (w.lod && i) continue; limb(w, S, r0 * .28f, .035f, w.n(5, 3), q); } };
	if (v == 0) log({0, 0, .26f}, 0, 6.2f, .34f, true);
	else if (v == 2) { log({0, -.3f, .18f}, .15f, 4.6f, .24f, true); log({.3f, .2f, .50f}, 1.25f, 3.4f, .17f, false); log({-.9f, .5f, .14f}, -.5f, 2.6f, .13f, false); }
	else { log({0, 0, .40f}, .2f, 2.7f, .46f, true); log({.2f, .9f, .12f}, -.4f, 2.2f, .11f, false); } // kurzer dicker Stock mit grossem Wurzelteller, daneben ein Ast
	if (w.fine()) { Mesh& M = w[Mat::Foliage]; const float z = v == 1 ? .75f : .55f; for (int i = 0; i < 3; ++i) { const float x = r.range(-1.5f, 1.5f), l = r.range(.3f, .6f); ribbon(M, {{x, .12f, z}, {x + .05f, .3f, z - l * .5f}, {x + .12f, .34f, z - l}}, {1, 0, 0}, [](float t) { return .12f * (1 - .5f * t); }, tone(kTang, .8f), tone(kTang, 1.5f), 0, .5f, .4f); } }
}
// Korallenrest: was vom Riff blieb, als die Kueste sank. Geweih, Hirn und Tisch, gebleicht, mit einem Rest Rosa
static void korallenrest(int v, int lod, Geo& out) {
	Grow w(out, lod, 5400u + uint32_t(v) * 53u); Mesh& P = w[Mat::Plaster]; const Col lo = hex(0x94877a), hi = hex(0xd8cebe), rose = hex(0xd69a90), roseHi = hex(0xe8c2b6);
	if (v == 0) { Hide b; b.mat = Mat::Plaster; b.lo = lo; b.hi = hi; b.ribs = 4; b.rib = .08f; b.bump = .15f; b.sway = .92f; Bough g; g.gens = 3; g.kids = 3; g.shrink = .72f; g.thin = .66f; g.spread = .6f; g.rise = .35f; g.wig = .08f; std::vector<Tip> tips; for (int i = 0; i < 2; ++i) boughs(w, yawDir(3.f * float(i) + .4f) * .16f - kUp * .05f, norm(yawDir(3.f * float(i) + .4f) * .45f + kUp), .52f, .10f, g, b, tips); for (size_t i = 0; i < tips.size(); ++i) { if (w.lod && i % 2) continue; blob(P, tips[i].p, V3{.045f, .045f, .05f} * (w.lod ? 1.8f : 1.f), w.n(5, 4), 3, uint32_t(i), rose, roseHi, .1f, 1); } }
	else if (v == 1) { Rubble s; s.lo = hex(0x86705f); s.hi = hex(0xc8ac9c); s.top = hex(0xdcc6b6); s.collide = false; const std::function<Col(V3, V3, Col)> maze = [](V3 p, V3, Col c) { const float f = std::sin(26.f * vnoise3(p * 2.6f, 81)); Col o = mix(tone(c, .62f), tone(c, 1.08f), smooth(-.5f, .4f, f)); o.a = c.a; return o; }; s.paint = &maze; pebble(w, {0, 0, .30f}, {.78f, .72f, .52f}, 541u, s, w.n(14, 8), w.n(9, 5), .10f); pebble(w, {.85f, .35f, .14f}, {.34f, .30f, .24f}, 542u, s, w.n(9, 6), w.n(6, 4), .10f); }
	else { strata(w, {0, 0, -.1f}, {{.20f, .45f, lo}, {.14f, .25f, tone(lo, 1.1f)}, {1.05f, .09f, mix(hi, rose, .35f)}, {.80f, .05f, hi}}, 13, 551u, .26f, {1.1f, .9f}, {.12f, 0}, 0); strata(w, {.95f, -.5f, -.1f}, {{.12f, .28f, lo}, {.55f, .07f, mix(hi, rose, .5f)}, {.40f, .04f, hi}}, 10, 552u, .28f, {1, 1}, {0, .1f}, 0); }
}

// ------------------------------------------------------------------ Wahrzeichen
// Walgerippe: ein Riese ist hier gestrandet, als das Meer noch hoeher stand. Unter den Rippen geht man durch wie durch ein Schiff.
static void walgerippe(int v, int lod, Geo& out) {
	Grow w(out, lod, 5500u + uint32_t(v) * 61u); Rng& r = w.r; const float S = v ? .84f : 1.f, zs = 3.5f * S; Mesh& P = w[Mat::Plaster];
	const std::function<void(Vertex&, float, float)> ao = [](Vertex& q, float, float rib) { q.c.a = clampf((.50f + .5f * smooth(-.2f, 1.4f, q.p.z)) * (.72f + .28f * rib), .4f, 1.f); };
	Hide b; b.mat = Mat::Plaster; b.lo = kBeinLo; b.hi = kBeinHi; b.ribs = 5; b.rib = .10f; b.bump = .08f; b.moss = hex(0x566038); b.mossLow = .9f; b.paint = &ao;
	auto spine = [&](float t) { const float fall = smooth(.50f, 1.f, t); return V3{mix(-5.f, 11.f, t) * S, std::sin(t * 2.6f) * S * (v ? 1.5f : .6f) * t, zs * mix(.80f, 1.f, smooth(0, .16f, t)) * (1 - .93f * fall) + .12f * std::sin(t * 9) * (1 - fall)}; }; // t 0 Nacken .. 1 Schwanzspitze
	{ std::vector<V3> L; const int n = w.n(28, 12); for (int i = 0; i <= n; ++i) L.push_back(spine(float(i) / float(n))); Hide s = b; s.ribs = 2; s.rib = .3f; limb(w, L, .30f * S, .06f * S, w.n(8, 5), s, .8f); solidLimb(out, bend(L, 6), .3f * S, .08f * S, 5, Mat::Plaster);
		const int nv = 30; for (int i = 0; i < nv; ++i) { const float t = (float(i) + .5f) / float(nv), k = (1 - .8f * t) * S; const V3 p = spine(t); if (w.lod && i % 2) continue; blob(P, p, {.20f * k + .1f, .42f * k + .08f, .40f * k + .08f}, w.n(7, 5), w.n(4, 3), uint32_t(i), kBeinLo, kBeinHi, .12f, 1); if (t < .7f) thorn(w, p + kUp * (.3f * k), norm(kUp + V3{.35f, 0, 0}), .75f * k + .1f, .09f * k + .02f, kBeinLo, kBeinHi, Mat::Plaster); } }
	Hide rb = b; rb.squash = .55f; rb.ribs = 3; Hide rj = rb; rj.jag = 2.5f; const int nr = 12;
	for (int i = 0; i < nr; ++i) { const float f = float(i) / float(nr - 1), t = mix(.04f, .58f, f), prof = std::pow(std::max(0.f, std::sin(kPi * mix(.14f, .95f, f))), .6f); const V3 c = spine(t); const float W = 3.0f * S * prof, z = c.z;
		for (float g : {-1.f, 1.f}) { const float k = r.range(.93f, 1.06f), sw = r.range(-.25f, .25f), luck = r.f(); const bool broke = v == 1 && luck < .34f; const std::vector<V3> C{c + V3{0, g * .2f, -.1f}, c + V3{sw * .3f, g * W * k * .62f, -z * .10f}, {c.x + sw, c.y + g * W * k, z * .50f}, {c.x + sw * 1.2f, c.y + g * W * k * .86f, z * .12f}, {c.x + sw * 1.3f, c.y + g * W * k * .70f, -.35f}};
			if (broke) { limb(w, bend({C[0], C[1], mix(C[1], C[2], .6f)}, w.n(4, 2)), .15f * S, .09f * S, w.n(6, 4), rj, .8f); const V3 e{c.x + sw * 3 + 1.2f, c.y + g * W * 1.25f, .10f}; limb(w, bend({e, e + V3{.9f, g * .5f, .12f}, e + V3{1.9f, g * .4f, .02f}}, w.n(4, 2)), .12f * S, .06f * S, w.n(6, 4), rj, .8f); continue; } // abgebrochen, der Rest liegt daneben
			limb(w, bend(C, w.n(8, 4)), .15f * S, .07f * S, w.n(6, 4), rb, .8f); solidLimb(out, {C[2], C[3], C[4]}, .14f * S, .08f * S, 4, Mat::Plaster); } }
	{ const V3 n0 = spine(0); Hide sk = b; sk.squash = .45f; sk.ribs = 2; sk.rib = .12f; const std::vector<V3> U = bend({n0 + V3{.5f, 0, -.1f}, n0 + V3{-2.0f * S, 0, -.6f * S}, {n0.x - 4.4f * S, 0, zs * .34f}, {n0.x - 6.3f * S, 0, .22f}}, w.n(9, 4)); limb(w, U, 1.25f * S, .26f * S, w.n(11, 6), sk, .85f); solidLimb(out, bend(U, 3), 1.0f * S, .3f * S, 6, Mat::Plaster); // Schaedel: liegt mit der Spitze im Sand
		blob(P, n0 + V3{-.5f * S, 0, -.05f}, V3{1.25f, 1.45f, .9f} * S, w.n(11, 7), w.n(7, 4), 7u, kBeinLo, kBeinHi, .14f, 1);
		for (float g : {-1.f, 1.f}) { const std::vector<V3> J = bend({{n0.x - .2f * S, g * 1.45f * S, zs * .42f}, {n0.x - 2.2f * S, g * 2.0f * S, zs * .16f}, {n0.x - 4.6f * S, g * 1.3f * S, .12f}, {n0.x - 6.2f * S, g * .3f * S, .12f}}, w.n(8, 4)); limb(w, J, .27f * S, .10f * S, w.n(7, 4), rb, .8f); solidLimb(out, bend(J, 3), .25f * S, .1f * S, 4, Mat::Plaster); } }
	Rng d(w.seed * 131u + 9u); Mesh& M = w[Mat::Foliage]; for (int i = 0; i < w.n(10, 4); ++i) { const float t = d.range(.06f, .55f), g = d.f() < .5f ? -1.f : 1.f, l = d.range(.6f, 1.5f), wd = d.range(.12f, .22f), in = d.range(.6f, .9f), up = d.range(.45f, .7f); const V3 c = spine(t), p{c.x, c.y + g * 3.0f * S * in, c.z * up}; ribbon(M, {p, p + V3{.15f, 0, -l * .5f}, p + V3{.45f, 0, -l}}, {0, 1, 0}, [&](float u) { return wd * (1 - .6f * u); }, tone(kTang, .9f), tone(kTangGruen, 1.4f), .1f, .9f, .4f); } // Tang haengt noch an den Rippen
	if (w.fine()) for (int i = 0; i < 7; ++i) { Tuft t; t.n = 12; t.L = d.range(.5f, .9f); t.W = .024f; t.spread = .16f; t.bow = 1; t.wind = .5f; t.lo = kHalmLo; t.hi = kHalmHi; const float u = d.range(.05f, .6f), g = d.f() < .5f ? -1.f : 1.f, dx = d.range(-.5f, .5f); const V3 c = spine(u); tuft(w, {c.x + dx, c.y + g * 2.2f * S, -.03f}, t, r); }
}

void addKueste(std::vector<PlantKind>& L) {
	const auto T = PlantLayer::Tree, S = PlantLayer::Shrub, R = PlantLayer::Rock, K = PlantLayer::Mark;
	{ Habit h; h.skirt = .40f; h.per = 150; h.size = {.75f, 1.2f}; h.sea = {70.9f, 1e9f}; h.patch = .35f; h.grain = 75; h.group = 2; h.slope = {0, .6f}; h.wind = 1; h.lean = .05f; h.way = 2; put(L, {"kueste.schirmkiefer", kKueste, 3, 5.0f, 12, true, true, 640, .45f, T}, schirmkiefer, h); }
	{ Habit h; h.per = 80; h.size = {.7f, 1.3f}; h.sea = {70.8f, 1e9f}; h.slope = {.09f, 1.6f}; h.wind = 1; h.lean = .1f; put(L, {"kueste.krueppelkiefer", kKueste, 3, 2.3f, 4.2f, true, true, 480, .18f, T}, krueppelkiefer, h); }
	{ Habit h; h.per = 70; h.size = {.7f, 1.2f}; h.sea = {4, 40}; h.slope = {0, .7f}; h.wind = 1; h.lean = .1f; put(L, {"kueste.pfeilerkiefer", kKueste, 3, 2.3f, 4.2f, true, true, 520, .18f, T}, krueppelkiefer, h); }
	{ Habit h; h.skirt = .46f; h.per = 420; h.size = {.75f, 1.2f}; h.sea = {-1.6f, .45f}; h.slope = {0, .5f}; h.patch = .35f; h.grain = 70; h.lean = 0; h.way = 2.f; put(L, {"kueste.mangrove", kKueste, 3, 4.0f, 7.5f, true, true, 600, 0, T}, mangrove, h); }
	{ Habit h; h.per = 200; h.size = {.7f, 1.3f}; h.sea = {70.7f, 1e9f}; h.wood = {.12f, 1}; h.slope = {0, .9f}; h.patch = .5f; h.grain = 44; h.group = 3; h.under = true; h.skirt = .46f; h.wind = .8f; h.lean = .06f; h.way = 1.3f; put(L, {"kueste.jungkiefer", kKueste, 3, 2.3f, 5.8f, true, true, 460, .13f, T}, jungkiefer, h); }
	{ Habit h; h.per = 330; h.size = {.7f, 1.35f}; h.sea = {70.7f, 1e9f}; h.slope = {0, 1.3f}; h.patch = .6f; h.grain = 36; h.group = 4; h.under = true; h.wind = .9f; h.lean = .4f; h.way = 1.f; put(L, {"kueste.macchia", kKueste, 3, 1.9f, 1.9f, false, true, 360, 0, S}, macchia, h); }
	{ Habit h; h.per = 110; h.size = {.7f, 1.25f}; h.sea = {70.5f, 1e9f}; h.wood = {0, .7f}; h.patch = .6f; h.grain = 40; h.group = 2; h.wind = .7f; h.slope = {0, .8f}; put(L, {"kueste.tamariske", kKueste, 3, 1.9f, 3.6f, false, true, 380, 0, S}, tamariske, h); }
	{ Habit h; h.under = true; h.per = 190; h.size = {.75f, 1.3f}; h.sea = {70.6f, 1e9f}; h.patch = .7f; h.grain = 30; h.group = 3; h.wind = .6f; h.slope = {0, .8f}; put(L, {"kueste.sanddorn", kKueste, 3, 1.5f, 2.3f, false, true, 340, 0, S}, sanddorn, h); }
	{ Habit h; h.kante = 2.2f; h.way = .6f; h.under = true; h.per = 1700; h.size = {.7f, 1.4f}; h.sea = {70.35f, 1e9f}; h.wood = {0, 1}; h.patch = .12f; h.grain = 22; h.band = 3; h.wind = .8f; h.slope = {0, 1.5f}; h.lean = .3f; put(L, {"kueste.duenenschopf", kKueste, 3, .9f, 1.5f, false, true, 260, 0, S}, duenenschopf, h); }
	{ Habit h; h.per = 20; h.size = {.6f, 1.5f}; h.sea = {70.9f, 1e9f}; h.slope = {0, 1.6f}; h.patch = .5f; h.grain = 45; h.group = 3; h.sink = .25f; h.lean = .3f; h.hue = 0; put(L, {"kueste.klippenfels", kKueste, 3, 2.7f, 3.6f, true, true, 460, 0, R}, klippenfels, h); }
	{ Habit h; h.per = 70; h.size = {.85f, 1.15f}; h.sea = {-3.2f, -.6f}; h.slope = {0, 1.5f}; h.patch = .5f; h.grain = 40; h.group = 2; h.lean = 0; h.way = 3; h.hue = 0; put(L, {"kueste.brandungsfels", kKueste, 3, 2.8f, 5.8f, true, true, 520, 0, R}, brandungsfels, h); }
	{ Habit h; h.per = 75; h.size = {.6f, 1.5f}; h.sea = {.1f, 71.2f}; h.slope = {0, 1}; h.patch = .6f; h.grain = 25; h.group = 3; h.sink = .2f; h.hue = 0; put(L, {"kueste.strandblock", kKueste, 3, 1.6f, 1.2f, true, false, 300, 0, R}, strandblock, h); }
	{ Habit h; h.per = 50; h.size = {.7f, 1.2f}; h.sea = {.15f, 70.6f}; h.slope = {0, .25f}; h.lean = 1; h.hue = 0; put(L, {"kueste.treibholz", kKueste, 3, 3.3f, 1.8f, true, true, 300, 0, R}, treibholz, h); }
	{ Habit h; h.per = 50; h.size = {.6f, 1.4f}; h.sea = {-1.2f, 70.3f}; h.slope = {0, .5f}; h.patch = .8f; h.grain = 18; h.group = 3; h.sink = .1f; h.hue = 0; put(L, {"kueste.korallenrest", kKueste, 3, 1.3f, 1.4f, false, false, 260, 0, R}, korallenrest, h); }
	{ Habit h; h.per = 14; h.size = {.7f, 1.3f}; h.sea = {.1f, 70.2f}; h.slope = {0, .3f}; h.patch = .4f; h.grain = 30; h.sink = .06f; h.lean = .6f; h.way = 2; h.hue = 0; put(L, {"kueste.tuempelfels", kKueste, 3, 2.9f, .6f, true, false, 300, 0, R}, tuempelfels, h); }
	{ Habit h; h.per = .3f; h.size = {.9f, 1.1f}; h.sea = {.3f, 72.5f}; h.slope = {0, .14f}; h.lean = .5f; h.way = 2; h.hue = 0; put(L, {"kueste.walgerippe", kKueste, 2, 11.5f, 4.4f, true, true, 620, 0, K}, walgerippe, h); }
	{ Habit h; h.slope = {0, 1.5f}; h.kante = 1.6f; h.per = 3000; h.size = {.7f, 1.4f}; h.sea = {70.35f, 1e9f}; h.patch = .15f; h.grain = 16; h.band = 2.5f; h.wind = .7f; h.wave = .2f; h.lean = .4f; put(L, {"kueste.strandhafer", kKueste, 3, .45f, .8f, false, true, 110}, strandhafer, h); }
	{ Habit h; h.per = 270; h.size = {.7f, 1.4f}; h.sea = {69.4f, 74}; h.patch = .5f; h.grain = 14; h.group = 2; h.lean = .3f; put(L, {"kueste.stranddistel", kKueste, 3, .4f, .6f, false, true, 70}, stranddistel, h); }
	{ Habit h; h.per = 720; h.size = {.7f, 1.4f}; h.sea = {69.6f, 1e9f}; h.wood = {0, .7f}; h.patch = .8f; h.grain = 12; h.group = 3; h.lean = .8f; put(L, {"kueste.grasnelke", kKueste, 3, .3f, .3f, false, true, 80}, grasnelke, h); }
	{ Habit h; h.per = 1100; h.size = {.7f, 1.5f}; h.sea = {.05f, 70.6f}; h.slope = {0, .3f}; h.patch = .7f; h.grain = 9; h.group = 3; h.lean = .9f; h.hue = .05f; put(L, {"kueste.muschelbank", kKueste, 3, .55f, .12f, false, false, 70}, muschelbank, h); }
	{ Habit h; h.per = 1000; h.size = {.8f, 1.7f}; h.sea = {.05f, 70.3f}; h.slope = {0, .3f}; h.patch = 1; h.grain = 6; h.band = 5; h.wind = 1; h.lean = .9f; put(L, {"kueste.spuelsaum", kKueste, 3, .9f, .1f, false, false, 80}, spuelsaum, h); }
	{ Habit h; h.per = 900; h.size = {.6f, 1.6f}; h.sea = {-.3f, 70.9f}; h.patch = .5f; h.grain = 9; h.lean = .9f; h.hue = .04f; put(L, {"kueste.kiesel", kKueste, 3, .6f, .15f, false, false, 70}, kiesel, h); }
	{ Habit h; h.per = 700; h.size = {.7f, 1.4f}; h.sea = {69.5f, 72.5f}; h.slope = {0, .5f}; h.patch = .55f; h.grain = 9; h.group = 2; h.lean = .9f; put(L, {"kueste.strandwinde", kKueste, 3, 1.1f, .15f, false, true, 85}, strandwinde, h); }
	{ Habit h; h.per = 1000; h.size = {.8f, 1.5f}; h.sea = {69.1f, 71.4f}; h.slope = {0, .14f}; h.patch = .45f; h.grain = 14; h.wind = 1; h.lean = .95f; h.hue = .03f; put(L, {"kueste.rippel", kKueste, 3, 1.8f, .05f, false, false, 75}, rippel, h); }
}
} // namespace aether::flora
