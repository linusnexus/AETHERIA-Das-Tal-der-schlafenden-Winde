// Kartenkacheln: Tuschelavierung auf Tuch, darueber Stiche. Jeder Stich haengt an einem Gitter ueber das ganze Blatt, darum passen Nachbarkacheln ohne Naht aneinander.
#include "Aether/MapPaint.h"
#include "Aether/Hollow.h"
#include "Aether/Isles.h"
#include "Aether/Terrain.h"
#include <memory>

namespace aether {
using namespace layout;
// ------------------------------------------------------------------ Hoehen
static const Terrain& vale() { static const std::unique_ptr<Terrain> t = [] { auto p = std::make_unique<Terrain>(); p->generate(); return p; }(); return *t; }
float mapGround(float x, float y) { const float r = len(V2{x, y}); if (r < 262.f) return vale().height(x, y); const float o = outland(x, y); return r > 300.f ? o : mix(vale().height(x, y), o, smooth(262.f, 300.f, r)); }
float mapWater(float x, float y) { float z = seaAt(x, y); if (len(V2{x - kLake.x, y - kLake.y}) < kLakeR + 5.f) z = std::max(z, kLake.z); if (len(V2{x - kPool.x, y - kPool.y}) < 12.f) z = std::max(z, kPool.z); return z; }

struct Relief { // Hoehen und Spiegel auf einem Raster ueber das ganze Blatt, stueckweise gefuellt. fein: 2.5 m, grob: 10 m
	float cell; int n, part; std::vector<float> h, w; std::vector<uint8_t> have;
	Relief(float c, int p) : cell(c), n(int(kMapHalf * 2 / c) + 1), part(p), h(size_t(n * n)), w(size_t(n * n)), have(size_t(((n - 1) / p + 1) * ((n - 1) / p + 1)), 0) {}
	void need(int i0, int j0, int i1, int j1) { // Knoten i nach +x, j nach +y
		const int m = (n - 1) / part + 1; auto c = [&](int v) { return std::clamp(v, 0, n - 1) / part; };
		for (int b = c(j0); b <= c(j1); ++b) for (int a = c(i0); a <= c(i1); ++a) { uint8_t& got = have[size_t(b * m + a)]; if (got) continue; got = 1;
			for (int j = b * part; j < std::min(n, (b + 1) * part); ++j) for (int i = a * part; i < std::min(n, (a + 1) * part); ++i) { const float x = float(i) * cell - kMapHalf, y = float(j) * cell - kMapHalf; const size_t k = size_t(j) * size_t(n) + size_t(i); const bool in = x * x + y * y < sqr(kLandR + 24.f); h[k] = in ? mapGround(x, y) : -14.f; w[k] = in ? mapWater(x, y) : -1e9f; } }
	}
	float at(float x, float y, float& wet) const { // kubischer B-Spline: die Hoehenlinien bleiben rund, auch wenn man weit hineingeht
		const float gx = clampf((x + kMapHalf) / cell, 1.f, float(n) - 2.001f), gy = clampf((y + kMapHalf) / cell, 1.f, float(n) - 2.001f); const int i = int(gx), j = int(gy); float a[4], b[4];
		auto ws = [](float t, float* q) { const float s = 1 - t; q[0] = s * s * s / 6; q[1] = (3 * t * t * t - 6 * t * t + 4) / 6; q[3] = t * t * t / 6; q[2] = 1 - q[0] - q[1] - q[3]; }; ws(gx - float(i), a); ws(gy - float(j), b);
		float v = 0; wet = -1e9f; for (int q = 0; q < 4; ++q) { const size_t row = size_t(j - 1 + q) * size_t(n) + size_t(i - 1); float s = 0; for (size_t p = 0; p < 4; ++p) s += h[row + p] * a[p]; v += s * b[q]; } for (size_t q = 0; q < 2; ++q) for (size_t p = 0; p < 2; ++p) wet = std::max(wet, w[(size_t(j) + q) * size_t(n) + size_t(i) + p]); return v;
	}
};
static Relief& relief(bool fine) { static std::unique_ptr<Relief> r[2]; auto& p = r[fine ? 1 : 0]; if (!p) p = fine ? std::make_unique<Relief>(2.5f, 32) : std::make_unique<Relief>(10.f, 32); return *p; }
static float valeFine(float x, float y) { // Tal aus der Naehe: sein eigenes Raster ist doppelt so fein
	const Terrain& t = vale(); const float gx = clampf((x + Terrain::kHalf) / Terrain::kCell, 1.f, float(Terrain::N) - 2.001f), gy = clampf((y + Terrain::kHalf) / Terrain::kCell, 1.f, float(Terrain::N) - 2.001f); const int i = int(gx), j = int(gy); const float u = gx - float(i), v = gy - float(j);
	auto ws = [](float s, float* q) { const float r = 1 - s; q[0] = r * r * r / 6; q[1] = (3 * s * s * s - 6 * s * s + 4) / 6; q[3] = s * s * s / 6; q[2] = 1 - q[0] - q[1] - q[3]; }; float a[4], b[4]; ws(u, a); ws(v, b); float o = 0; for (int q = 0; q < 4; ++q) for (int p = 0; p < 4; ++p) o += t.at(i - 1 + p, j - 1 + q) * a[p] * b[q]; return o;
}

// ------------------------------------------------------------------ Faeden
static constexpr V2 kToLight{-.7071f, -.7071f}; // Licht von oben links, wie auf jeder guten Karte
static Col rgb(uint32_t h) { return {float(h >> 16 & 255) / 255.f, float(h >> 8 & 255) / 255.f, float(h & 255) / 255.f, 1}; }
static Col blend(Col a, Col b, float t) { return {mix(a.r, b.r, t), mix(a.g, b.g, t), mix(a.b, b.b, t), 1}; }
static Col tone(Col c, float k) { return {c.r * k, c.g * k, c.b * k, 1}; }
struct Cloth { // eine Kachel, vormultipliziert
	std::vector<float> c = std::vector<float>(size_t(kMapPx) * kMapPx * 4, 0.f);
	void dab(int x, int y, Col k, float a) { if (a <= .004f) return; a = std::min(a, 1.f); float* q = &c[(size_t(y) * kMapPx + size_t(x)) * 4]; const float r = 1 - a; q[0] = q[0] * r + std::min(k.r, 1.f) * a; q[1] = q[1] * r + std::min(k.g, 1.f) * a; q[2] = q[2] * r + std::min(k.b, 1.f) * a; q[3] = q[3] * r + a; }
	// Faden oder Tuschestrich ueber drei Punkte, w0 und w1: Breite an den Enden, yarn 0 Tusche .. 1 gedrehter Faden mit Rundung
	void curve(V2 p0, V2 p1, V2 p2, float w0, float w1, Col k, float a, float yarn) {
		const float hw = std::max(w0, w1) * .5f + 1.f; const int x0 = std::max(0, int(std::floor(std::min({p0.x, p1.x, p2.x}) - hw))), x1 = std::min(kMapPx - 1, int(std::ceil(std::max({p0.x, p1.x, p2.x}) + hw))), y0 = std::max(0, int(std::floor(std::min({p0.y, p1.y, p2.y}) - hw))), y1 = std::min(kMapPx - 1, int(std::ceil(std::max({p0.y, p1.y, p2.y}) + hw))); if (x0 > x1 || y0 > y1) return;
		const float L = len(p1 - p0) + len(p2 - p1); const V2 bend = p0 + p2 - p1 * 2.f; const int n = len(bend) < .5f ? 1 : std::clamp(int(L / 3.f), 2, 7); V2 s[8]; for (int i = 0; i <= n; ++i) { const float t = float(i) / float(n); s[i] = mix(mix(p0, p1, t), mix(p1, p2, t), t); }
		for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) { const V2 p{float(x) + .5f, float(y) + .5f}; float best = 1e9f, bt = 0, side = 0; V2 bn{};
			for (int i = 0; i < n; ++i) { const V2 d = s[i + 1] - s[i], e = p - s[i]; const float q = dot(d, d), t = q > 1e-6f ? sat(dot(e, d) / q) : 0; const float dd = len(e - d * t) - mix(w0, w1, (float(i) + t) / float(n)) * .5f; if (dd < best) { best = dd; bt = (float(i) + t) / float(n); const float l = std::sqrt(std::max(q, 1e-6f)); bn = {-d.y / l, d.x / l}; side = dot(e, bn); } }
			const float cov = sat(.5f - best); if (cov <= 0) continue; float v = 1; if (yarn > 0) { const float w = std::max(.6f, mix(w0, w1, bt)), n2 = clampf(side / (w * .5f + .3f), -1, 1); v += yarn * (.30f * n2 * dot(bn, kToLight) + .10f * (1 - n2 * n2) - .05f - .20f * smooth(.78f, 1.f, std::fabs(2 * bt - 1)) * smooth(3.f, 8.f, L)); if (w > 1.9f) v += yarn * .075f * std::sin((bt * L + side * 1.1f) * 2.3f) * sat(w - 1.9f); }
			dab(x, y, tone(k, v), a * cov); }
	}
	void line(V2 p, V2 q, float w, Col k, float a, float yarn) { curve(p, mix(p, q, .5f), q, w, w, k, a, yarn); }
	void knot(V2 p, float r, Col k, float a, float yarn) { // Knoetchenstich
		for (int y = std::max(0, int(p.y - r - 1)); y <= std::min(kMapPx - 1, int(p.y + r + 1)); ++y) for (int x = std::max(0, int(p.x - r - 1)); x <= std::min(kMapPx - 1, int(p.x + r + 1)); ++x) { const V2 e = V2{float(x) + .5f, float(y) + .5f} - p; const float d = len(e), cov = sat(r - d + .5f); if (cov <= 0) continue; dab(x, y, tone(k, 1 + yarn * (.34f * dot(e, kToLight) / std::max(r, .5f) + .06f)), a * cov); }
	}
	void shape(const V2* q, int n, Col k, float a) { // gefuelltes Vieleck, erhaben gewoelbt, Umlauf gleichgueltig
		float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f, area = 0; for (int i = 0; i < n; ++i) { const V2 u = q[i], v = q[(i + 1) % n]; x0 = std::min(x0, u.x); x1 = std::max(x1, u.x); y0 = std::min(y0, u.y); y1 = std::max(y1, u.y); area += u.x * v.y - v.x * u.y; } const float sg = area < 0 ? -1.f : 1.f;
		for (int y = std::max(0, int(y0 - 1)); y <= std::min(kMapPx - 1, int(y1 + 1)); ++y) for (int x = std::max(0, int(x0 - 1)); x <= std::min(kMapPx - 1, int(x1 + 1)); ++x) { const V2 p{float(x) + .5f, float(y) + .5f}; float d = 1e9f; for (int i = 0; i < n; ++i) { const V2 u = q[i], v = q[(i + 1) % n] - u; const float l = len(v); if (l > 1e-4f) d = std::min(d, sg * (v.x * (p.y - u.y) - v.y * (p.x - u.x)) / l); } dab(x, y, k, a * sat(d + .5f)); }
	}
};

// ------------------------------------------------------------------ Farben und Bewuchs je Flicken
enum class Bush : uint8_t { None, Larch, Spruce, Leaf, Dark, Thorn, Tuft, Reed, Shard, Snow, Dead, Dune, Gold, Fungus };
struct Dye { uint32_t low, high, ink; Bush a, b; float dense; };
static const Dye kDyes[kLands] = {
	{0xa5b783, 0xcbc7a6, 0x453e50, Bush::Larch, Bush::Spruce, 1.f},   // Tal
	{0x83a593, 0xb4c4b8, 0x34454a, Bush::Dark, Bush::Spruce, 1.3f},   // Nebelwald
	{0xdcc79c, 0xcdc3a8, 0x54504e, Bush::Reed, Bush::Leaf, .55f},     // Kueste
	{0xd6b867, 0xd9cb97, 0x5e4e37, Bush::Tuft, Bush::Tuft, .95f},     // Grasmeer
	{0x97a56d, 0xc6b092, 0x4d3946, Bush::Thorn, Bush::Leaf, 1.1f},    // Dornenwald
	{0xabaec6, 0xdcd8e2, 0x3b4260, Bush::Shard, Bush::Spruce, .5f},   // Glasgrat
	{0xc4d6e3, 0xf5f7f7, 0x44608a, Bush::Snow, Bush::Snow, .8f},      // Frostgipfel
	{0x94827f, 0x75696f, 0x2c272d, Bush::Dead, Bush::Dead, .5f},      // Aschelande
	{0xe2ba70, 0xf0dcab, 0x7b5433, Bush::Dune, Bush::Dune, .8f},      // Wueste der Uhren
};
static const Dye kPlanDyes[] = { // Sturmreich, Kristallabgrund, Vergessene Stadt, Spiegelreich, Leere, Gerippe, Tintenarchiv, Mondgarten
	{0xb9a08c, 0xe6d3b4, 0x3d3444, Bush::None, Bush::None, 0}, {0x3a4a7c, 0x7f86c4, 0xcfd8f4, Bush::Shard, Bush::Shard, .55f}, {0x4a5a50, 0x8d9a84, 0xd8d2b8, Bush::Leaf, Bush::Dark, .5f}, {0xc3c8ce, 0xe9ebee, 0x565c70, Bush::Dead, Bush::Dead, .35f}, {0x4b4668, 0x837da6, 0xe4dcf0, Bush::None, Bush::None, 0},
	{0x7d7a4c, 0xe0d3ae, 0x4a3a30, Bush::Tuft, Bush::Reed, .6f} /* Gerippe */, {0xcdbf9f, 0xefe6cf, 0x2a3350, Bush::Leaf, Bush::None, .3f} /* Archiv */, {0x6c7488, 0xc9ccd4, 0xf2ecd8, Bush::Dune, Bush::Shard, .4f} /* Mondgarten */};
static const Dye kSkyDye{0xb9cc9a, 0xf0e8cf, 0x8a7444, Bush::Gold, Bush::Leaf, .8f}, kDeepDye{0x2c5a62, 0x54528a, 0xb4c6d4, Bush::Fungus, Bush::Shard, .7f};
static const Col kWaterLow = rgb(0x9fcbc6), kWaterDeep = rgb(0x4f8ba0), kWaterInk = rgb(0x2b5468), kPrint = rgb(0x7f97b8), kSnow = rgb(0xfbfaf4);

static float woodsAt(int land, float x, float y) { // 0..1: wie dicht hier Bewuchs steht. Im Tal dieselbe Regel wie World::buildFlora
	if (land == 0) return smooth(.0f, .10f, fbm(x * .02f, y * .02f, 3, 91) - .02f - .35f * smooth(60.f, 25.f, len(V2{(x - 5) * .7f, y - 30})));
	return kDyes[land].dense * smooth(-.16f, .20f, fbm(x * .011f, y * .011f, 3, 400u + uint32_t(land)));
}
static float gate(int x, int y, uint32_t s) { return hash2(x, y, s); }

struct Glyph { V2 p; float h; Bush k; uint32_t r; Col dye; };
static void plant(Cloth& C, const Glyph& g) { // kleine gestickte Pflanze, Fuss bei p, Hoehe h in Bildpunkten
	Rng r(g.r); const float h = g.h, w = std::max(1.f, h * .13f); const V2 p = g.p; auto P = [&](float x, float y) { return V2{p.x + x * h, p.y - y * h}; }; const Col shade = rgb(0x2f2a3a); const float jig = r.range(-.05f, .05f);
	auto ground = [&](float rx) { C.curve(P(-rx * .2f, -.02f), P(rx * .7f, -.05f), P(rx * 1.6f, -.02f), h * .10f, h * .04f, shade, .26f, 0); };
	auto conifer = [&](Col c, float wide, int rows, float droop, Col lite) { ground(wide); C.line(P(0, 0), P(0, .3f), std::max(1.f, h * .09f), rgb(0x5b4636), 1, .7f); const V2 t[3] = {P(jig, 1.02f), P(-wide, .14f), P(wide, .14f)}; C.shape(t, 3, tone(c, .62f), .96f);
		for (int i = 0; i < rows; ++i) { const float f = (float(i) + .35f) / float(rows), y = mix(.98f, .26f, f), hw = wide * mix(.16f, 1.12f, f); C.curve(P(jig * (1 - f), y), P(-hw * .5f, y - droop * .55f), P(-hw, y - droop), w * .85f, w * .7f, blend(c, lite, .55f * r.f()), 1, 1); C.curve(P(jig * (1 - f), y), P(hw * .5f, y - droop * .55f), P(hw, y - droop), w * .85f, w * .7f, tone(c, r.range(.66f, .80f)), 1, 1); } };
	const int rows = std::clamp(int(h / 3.4f), 3, 6);
	switch (g.k) {
	case Bush::Larch: conifer(blend(rgb(0x93a24c), rgb(0xc9a23f), r.f() * r.f()), .27f, rows, .11f, rgb(0xdcc36a)); break;
	case Bush::Spruce: conifer(rgb(0x4f7a55), .30f, rows, .15f, rgb(0x7fa56f)); break;
	case Bush::Dark: conifer(blend(rgb(0x3d6757), rgb(0x55806a), r.f()), .33f, rows, .17f, rgb(0x79a48a)); break;
	case Bush::Snow: { conifer(rgb(0x5d8391), .29f, rows, .15f, rgb(0xf4f8f8)); C.curve(P(jig, 1.02f), P(-.10f, .74f), P(-.22f, .52f), w * .9f, w * .6f, kSnow, .95f, .6f); break; }
	case Bush::Leaf: case Bush::Thorn: case Bush::Gold: { const Col c = g.k == Bush::Leaf ? blend(rgb(0x7f9a55), rgb(0xa8a552), r.f()) : g.k == Bush::Gold ? blend(rgb(0xd6b45a), rgb(0xf0dc9a), r.f()) : rgb(0x566f45); const float R = g.k == Bush::Thorn ? .34f : .33f, cy = g.k == Bush::Thorn ? .34f : .60f; ground(.3f); if (g.k != Bush::Thorn) C.line(P(0, 0), P(0, .4f), std::max(1.f, h * .10f), rgb(0x5b4636), 1, .7f);
		C.knot(P(0, cy), R * h, tone(c, .64f), 1, .5f); const int n = h < 9 ? 4 : 9; for (int i = 0; i < n; ++i) { const float a = kTau * (float(i) + r.f() * .7f) / float(n), d = R * r.range(.25f, .72f); C.knot(P(std::cos(a) * d - .03f, cy + std::sin(a) * d + .04f), std::max(.8f, h * r.range(.09f, .13f)), tone(c, r.range(.86f, 1.18f)), 1, 1); }
		if (g.k == Bush::Thorn) { for (int i = 0; i < 4; ++i) { const float a = kPi * (.12f + .25f * float(i)) + r.range(-.1f, .1f); C.curve(P(std::cos(a) * R * .8f, cy + std::sin(a) * R * .8f), P(std::cos(a) * R * 1.15f, cy + std::sin(a) * R * 1.15f), P(std::cos(a + .3f) * R * 1.5f, cy + std::sin(a + .3f) * R * 1.5f), w * .8f, .5f, rgb(0x5a4048), 1, .6f); } if (r.f() < .5f) C.knot(P(r.range(-.15f, .1f), cy + r.range(0, .18f)), std::max(1.f, h * .13f), rgb(0xd98a9c), 1, 1); } break; }
	case Bush::Tuft: { const int n = h < 8 ? 3 : 5; for (int i = 0; i < n; ++i) { const float a = mix(-.5f, .62f, float(i) / float(n - 1)) + r.range(-.08f, .08f), l = r.range(.55f, .85f); C.curve(P(a * .12f, 0), P(a * .3f, l * .6f), P(a * .85f + .12f, l), w * 1.05f, .6f, blend(rgb(0xa8842f), rgb(0xe9d28a), r.f()), 1, 1); } break; }
	case Bush::Reed: for (int i = 0; i < 3; ++i) { const float x = (float(i) - 1) * .16f, l = r.range(.6f, .95f); C.curve(P(x, 0), P(x, l * .5f), P(x + .09f, l), w * .8f, w * .5f, rgb(0x7d8a55), 1, 1); C.line(P(x + .07f, l * .78f), P(x + .09f, l), std::max(1.2f, h * .13f), rgb(0x7a5638), 1, 1); } break;
	case Bush::Shard: { ground(.2f); for (int i = 0; i < 2; ++i) { const float x = i ? r.range(.12f, .2f) : -.05f, l = i ? r.range(.4f, .55f) : r.range(.75f, .95f), q = i ? .10f : .14f, le = r.range(-.08f, .08f); const V2 a[3] = {P(x + le, l), P(x - q, .06f), P(x, 0)}, b[3] = {P(x + le, l), P(x, 0), P(x + q, .10f)}; C.shape(a, 3, rgb(0xe6f0fb), .97f); C.shape(b, 3, g.dye.b > .7f ? rgb(0x7f9cc4) : rgb(0x6f7fc4), .97f); C.line(a[0], a[2], .8f, rgb(0x5a6a94), .8f, 0); } break; }
	case Bush::Dead: { ground(.16f); const Col c = rgb(0x3a3238); C.curve(P(0, 0), P(.03f, .4f), P(jig, .72f), w * 1.1f, w * .7f, c, 1, .6f); C.curve(P(.01f, .38f), P(-.14f, .56f), P(-.2f, .8f), w * .8f, .6f, c, 1, .5f); C.curve(P(.02f, .5f), P(.14f, .62f), P(.24f, .92f), w * .8f, .6f, c, 1, .5f); if (r.f() < .22f) C.knot(P(.02f, .1f), std::max(.9f, h * .07f), rgb(0xf08a3c), 1, 1); break; }
	case Bush::Dune: { const float l = r.range(.6f, 1.f); C.curve(P(-l * .7f, 0), P(-.02f, .46f), P(l * .75f, .05f), .7f, w * 1.1f, rgb(0xa9783f), .85f, .8f); C.curve(P(-l * .3f, -.07f), P(.08f, .16f), P(l * .55f, -.10f), .6f, w * .7f, rgb(0xc89a5a), .7f, .6f); break; }
	case Bush::Fungus: { const Col c = r.f() < .6f ? rgb(0x59d0c0) : rgb(0xf0b45a); C.curve(P(0, 0), P(.03f, .3f), P(0, .6f), w, w * .8f, rgb(0xb9b2d8), 1, .8f); C.curve(P(-.30f, .52f), P(0, 1.0f), P(.30f, .52f), w * 1.3f, w * 1.3f, c, 1, 1); break; }
	case Bush::None: break;
	}
}

// ------------------------------------------------------------------ Plaene der Orte hinter den Portalen
namespace { struct Plan { V2 lo; float cell = 0, lake = -1e9f; int nx = 0, ny = 0; std::vector<float> h, in; }; } // in: Meter bis zum Rand des Bodens, draussen negativ
static Plan& planOf(MapLeaf s) { static Plan p[5]; return p[size_t(std::clamp(int(s) - int(MapLeaf::Sturm), 0, 4))]; }
void mapPlan(MapLeaf s, V2 lo, float cell, int nx, int ny, float lake, std::vector<float> h) {
	Plan& P = planOf(s); if (s < MapLeaf::Sturm || nx < 3 || ny < 3 || h.size() != size_t(nx * ny)) return; P = {lo, cell, lake, nx, ny, std::move(h), {}}; const size_t n = P.h.size(); std::vector<uint8_t> land(n); for (size_t k = 0; k < n; ++k) land[k] = P.h[k] > -1e8f;
	std::vector<float> d[2]; for (int w = 0; w < 2; ++w) { auto& a = d[w]; a.assign(n, 1e6f); for (int j = 0; j < ny; ++j) for (int i = 0; i < nx; ++i) { const size_t k = size_t(j * nx + i); if (land[k] == w) a[k] = 0; } // Abstand zur anderen Art, zweimal darueber gestrichen
		auto low = [&](size_t k, size_t q, float c) { a[k] = std::min(a[k], a[q] + c); }; for (int j = 1; j < ny; ++j) for (int i = 0; i < nx; ++i) { const size_t k = size_t(j * nx + i), u = k - size_t(nx); low(k, u, 1); if (i) { low(k, k - 1, 1); low(k, u - 1, 1.41f); } if (i < nx - 1) low(k, u + 1, 1.41f); } for (int j = ny - 2; j >= 0; --j) for (int i = nx - 1; i >= 0; --i) { const size_t k = size_t(j * nx + i), u = k + size_t(nx); low(k, u, 1); if (i < nx - 1) { low(k, k + 1, 1); low(k, u + 1, 1.41f); } if (i) low(k, u - 1, 1.41f); } }
	P.in.resize(n); for (size_t k = 0; k < n; ++k) P.in[k] = (land[k] ? d[0][k] - .5f : .5f - d[1][k]) * cell; // land: naechste Zelle ohne Boden, sonst naechste mit Boden
	for (int it = 0; it < 40; ++it) { bool any = false; std::vector<float> o = P.h; for (int j = 0; j < ny; ++j) for (int i = 0; i < nx; ++i) { const size_t k = size_t(j * nx + i); if (o[k] > -1e8f) continue; float sum = 0; int c = 0; for (const auto& [a, b] : {std::pair{-1, 0}, {1, 0}, {0, -1}, {0, 1}}) { const int x = i + a, y = j + b; if (x < 0 || y < 0 || x >= nx || y >= ny) continue; const float v = o[size_t(y * nx + x)]; if (v > -1e8f) { sum += v; ++c; } } if (c) { P.h[k] = sum / float(c) - 1.5f; any = true; } } if (!any) break; } for (float& v : P.h) if (v < -1e8f) v = 0; // Hoehen ein Stueck ueber den Rand hinaus, damit dort keine Wand entsteht
}
static float planAt(const Plan& P, const std::vector<float>& a, V2 p) { const float x = clampf((p.x - P.lo.x) / P.cell, 0, float(P.nx) - 1.001f), y = clampf((p.y - P.lo.y) / P.cell, 0, float(P.ny) - 1.001f); const int i = int(x), j = int(y); const float u = smooth(0, 1, x - float(i)), v = smooth(0, 1, y - float(j)); const size_t k = size_t(j * P.nx + i), m = size_t(P.nx); return mix(mix(a[k], a[k + 1], u), mix(a[k + m], a[k + m + 1], u), v); }

// ------------------------------------------------------------------ Kachel
namespace { struct Flow { std::vector<V2> p; std::vector<float> w, s; bool old = false; }; } // Fluss oder Weg auf dem Blatt: Meter, halbe Breite, Lauflaenge; old: aus dem Tal
static const std::vector<Flow>& flows() {
	static const std::vector<Flow> all = [] { std::vector<Flow> o; auto add = [&](auto&& pt, size_t n, bool old) { Flow f; f.old = old; float s = 0; for (size_t i = 0; i < n; ++i) { V2 p; float w; pt(i, p, w); if (i) s += len(mapUv(p) - f.p.back()); f.p.push_back(mapUv(p)); f.w.push_back(w); f.s.push_back(s); } o.push_back(std::move(f)); };
		for (const Polyline& l : vale().streams) add([&](size_t i, V2& p, float& w) { p = l.pts[i].p.xy(); w = l.pts[i].w; }, l.pts.size(), true);
		for (const LandRiver& l : landRivers()) add([&](size_t i, V2& p, float& w) { p = l.pts[i].xy(); w = l.w[i]; }, l.pts.size(), false); return o; }();
	return all;
}
static const std::vector<Flow>& ways() { static const std::vector<Flow> all = [] { std::vector<Flow> o; for (const Polyline& l : vale().trails) { Flow f; for (const PolyPt& p : l.pts) { f.p.push_back(mapUv(p.p.xy())); f.w.push_back(p.w); } o.push_back(std::move(f)); } for (const LandWay& l : landWays()) { Flow f; for (V2 p : l.pts) { f.p.push_back(mapUv(p)); f.w.push_back(l.w); } o.push_back(std::move(f)); } return o; }(); return all; }

namespace { struct Tile {
	static constexpr int M = 44, W = kMapPx + 2 * M; // Rand, damit Stiche und Uferlinien der Nachbarn stimmen
	MapLeaf sheet; float mpp; int ox, oy; const MapKnown* known; std::vector<float> h, wet, gx, gy, in, shore; std::vector<uint8_t> occ; Cloth C; // ox, oy: Blattpunkt der Ecke mit Rand. in: Meter bis zum Rand der Welt. gx, gy: Meter je Punkt
	Tile(MapLeaf s, int z, int tx, int ty, const MapKnown* k) : sheet(s), mpp(10.f / float(1 << z)), ox(tx * kMapPx - M), oy(ty * kMapPx - M), known(k && !k->cell.empty() ? k : nullptr), h(size_t(W * W)), wet(size_t(W * W), -1e9f), gx(size_t(W * W)), gy(size_t(W * W)), in(size_t(W * W)), shore(size_t(W * W), -1.f), occ(size_t(W * W), 0) {}
	V2 uv(float X, float Y) const { return {(X + float(ox)) * mpp, (Y + float(oy)) * mpp}; } // Punkt im gerandeten Feld -> Meter auf dem Blatt
	V2 loc(V2 m) const { return {m.x / mpp - float(ox), m.y / mpp - float(oy)}; }
	float bil(const std::vector<float>& a, V2 p) const { const float x = clampf(p.x - .5f, 0, float(W) - 1.001f), y = clampf(p.y - .5f, 0, float(W) - 1.001f); const int i = int(x), j = int(y); const float u = x - float(i), v = y - float(j); const size_t k = size_t(j * W + i); return mix(mix(a[k], a[k + 1], u), mix(a[k + W], a[k + W + 1], u), v); }
	bool inside(V2 p) const { return p.x > 1 && p.y > 1 && p.x < float(W) - 1 && p.y < float(W) - 1; }
	float state(V2 m, int want) const { // geglaettet 0..1: Anteil der Zellen ringsum, die mindestens so weit sind
		if (!known) return 1; const float x = m.x / kMapCell - .5f, y = m.y / kMapCell - .5f; const int i = int(std::floor(x)), j = int(std::floor(y)); const float u = x - float(i), v = y - float(j); auto c = [&](int a, int b) { return a >= 0 && b >= 0 && a < kMapCells && b < kMapCells && int(known->cell[size_t(b * kMapCells + a)]) >= want ? 1.f : 0.f; }; return mix(mix(c(i, j), c(i + 1, j), u), mix(c(i, j + 1), c(i + 1, j + 1), u), v); }
	float sewn(V2 m) const { return state(m, 2); }
	void fields() {
		if (sheet == MapLeaf::Land) { Relief& R = relief(mpp <= 2.51f); const V2 a = mapXy(uv(0, float(W))), b = mapXy(uv(float(W), 0)); const auto g = [&](float v) { return int((v + kMapHalf) / R.cell); }; R.need(g(a.x) - 2, g(a.y) - 2, g(b.x) + 3, g(b.y) + 3); }
		for (int j = 0; j < W; ++j) for (int i = 0; i < W; ++i) { const size_t k = size_t(j * W + i); const V2 m = uv(float(i) + .5f, float(j) + .5f), p = mapXy(m); const float r = len(p);
			if (sheet == MapLeaf::Land) { in[k] = landEdge(std::atan2(p.y, p.x)) - r; if (in[k] < -120.f) { h[k] = -14; continue; } h[k] = relief(mpp <= 2.51f).at(p.x, p.y, wet[k]); if (mpp < 1.f && r < 296.f) h[k] = mix(valeFine(p.x, p.y), h[k], smooth(255.f, 295.f, r)); }
			else if (sheet == MapLeaf::Sky) { float best = -1e9f, top = 0; for (size_t q = 0; q < isles().size(); ++q) { const Isle& I = isles()[q]; if (len(V2{p.x - I.c.x, p.y - I.c.y}) > I.R * 1.5f + 30.f) continue; const float d = (1 - isleRim(q, p.x, p.y)) * I.R; if (d > best) { best = d; top = isleTop(q, p.x, p.y); } } in[k] = std::max(best, -200.f); h[k] = best > -12.f ? top - (best < 0 ? -best * 2.f : 0) : 0; if (len(V2{p.x - kSkyLake.x, p.y - kSkyLake.y}) < kSkyLakeR + 3.f) wet[k] = kSkyLake.z; }
			else if (sheet != MapLeaf::Deep) { const Plan& P = planOf(sheet); in[k] = -200; if (P.nx && p.x >= P.lo.x && p.y >= P.lo.y && p.x <= P.lo.x + P.cell * float(P.nx - 1) && p.y <= P.lo.y + P.cell * float(P.ny - 1)) { in[k] = planAt(P, P.in, p); h[k] = planAt(P, P.h, p); if (h[k] < P.lake + 3.f) wet[k] = P.lake; } }
			else { in[k] = (1 - hollowRim(p.x, p.y)) * kDeepRY; h[k] = in[k] > -30.f ? hollowFloor(p.x, p.y) : -396.f; if (len(V2{p.x - kBlackLake.x, p.y - kBlackLake.y}) < kBlackLakeR + 4.f) wet[k] = kBlackLake.z; } }
		for (int j = 0; j < W; ++j) for (int i = 0; i < W; ++i) { const size_t k = size_t(j * W + i); const size_t l = size_t(j * W + std::max(0, i - 1)), r = size_t(j * W + std::min(W - 1, i + 1)), u = size_t(std::max(0, j - 1) * W + i), d = size_t(std::min(W - 1, j + 1) * W + i); gx[k] = (h[r] - h[l]) * .5f; gy[k] = (h[d] - h[u]) * .5f; }
		// Abstand zum Ufer in Punkten: am Rand aus der Tiefe selbst, weiter draussen gezaehlt
		bool any = false; for (size_t k = 0; k < h.size(); ++k) if (wet[k] > h[k] && in[k] > 0) { any = true; shore[k] = 1e6f; } if (!any) return;
		for (int j = 1; j < W - 1; ++j) for (int i = 1; i < W - 1; ++i) { const size_t k = size_t(j * W + i); if (shore[k] < 0) continue; if (shore[k - 1] < 0 || shore[k + 1] < 0 || shore[k - W] < 0 || shore[k + W] < 0) shore[k] = clampf((wet[k] - h[k]) / std::max(1e-3f, std::sqrt(gx[k] * gx[k] + gy[k] * gy[k])), .05f, 1.4f); }
		auto relax = [&](size_t k, size_t q, float c) { if (shore[k] >= 0) shore[k] = std::min(shore[k], std::max(0.f, shore[q]) + c); }; for (int j = 1; j < W - 1; ++j) for (int i = 1; i < W - 1; ++i) { const size_t k = size_t(j * W + i); if (shore[k] <= 1.4f) continue; relax(k, k - 1, 1); relax(k, k - W, 1); relax(k, k - W - 1, 1.41f); relax(k, k - W + 1, 1.41f); }
		for (int j = W - 2; j > 0; --j) for (int i = W - 2; i > 0; --i) { const size_t k = size_t(j * W + i); if (shore[k] <= 1.4f) continue; relax(k, k + 1, 1); relax(k, k + W, 1); relax(k, k + W + 1, 1.41f); relax(k, k + W - 1, 1.41f); }
	}
	void block(const std::vector<Flow>& f, float extra) { for (const Flow& l : f) for (size_t i = 0; i + 1 < l.p.size(); ++i) { const V2 a = loc(l.p[i]), b = loc(l.p[i + 1]); const float r = l.w[i] / mpp + extra; if (std::max(a.x, b.x) < -r || std::max(a.y, b.y) < -r || std::min(a.x, b.x) > float(W) + r || std::min(a.y, b.y) > float(W) + r) continue; const int n = std::max(1, int(len(b - a) / 2)); for (int q = 0; q <= n; ++q) { const V2 p = mix(a, b, float(q) / float(n)); for (int y = std::max(0, int(p.y - r)); y <= std::min(W - 1, int(p.y + r)); ++y) for (int x = std::max(0, int(p.x - r)); x <= std::min(W - 1, int(p.x + r)); ++x) occ[size_t(y * W + x)] = 1; } } }
	bool taken(V2 p) const { return !inside(p) || occ[size_t(int(p.y) * W + int(p.x))]; }
	Dye dye(int land) const { return sheet == MapLeaf::Land ? kDyes[land] : sheet == MapLeaf::Sky ? kSkyDye : sheet == MapLeaf::Deep ? kDeepDye : kPlanDyes[int(sheet) - int(MapLeaf::Sturm)]; }
	bool dark() const { return sheet == MapLeaf::Deep || sheet == MapLeaf::Kristall || sheet == MapLeaf::Stadt || sheet == MapLeaf::Leere || sheet == MapLeaf::Mond; } // dunkles Tuch

	void wash() { // Grundfarbe: Flicken gehen am Saum ineinander ueber, Schattenseiten kuehl, Lichtseiten hell, Raender dunkler wie getrocknete Farbe
		constexpr int S = 4, N = W / S + 2; std::vector<Col> lo(size_t(N * N)), hi(size_t(N * N)), ink(size_t(N * N)); std::vector<float> kn(size_t(N * N));
		for (int j = 0; j < N; ++j) for (int i = 0; i < N; ++i) { const size_t k = size_t(j * N + i); const V2 m = uv(float(i * S), float(j * S)), p = mapXy(m); kn[k] = sewn(m); float w[kLands] = {1}; if (sheet == MapLeaf::Land) landMix(p.x, p.y, w); Col a{0, 0, 0, 1}, b = a, c = a; for (size_t q = 0; q < kLands; ++q) if (w[q] > .002f) { const Dye d = dye(int(q)); auto add = [&](Col& o, uint32_t v) { const Col t = rgb(v); o.r += t.r * w[q]; o.g += t.g * w[q]; o.b += t.b * w[q]; }; add(a, d.low); add(b, d.high); add(c, d.ink); } lo[k] = a; hi[k] = b; ink[k] = c; }
		auto tex = [&](const std::vector<Col>& t, float x, float y) { const int i = int(x), j = int(y); const float u = x - float(i), v = y - float(j); const size_t k = size_t(j * N + i); return blend(blend(t[k], t[k + 1], u), blend(t[k + N], t[k + N + 1], u), v); };
		const bool deep = dark();
		for (int y = 0; y < kMapPx; ++y) for (int x = 0; x < kMapPx; ++x) { const size_t k = size_t((y + M) * W + x + M); if (in[k] < 0) continue; const float fx = (float(x + M) + .5f) / S, fy = (float(y + M) + .5f) / S; const float K = [&] { const int i = int(fx), j = int(fy); const float u = fx - float(i), v = fy - float(j); const size_t q = size_t(j * N + i); return mix(mix(kn[q], kn[q + 1], u), mix(kn[q + N], kn[q + N + 1], u), v); }();
			const int X = x + ox + M, Y = y + oy + M; const float grain = vnoise(float(X) * .35f, float(Y) * .35f, 11) * .5f + vnoise(float(X) * .06f, float(Y) * .06f, 12) * .5f; const float edge = smooth(.30f, .62f, K + (grain - .5f) * .35f); if (edge <= 0) continue;
			const V2 g{gx[k] / mpp, gy[k] / mpp}; const float lit = -dot(g, kToLight), alt = sheet == MapLeaf::Land ? smooth(30.f, 150.f, h[k]) : .4f; Col c = blend(tex(lo, fx, fy), tex(hi, fx, fy), alt * .85f + .15f * grain); c = lit < 0 ? blend(c, tex(ink, fx, fy), .55f * smooth(.05f, 1.1f, -lit)) : blend(c, deep ? rgb(0x9fd6d2) : kSnow, .42f * smooth(.03f, .9f, lit));
			const float rim = smooth(5.f, .5f, in[k] / mpp) * .35f + (edge < 1 ? .22f * bump(edge, 0, .5f, 1) : 0); C.dab(x, y, blend(c, tex(ink, fx, fy), rim), edge * mix(.62f, .82f, grain)); }
	}
	void seams() { // Ueberwendlingsstich: die Laender sind Flicken, zusammengenaeht
		if (sheet != MapLeaf::Land) return; const float c = 6.5f; const int i0 = int(std::floor(float(ox) / c)), i1 = int(std::ceil(float(ox + W) / c)), j0 = int(std::floor(float(oy) / c)), j1 = int(std::ceil(float(oy + W) / c));
		for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) { V2 q{(float(i) + .5f) * c - float(ox), (float(j) + .5f) * c - float(oy)}; const V2 w0 = mapXy(uv(q.x, q.y)); const float r = len(w0); if (r > 1230.f) continue; float w[kLands]; landMix(w0.x, w0.y, w); size_t a = 0; for (size_t k = 1; k < kLands; ++k) if (w[k] > w[a]) a = k; size_t b = a ? 0 : 1; for (size_t k = 0; k < kLands; ++k) if (k != a && w[k] > w[b]) b = k; if (w[a] > .985f) continue; if (a > b) std::swap(a, b);
			auto F = [&](V2 p) { const V2 t = mapXy(uv(p.x, p.y)); float v[kLands]; landMix(t.x, t.y, v); return v[a] - v[b]; }; const float f = w[a] - w[b]; const V2 g{F(q + V2{1.5f, 0}) - f, F(q + V2{0, 1.5f}) - f}; const float g2 = dot(g, g); if (g2 < 1e-9f) continue; const V2 st = g * (-1.5f * f / g2); if (std::max(std::fabs(st.x), std::fabs(st.y)) > c * .5f) continue; const V2 p = q + st, n = g * (1 / std::sqrt(g2)), t{-n.y, n.x}; const V2 m = uv(p.x, p.y); if (sewn(m) < .55f) continue; const float s = 3.6f; const V2 o{float(M), float(M)}; const size_t kk = size_t(std::clamp(int(p.y), 0, W - 1) * W + std::clamp(int(p.x), 0, W - 1)); if (in[kk] < 4 || shore[kk] >= 0) continue;
			C.curve(p - t * 4.2f - o, p - o, p + t * 4.2f - o, 1.3f, 1.3f, rgb(0x4a4048), .30f, 0); C.line(p - n * s - t * 1.3f - o + V2{.7f, .9f}, p + n * s + t * 1.3f - o + V2{.7f, .9f}, 1.7f, rgb(0x2c2430), .30f, 0); C.line(p - n * s - t * 1.3f - o, p + n * s + t * 1.3f - o, 1.6f, rgb(0xf3e7cc), .98f, 1); }
	}
	void waters() { // Plattstich in Reihen, am Ufer eine gelegte Schnur und Wellenlinien, die ausduennen
		const bool deep = dark(); const Col low = deep ? rgb(0x2a4a78) : kWaterLow, far = deep ? rgb(0x141a3c) : kWaterDeep, line = deep ? rgb(0x7fd0dc) : kWaterInk;
		for (int y = 0; y < kMapPx; ++y) for (int x = 0; x < kMapPx; ++x) { const size_t k = size_t((y + M) * W + x + M); const float d = shore[k]; if (d < 0) continue; const float X = float(x + ox + M), Y = float(y + oy + M); const V2 m{X * mpp, Y * mpp}; const float K = smooth(.34f, .56f, sewn(m) + (hash2(int(X) / 9, int(Y) / 3, 5) - .5f) * .3f); const float dm = d * mpp;
			const float lift = 3.4f * vnoise(X * .018f, Y * .03f, 21) + 1.2f * vnoise(X * .07f, Y * .02f, 22), ry = (Y + lift) / 3.2f; const int row = int(std::floor(ry)); const float across = ry - float(row), l = 15.f + 7.f * hash2(row, 3, 23), sx = (X + 97.f * hash2(row, 7, 24)) / l; const int st = int(std::floor(sx)); const float along = sx - float(st), tint = hash2(st, row, 25);
			Col c = blend(low, far, sat(smooth(0, 90.f, dm) * .85f + (tint - .5f) * .34f)); float v = 1 + .20f * (.5f - across) * 2 * .7f - .16f * smooth(.40f, .5f, std::fabs(across - .5f)) - .18f * smooth(.44f, .5f, std::fabs(along - .5f)); if (tint > .93f) v += .16f; c = tone(c, v); if (K > 0) C.dab(x, y, c, .97f * K * sat(d + .4f));
			const float wob = d + 1.1f * (vnoise(X * .11f, Y * .11f, 26) - .5f); float a = 0; static const float at[4] = {3.6f, 8.2f, 14.6f, 23.f}; for (int q = 0; q < 4; ++q) a = std::max(a, sat(.85f - q * .08f - std::fabs(wob - at[q])) * (.75f - .16f * float(q)) * smooth(.22f + .1f * float(q), .42f + .1f * float(q), vnoise(X * .045f + float(q) * 7, Y * .045f, 27))); if (a > 0 && K > 0) C.dab(x, y, blend(kSnow, low, .15f), a * K); 
			if (known && K < 1) { const float P = state(m, 1) * (1 - K); if (d < 1.3f) C.dab(x, y, kPrint, P * .55f); else if (std::fabs(d - 6) < .5f || std::fabs(d - 13) < .5f) C.dab(x, y, kPrint, P * .22f); } }
		const float c = 4.f; for (int j = int(float(oy) / c) - 1; j <= int(float(oy + W) / c) + 1; ++j) for (int i = int(float(ox) / c) - 1; i <= int(float(ox + W) / c) + 1; ++i) { const V2 q{(float(i) + .5f) * c - float(ox), (float(j) + .5f) * c - float(oy)}; if (!inside(q)) continue; const float lv = [&] { float b = -1e9f; for (int s = 0; s < 9; ++s) { const V2 e = q + V2{float(s % 3 - 1), float(s / 3 - 1)} * 2.f; if (inside(e)) b = std::max(b, wet[size_t(int(e.y) * W + int(e.x))]); } return b; }(); if (lv < -1e8f) continue; // Uferschnur: Stich an Stich auf der Linie Boden = Spiegel
			V2 p = q; for (int it = 0; it < 2; ++it) { const V2 g{bil(gx, p), bil(gy, p)}; const float g2 = std::max(1e-5f, dot(g, g)); V2 s = g * ((lv - bil(h, p)) / g2); const float l = len(s); if (l > 4) s = s * (4 / l); p = p + s; } if (std::max(std::fabs(p.x - q.x), std::fabs(p.y - q.y)) > c * .5f || std::fabs(bil(h, p) - lv) > .3f * std::max(1.f, mpp) || !inside(p) || bil(in, p) < 2) continue;
			const V2 g{bil(gx, p), bil(gy, p)}; const float l = len(g); if (l < 1e-4f) continue; const V2 t{-g.y / l, g.x / l}, o{float(M), float(M)}, m = uv(p.x, p.y); if (sewn(m) < .3f + .3f * gate(i, j, 31)) continue; C.curve(p - t * 3.2f - o, p - o, p + t * 3.2f - o, 1.9f, 1.9f, line, .92f, .8f); }
	}
	void rivers() {
		const Col fill = dark() ? rgb(0x2a4a78) : blend(kWaterLow, kWaterDeep, .45f); if (sheet != MapLeaf::Land) return; const V2 o{float(M), float(M)};
		for (int pass = 0; pass < 3; ++pass) for (const Flow& f : flows()) for (size_t i = 0; i + 1 < f.p.size(); ++i) { const V2 a = loc(f.p[i]) - o, b = loc(f.p[i + 1]) - o; const float w = std::max(2.f * f.w[i] / mpp, 1.7f + .25f * std::min(4.f, f.w[i])); if (std::max(a.x, b.x) < -w - 4 || std::max(a.y, b.y) < -w - 4 || std::min(a.x, b.x) > kMapPx + w + 4 || std::min(a.y, b.y) > kMapPx + w + 4) continue; const V2 mid = mix(f.p[i], f.p[i + 1], .5f); if (f.old && len(mapXy(mid)) > 268.f) continue; // am alten Rand uebernimmt der Fluss des neuen Landes
			const float K = sewn(mid); if (K < .5f) { if (pass == 0 && state(mid, 1) > .5f) C.line(a, b, 1.f, kPrint, .55f, 0); continue; }
			if (pass == 0) C.line(a, b, w + 1.7f, kWaterInk, .85f, 0); else if (pass == 1) C.line(a, b, w, fill, 1, w < 6 ? .55f : 0); else { const float s0 = f.s[i] / mpp, s1 = f.s[i + 1] / mpp, step = 13.f; for (float s = std::ceil(s0 / step) * step; s < s1; s += step) { const float t = (s - s0) / std::max(1e-3f, s1 - s0); const V2 p = mix(a, b, t), d = (b - a) * (1 / std::max(1e-3f, len(b - a))); const float n = float(int(w / 5)); for (float q = -n; q <= n; q += 1) { const V2 e = p + V2{-d.y, d.x} * (q * 3.4f) + d * (6.f * hash2(int(s), int(q), 33)); C.line(e, e + d * 6.f, w < 4 ? .8f : 1.3f, blend(kSnow, kWaterLow, .3f), .75f, .6f); } } } }
	}
	void hatch() { // Schraffen nach alter Schule: Reihe um Reihe haengen sie von einer Hoehenlinie zur naechsten, im Schatten dick, im Licht duenn
		const float c = 5.2f, rise = 6.2f * mpp; const V2 o{float(M), float(M)}; const int i0 = int(std::floor(float(ox) / c)), i1 = int(std::ceil(float(ox + W) / c)), j0 = int(std::floor(float(oy) / c)), j1 = int(std::ceil(float(oy + W) / c)); const bool deep = dark();
		for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) { const V2 q{(float(i) + .5f + .5f * (gate(i, j, 41) - .5f)) * c - float(ox), (float(j) + .5f + .5f * (gate(i, j, 42) - .5f)) * c - float(oy)}; if (!inside(q)) continue; V2 g{bil(gx, q), bil(gy, q)}; float g2 = dot(g, g); const float s = std::sqrt(g2) / mpp; if (s < .06f || (s < .2f && gate(i, j, 43) > smooth(.05f, .2f, s))) continue;
			const float H0 = bil(h, q), L = rise * std::round(H0 / rise); const V2 st = g * ((L - H0) / g2); if (std::max(std::fabs(st.x), std::fabs(st.y)) > c * .56f) continue; V2 p = q + st; if (taken(p) || bil(in, p) < -14.f || bil(shore, p) > -.5f) continue; const V2 m = uv(p.x, p.y); const float K = sewn(m), gt = gate(i, j, 44); const bool on = K > .28f + .44f * gt; if (!on && (!known || (i + j) % 2 || state(m, 1) < .5f)) continue;
			const float row = rise / std::sqrt(g2), want = clampf(row * .86f, 4.2f, 15.f); V2 e[3] = {p, p, p}; V2 at = p; float run = 0; for (int n = 0; n < 8 && run < want; ++n) { V2 d{-bil(gx, at), -bil(gy, at)}; const float l = len(d); if (l < 1e-5f) break; const float ds = std::min(2.f, want - run); at = at + d * (ds / l); run += ds; if (run <= want * .55f) e[1] = at; e[2] = at; if (!inside(at) || taken(at) || bil(shore, at) > -.5f) break; } if (run < 2.5f) continue; e[1] = e[1] * 2.f - mix(e[0], e[2], .5f);
			const V2 dn = g * (-1 / std::sqrt(g2)); const float dark = .5f - .5f * dot(dn, kToLight), force = smooth(.05f, .55f, s); const V2 xy = mapXy(m); const Dye d = dye(sheet == MapLeaf::Land ? int(landAt(xy.x, xy.y)) : 0); const Col ink = rgb(d.ink); if (!on) { C.curve(e[0] - o, e[1] - o, e[2] - o, .8f, .5f, kPrint, .34f, 0); continue; }
			const float w = mix(.55f, 1.9f, dark * dark * .75f + dark * .25f) * mix(.62f, 1.12f, force) * (mpp < 1.f ? 1.12f : 1.f); const Col col = tone(blend(ink, rgb(d.high), (deep ? .1f : .5f) * (1 - dark)), .92f + .2f * gate(i, j, 45)); const float a = mix(.5f, .95f, force * (.45f + .55f * dark)); if (w > 1.3f) C.curve(e[0] - o + V2{.7f, .8f}, e[1] - o + V2{.7f, .8f}, e[2] - o + V2{.7f, .8f}, w, w * .5f, tone(ink, .5f), .22f, 0); C.curve(e[0] - o, e[1] - o, e[2] - o, w * 1.1f, w * .55f, col, a, .55f); }
	}
	void rimWork() { // Rand der Welt: gelegte Schnur, dahinter Wolken in Schuppenreihen
		const V2 o{float(M), float(M)}; const bool deep = dark(); const Col cord = sheet == MapLeaf::Stadt ? rgb(0xa89a6c) : deep ? rgb(0x8f88c8) : sheet == MapLeaf::Sky ? rgb(0xa8894a) : rgb(0x4d4454), wisp = deep ? rgb(0x4a4680) : rgb(0xfdfcf7);
		if (!deep) { const float cw = 24, ch = 9; for (int j = int(std::floor(float(oy) / ch)) - 2; j <= int(std::ceil(float(oy + W) / ch)) + 2; ++j) for (int i = int(std::floor(float(ox) / cw)) - 1; i <= int(std::ceil(float(ox + W) / cw)) + 1; ++i) { const V2 q{(float(i) + (j & 1 ? .5f : 0.f)) * cw - float(ox), float(j) * ch - float(oy)}; const V2 m = uv(q.x, q.y), p = mapXy(m); float e; if (sheet == MapLeaf::Land) e = (len(p) - landEdge(std::atan2(p.y, p.x))) / mpp; else { if (!inside(q)) continue; e = -bil(in, q) / mpp; } if (e < 7 || e > 120.f) continue; const float a = smooth(120.f, 14.f, e) * (.45f + .55f * vnoise(m.x / mpp * .03f, m.y / mpp * .03f, 51)) * (known ? state(m + V2{0, 0}, 1) * .6f + .4f : 1.f); if (a < .12f + .3f * gate(i, j, 52)) continue;
			for (int n = 0; n < 3; ++n) { const float R = (11.5f - 3.6f * float(n)) * (.92f + .16f * gate(i, j, 53)); const V2 l{q.x - R, q.y}, r{q.x + R, q.y}, t{q.x, q.y - R * 1.35f}; C.curve(l - o + V2{.5f, 1.f}, t - o + V2{.5f, 1.f}, r - o + V2{.5f, 1.f}, 1.2f, 1.2f, rgb(0x8fa3b8), .34f * a, 0); C.curve(l - o, t - o, r - o, 1.5f, 1.5f, wisp, .95f * a, .8f); } } }
		const float c = 4.5f; for (int j = int(std::floor(float(oy) / c)); j <= int(std::ceil(float(oy + W) / c)); ++j) for (int i = int(std::floor(float(ox) / c)); i <= int(std::ceil(float(ox + W) / c)); ++i) { const V2 q{(float(i) + .5f) * c - float(ox), (float(j) + .5f) * c - float(oy)}; if (!inside(q) || std::fabs(bil(in, q)) > c * 1.5f * mpp) continue; const float f = bil(in, q); const V2 g{(bil(in, q + V2{1, 0}) - bil(in, q - V2{1, 0})) * .5f, (bil(in, q + V2{0, 1}) - bil(in, q - V2{0, 1})) * .5f}; const float g2 = dot(g, g); if (g2 < 1e-9f) continue; const V2 s = g * (-f / g2); if (std::max(std::fabs(s.x), std::fabs(s.y)) > c * .5f) continue; const V2 p = q + s, m = uv(p.x, p.y), t = V2{-g.y, g.x} * (1 / std::sqrt(g2)); if (sewn(m) < .3f + .3f * gate(i, j, 54)) { if (known && (i + j) % 3 == 0 && state(m, 1) > .5f) C.line(p - t * 2.6f - o, p + t * 2.6f - o, 1.1f, kPrint, .6f, 0); continue; }
			C.curve(p - t * 3.4f - o + V2{.8f, 1.f}, p - o + V2{.8f, 1.f}, p + t * 3.4f - o + V2{.8f, 1.f}, 2.6f, 2.6f, rgb(0x2a2430), .25f, 0); C.curve(p - t * 3.4f - o, p - o, p + t * 3.4f - o, 2.3f, 2.3f, cord, 1, .9f); }
	}
	void woods() {
		const float size = mpp > 7 ? 4.6f : mpp > 4 ? 5.6f : mpp > 2 ? 8.f : mpp > 1 ? 11.f : mpp > .5f ? 15.f : mpp > .25f ? 21.f : 30.f, cx = size * .84f, cy = size * .62f; const V2 o{float(M), float(M)}; std::vector<Glyph> all;
		for (int j = int(std::floor(float(oy) / cy)); j <= int(std::ceil(float(oy + W) / cy)); ++j) for (int i = int(std::floor(float(ox) / cx)); i <= int(std::ceil(float(ox + W) / cx)); ++i) { const V2 q{(float(i) + (j & 1 ? .5f : 0.f) + .5f * (gate(i, j, 61) - .5f)) * cx - float(ox), (float(j) + .6f * (gate(i, j, 62) - .5f)) * cy - float(oy)}; if (taken(q) || bil(in, q) < 6.f || bil(shore, q) > -.5f) continue; const V2 m = uv(q.x, q.y), p = mapXy(m); if (sewn(m) < .32f + .4f * gate(i, j, 63)) continue; const float s = std::sqrt(sqr(bil(gx, q)) + sqr(bil(gy, q))) / mpp, H = bil(h, q); if (s > .85f) continue;
			int land = 0; float dense; if (sheet == MapLeaf::Land) { land = int(landAt(p.x, p.y)); dense = woodsAt(land, p.x, p.y); if (land == 0 && H > 112.f) continue; if (land == int(Land::Frost) || land == int(Land::Glas)) dense *= 1 - smooth(120.f, 175.f, H); } else dense = dye(0).dense * smooth(-.1f, .25f, fbm(p.x * .03f, p.y * .03f, 3, 470)); const Dye d = dye(land); if (gate(i, j, 64) > dense * (1 - .6f * smooth(.45f, .85f, s))) continue;
			const float pick = gate(i, j, 65); Bush k = pick < .72f ? d.a : d.b; if (land == 0 && sheet == MapLeaf::Land) k = pick < .50f ? Bush::Larch : pick < .88f ? Bush::Spruce : Bush::Leaf; if (land == int(Land::Gras) && pick > .95f) k = Bush::Leaf; if (land == int(Land::Kueste) && H > 22.f) k = Bush::Leaf; all.push_back({q - o, size * (.82f + .4f * gate(i, j, 66)) * (k == Bush::Tuft || k == Bush::Dune || k == Bush::Thorn ? .82f : 1.f), k, uint32_t(i * 73856093) ^ uint32_t(j * 19349663), rgb(d.low)}); }
		std::sort(all.begin(), all.end(), [](const Glyph& a, const Glyph& b) { return a.p.y != b.p.y ? a.p.y < b.p.y : a.p.x < b.p.x; }); for (const Glyph& g : all) plant(C, g);
	}
	void sprinkle() { // Punkte: Sand der Wueste und der Straende, Geroell am Fuss der Waende
		const float c = 4.6f; const V2 o{float(M), float(M)}; if (sheet != MapLeaf::Land) return; for (int j = int(std::floor(float(oy) / c)); j <= int(std::ceil(float(oy + W) / c)); ++j) for (int i = int(std::floor(float(ox) / c)); i <= int(std::ceil(float(ox + W) / c)); ++i) { const V2 q{(float(i) + gate(i, j, 71)) * c - float(ox), (float(j) + gate(i, j, 72)) * c - float(oy)}; if (taken(q) || bil(in, q) < 5.f || bil(shore, q) > -.5f) continue; const V2 m = uv(q.x, q.y); if (sewn(m) < .5f) continue; const V2 p = mapXy(m); const int land = int(landAt(p.x, p.y)); const float s = std::sqrt(sqr(bil(gx, q)) + sqr(bil(gy, q))) / mpp, H = bil(h, q); float a = 0; if (land == int(Land::Uhr)) a = .75f * smooth(.35f, .75f, vnoise(m.x * .011f + 40, m.y * .03f, 73)); else if (land == int(Land::Kueste)) a = .8f * smooth(14.5f, 10.5f, H); if (s > .42f && s < .8f) a = std::max(a, .34f); if (gate(i, j, 74) > a) continue; C.knot(q - o, .75f + .35f * gate(i, j, 75), blend(rgb(kDyes[land].ink), rgb(kDyes[land].low), .35f), .72f, .5f); }
	}
	void run(uint8_t* out) {
		fields(); block(flows(), 2.2f); block(ways(), mpp > 2 ? 2.4f : 3.2f); if (sheet == MapLeaf::Land) for (const LandSite& s : landSites()) { const V2 p = loc(mapUv(s.p)); const float r = s.r * .8f / mpp; for (int y = std::max(0, int(p.y - r)); y <= std::min(W - 1, int(p.y + r)); ++y) for (int x = std::max(0, int(p.x - r)); x <= std::min(W - 1, int(p.x + r)); ++x) if (sqr(float(x) - p.x) + sqr(float(y) - p.y) < r * r) occ[size_t(y * W + x)] = 1; }
		wash(); sprinkle(); hatch(); seams(); waters(); rivers(); rimWork(); woods();
		for (int k = 0; k < kMapPx * kMapPx; ++k) { const float* q = &C.c[size_t(k) * 4]; const float a = q[3], d = a > 1e-4f ? 255.f / a : 0; for (size_t n = 0; n < 3; ++n) out[size_t(k) * 4 + n] = uint8_t(clampf(q[n] * d, 0, 255) + .5f); out[size_t(k) * 4 + 3] = uint8_t(sat(a) * 255 + .5f); }
	}
}; } // namespace

void mapTile(MapLeaf s, int z, int tx, int ty, const MapKnown* known, uint8_t* rgba) { auto t = std::make_unique<Tile>(s, std::clamp(z, 0, kMapZooms - 1), tx, ty, known); t->run(rgba); }

// ------------------------------------------------------------------ Umrisse
std::vector<std::vector<V2>> mapOutline(MapLeaf s, int land) { // Strahlen vom Schwerpunkt reichen nicht (die Flicken sind nicht sternfoermig), darum wandern wir am Rand eines Rasters entlang
	const float c = s == MapLeaf::Land ? 10.f : 4.f; const int n = int(2 * kMapHalf / c); std::vector<uint8_t> in(size_t((n + 2) * (n + 2)), 0); auto at = [&](int i, int j) -> uint8_t& { return in[size_t((j + 1) * (n + 2) + i + 1)]; };
	for (int j = 0; j < n; ++j) for (int i = 0; i < n; ++i) { const V2 p = mapXy({(float(i) + .5f) * c, (float(j) + .5f) * c}); bool v; if (s == MapLeaf::Land) v = len(p) < landEdge(std::atan2(p.y, p.x)) && int(landAt(p.x, p.y)) == land; else if (s == MapLeaf::Sky) v = size_t(land) < isles().size() && len(V2{p.x - isles()[size_t(land)].c.x, p.y - isles()[size_t(land)].c.y}) < isles()[size_t(land)].R * 1.6f && isleRim(size_t(land), p.x, p.y) < 1; else v = hollowRim(p.x, p.y) < 1; at(i, j) = v ? 1 : 0; }
	std::vector<std::vector<V2>> out; std::vector<uint8_t> seen(size_t((n + 1) * (n + 1)), 0); // Kanten nach rechts laufend mit Flicken unten: jede beginnt hoechstens einen Umlauf
	for (int j = 0; j <= n; ++j) for (int i = 0; i < n; ++i) { if (!at(i, j) || at(i, j - 1) || seen[size_t(j * (n + 1) + i)]) continue; std::vector<V2> l; int x = i, y = j, d = 0; // d: 0 rechts, 1 unten, 2 links, 3 oben; Flicken liegt rechts vom Weg
		do { l.push_back(V2{float(x), float(y)} * c); if (d == 0) seen[size_t(y * (n + 1) + x)] = 1; static const int dx[4] = {1, 0, -1, 0}, dy[4] = {0, 1, 0, -1}; x += dx[d]; y += dy[d]; const bool ne = at(x, y - 1), se = at(x, y), sw = at(x - 1, y), nw = at(x - 1, y - 1); const bool ahead[4] = {ne, se, sw, nw}, right[4] = {se, sw, nw, ne}; if (ahead[d]) d = (d + 3) % 4; else if (!right[d]) d = (d + 1) % 4; } while ((x != i || y != j || d != 0) && l.size() < 60000);
		if (l.size() < 24) continue; std::vector<V2> q = l; for (int it = 0; it < 6; ++it) { std::vector<V2> o = q; const size_t m = q.size(); for (size_t k = 0; k < m; ++k) q[k] = (o[(k + m - 1) % m] + o[k] * 2.f + o[(k + 1) % m]) * .25f; } std::vector<V2> o; for (size_t k = 0; k < q.size(); k += 2) o.push_back(mapXy(q[k])); out.push_back(std::move(o)); }
	std::sort(out.begin(), out.end(), [](const std::vector<V2>& a, const std::vector<V2>& b) { return a.size() > b.size(); }); return out;
}
} // namespace aether
