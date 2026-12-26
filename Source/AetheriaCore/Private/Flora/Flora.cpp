// Verzeichnis aller Arten und das Setzen: eine Kachel rechnet ihren Boden einmal, daraus folgt, was wo waechst.
#include "Grow.h"
#include "../Land/Land.h"
#include "Aether/Outland.h"
#include "Aether/Grund.h"

namespace aether {
namespace flora {
struct Extra { GrowFn grow = nullptr; Habit where; };
static std::vector<Extra>& extras() { static std::vector<Extra> e; return e; }
void put(std::vector<PlantKind>& list, const PlantKind& k, GrowFn grow, const Habit& where) { list.push_back(k); extras().push_back({grow, where}); }
const Habit& habit(int kind) { plantKinds(); return extras()[size_t(kind)].where; }
} // namespace flora
using namespace flora;

const std::vector<PlantKind>& plantKinds() {
	static const std::vector<PlantKind> K = [] { std::vector<PlantKind> k; extras().clear(); addNebel(k); addKueste(k); addGras(k); addDorn(k); addGlas(k); addFrost(k); addAsche(k); addUhr(k); addTurf(k); return k; }(); return K;
}
const PlantSet& plantSet(Land land) {
	static const std::vector<PlantSet> S = [] { std::vector<PlantSet> s(16); for (const PlantKind& k : plantKinds()) s[size_t(k.land) & 15].kinds.push_back(k); return s; }(); return S[size_t(land) & 15];
}
int plantKind(const std::string& id) { const auto& K = plantKinds(); for (size_t i = 0; i < K.size(); ++i) if (id == K[i].id) return int(i); return -1; }
void growPlant(int kind, int variant, int lod, Geo& out) { const auto& K = plantKinds(); if (kind < 0 || size_t(kind) >= K.size()) return; if (const GrowFn f = extras()[size_t(kind)].grow) f(std::clamp(variant, 0, K[size_t(kind)].variants - 1), lod > 0 ? 1 : 0, out); }

static_assert(kNebel == Land::Nebel && kKueste == Land::Kueste && kGras == Land::Gras && kDorn == Land::Dorn && kGlas == Land::Glas && kFrost == Land::Frost && kAsche == Land::Asche && kUhr == Land::Uhr);
static constexpr int kN = 65, kM = 33; // Hoehen im Raster des Gelaendes (2.5 m), Standort im Raster von 5 m
static constexpr float kWindYaw = .6435f, kStep = kLandTile / float(kM - 1);
static float ramp(V2 s, float x, float soft) { return smooth(s.x - soft, s.x, x) * (1 - smooth(s.y, s.y + soft, x)); }

struct Ground {
	float x0, y0; std::vector<float> z = std::vector<float>(size_t(kN * kN)); std::vector<float> wet, wood[kLands], way, sea, mixW[kLands]; bool on[kLands] = {};
	struct Seg { V2 a, b; float w; }; std::vector<Seg> segs; std::vector<const LandSite*> sites;
	float at(int i, int j) const { return z[size_t(std::clamp(j, 0, kN - 1) * kN + std::clamp(i, 0, kN - 1))]; }
	float height(float x, float y) const { const float u = clampf((x - x0) / kLandCell, 0, kN - 1.001f), v = clampf((y - y0) / kLandCell, 0, kN - 1.001f); const int i = int(u), j = int(v); const float f = u - float(i), g = v - float(j), a = at(i, j), b = at(i + 1, j), c = at(i + 1, j + 1), d = at(i, j + 1); return f > g ? a + f * (b - a) + g * (c - b) : a + g * (d - a) + f * (c - d); } // Diagonale wie landTile
	V3 grad(float x, float y) const { const int i = int(clampf((x - x0) / kLandCell + .5f, 0, kN - 1)), j = int(clampf((y - y0) / kLandCell + .5f, 0, kN - 1)); const int i0 = std::max(0, i - 1), i1 = std::min(kN - 1, i + 1), j0 = std::max(0, j - 1), j1 = std::min(kN - 1, j + 1); return {(at(i1, j) - at(i0, j)) / (kLandCell * float(i1 - i0)), (at(i, j1) - at(i, j0)) / (kLandCell * float(j1 - j0)), 0}; }
	float field(const std::vector<float>& f, float x, float y) const { const float u = clampf((x - x0) / kStep, 0, kM - 1.001f), v = clampf((y - y0) / kStep, 0, kM - 1.001f); const int i = int(u), j = int(v); const size_t k = size_t(j * kM + i); return mix(mix(f[k], f[k + 1], u - float(i)), mix(f[k + size_t(kM)], f[k + size_t(kM) + 1], u - float(i)), v - float(j)); }
	float wayAt(float x, float y) const { float best = 60; const V2 p{x, y}; for (const Seg& s : segs) { const V2 d = s.b - s.a, q = p - s.a; const float t = sat(dot(q, d) / std::max(1e-4f, dot(d, d))); best = std::min(best, len(q - d * t) - s.w); } return best; }
	float siteAt(float x, float y) const { float best = 60; for (const LandSite* s : sites) best = std::min(best, len(V2{x, y} - s->p) - s->r); return best; }
	Ground(int ix, int iy) : x0(-1280 + kLandTile * float(ix)), y0(-1280 + kLandTile * float(iy)) {
		landGrid(ix, iy, z.data());
		const V2 c{x0 + kLandTile * .5f, y0 + kLandTile * .5f}; const float R = kLandTile * .5f + 14; for (const LandWay& w : landWays()) for (size_t i = 0; i + 1 < w.pts.size(); ++i) { const V2 a = w.pts[i], b = w.pts[i + 1]; if (std::max(a.x, b.x) > c.x - R && std::min(a.x, b.x) < c.x + R && std::max(a.y, b.y) > c.y - R && std::min(a.y, b.y) < c.y + R) segs.push_back({a, b, w.w}); }
		for (const LandSite& s : landSites()) if (std::fabs(s.p.x - c.x) < R + s.r + 30 && std::fabs(s.p.y - c.y) < R + s.r + 30) sites.push_back(&s);
		const size_t n = size_t(kM * kM); wet.resize(n); way.resize(n); sea.resize(n); for (auto& m : mixW) m.resize(n); for (int j = 0; j < kM; ++j) for (int i = 0; i < kM; ++i) { const float x = x0 + float(i) * kStep, y = y0 + float(j) * kStep; const size_t k = size_t(j * kM + i); float w[kLands]; landMix(x, y, w); for (size_t l = 0; l < kLands; ++l) { mixW[l][k] = w[l]; if (w[l] > .02f) on[l] = true; } wet[k] = landWet(x, y); sea[k] = std::max({-60.f, seaAt(x, y), lavaAt(x, y)}); way[k] = std::min(wayAt(x, y), siteAt(x, y)); }
		// Wald: Dickicht, Rand, Lichtung aus einem weiten Rauschen je Gebiet; an Wegen und Plaetzen oeffnet er sich
		static const float cover[kLands] = {.45f, .80f, .34f, .13f, .62f, .34f, .40f, .30f, .16f}; for (size_t l = 0; l < kLands; ++l) { if (!on[l]) continue; wood[l].resize(n); for (int j = 0; j < kM; ++j) for (int i = 0; i < kM; ++i) { const float x = x0 + float(i) * kStep, y = y0 + float(j) * kStep; const size_t k = size_t(j * kM + i); const uint32_t s = 4100u + uint32_t(l) * 17u; const float v = vnoise(x / 74, y / 74, s) * .62f + vnoise(x / 31 + 9, y / 31, s + 1) * .28f + vnoise(x / 13, y / 13 + 5, s + 2) * .10f, th = mix(.72f, .27f, cover[l]); wood[l][k] = smooth(th - .10f, th + .13f, v) * mix(.25f, 1.f, smooth(1.f, 9.f, way[k])); } }
	}
};
static float patchAt(const Habit& h, int kind, float x, float y) { const float c = std::cos(kWindYaw), s = std::sin(kWindYaw), u = (x * c + y * s) / h.grain, v = (y * c - x * s) / (h.grain * h.band); return vnoise(u + 11.f * float(kind % 13), v, 900u + uint32_t(kind)) * .66f + vnoise(u * 2.3f, v * 2.3f + 7, 950u + uint32_t(kind)) * .34f; }
struct Discs { // was schon steht, im Raster von 10 m
	struct D { float x, y, r; }; std::vector<D> c[20 * 20]; float x0, y0; static int cell(float v) { return std::clamp(int(v / 10) + 1, 0, 19); }
	void add(float x, float y, float r) { c[size_t(cell(y - y0) * 20 + cell(x - x0))].push_back({x, y, r}); }
	bool free(float x, float y, float r, float reach) const { const int i0 = cell(x - x0 - reach), i1 = cell(x - x0 + reach), j0 = cell(y - y0 - reach), j1 = cell(y - y0 + reach); for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) for (const D& d : c[size_t(j * 20 + i)]) if (sqr(d.x - x) + sqr(d.y - y) < sqr(d.r + r)) return false; return true; }
};

void plantTile(int ix, int iy, std::vector<Plant>& big, std::vector<Plant>& small) {
	if (ix < 0 || iy < 0 || ix >= kLandTiles || iy >= kLandTiles || (ix >= 6 && ix <= 9 && iy >= 6 && iy <= 9)) return; { const float x = -1280 + kLandTile * (float(ix) + .5f), y = -1280 + kLandTile * (float(iy) + .5f); if (std::sqrt(x * x + y * y) > kLandR + kLandTile * .72f) return; }
	const Ground G(ix, iy); const auto& K = plantKinds(); Discs taken, stems; taken.x0 = stems.x0 = G.x0; taken.y0 = stems.y0 = G.y0; Rng r(uint32_t(iy * 64 + ix) * 7349u + 101u);
	// genauer Standort: 0 passt nicht .. 1 passt; g gleich Steigung
	auto fit = [&](int k, const Habit& h, float x, float y, float z, float slope, float size) { const PlantKind& P = K[size_t(k)]; const float R = P.r * size, own = P.layer == PlantLayer::Herb ? std::min(.5f, R * .5f) : P.layer == PlantLayer::Tree && P.h > 6 ? std::max(.8f, P.stem) : R; float f = ramp(h.slope, slope, .10f); if (f <= 0) return 0.f; const float s = G.field(G.sea, x, y); f *= ramp(h.sea, z - s, h.sea.y < 0 ? .25f : .30f); if (f <= 0) return 0.f; if (P.land == Land::Asche) { const land::Ader a = land::ader(x, y); if (a.heiss > .1f && a.d < a.halb + std::min(R * .7f, 3.f)) return 0.f; } /* nichts waechst in der Glut */ const float d = std::min(G.wayAt(x, y), G.siteAt(x, y)); if (h.way >= 0) f *= smooth(h.way + own - .2f, h.way + own + .6f, d); else f *= d > own + .15f ? smooth(-h.way, -h.way * .35f, d - own) : 0.f; return f; };
	auto place = [&](int k, const Habit& h, float x, float y, float size, float turn, std::vector<Plant>& out) { const PlantKind& P = K[size_t(k)]; Plant q; q.kind = uint16_t(k); q.variant = uint16_t(r.next() % uint32_t(P.variants)); q.scale = size; const V3 g = G.grad(x, y); const float slope = len(g); const V3 n = norm(V3{-g.x, -g.y, 1}); q.yaw = h.wind > 0 ? kWindYaw + (1 - h.wind) * kPi * r.range(-1, 1) + r.range(-.22f, .22f) : turn; q.lean = Quat::between({0, 0, 1}, norm(mix(V3{0, 0, 1}, n, h.lean))); const float foot = P.stem > 0 ? P.stem * 1.2f : P.layer == PlantLayer::Herb ? 0.f : P.r * .55f; q.p = {x, y, G.height(x, y) - h.sink * size - (1 - h.lean) * slope * foot * size}; if (h.hue > 0) { const float a = 1 + r.range(-h.hue, h.hue * .7f), b = r.range(-h.hue, h.hue) * .45f; q.tint = {a * (1 + b), a, a * (1 - b), 1}; } out.push_back(q); if (P.layer != PlantLayer::Herb) { taken.add(x, y, P.layer == PlantLayer::Tree ? P.r * size * .56f : P.r * size * .8f); stems.add(x, y, P.stem > 0 ? P.stem * size * 1.1f : P.solid ? P.r * size * .72f : P.r * size * .25f); } };
	// Wahrzeichen: hoechstens eines, mitten in der Kachel auf ebenem Grund
	{ std::vector<int> M; for (size_t k = 0; k < K.size(); ++k) if (K[k].layer == PlantLayer::Mark && G.on[size_t(K[k].land)]) M.push_back(int(k)); for (int t = 0; t < 26 && !M.empty(); ++t) { const int k = M[r.next() % M.size()]; const Habit& h = habit(k); const float x = G.x0 + r.range(.18f, .82f) * kLandTile, y = G.y0 + r.range(.18f, .82f) * kLandTile, w = G.field(G.mixW[size_t(K[size_t(k)].land)], x, y), size = r.range(h.size.x, h.size.y), R = K[size_t(k)].r * size, luck = r.f(); if (t == 0 && r.f() > .82f) break; if (luck > h.per * 2.56f * w) continue; const float z = G.height(x, y); float worst = 0; for (int i = 0; i < 8; ++i) { const V3 d = yawDir(kTau * float(i) / 8) * (R * .8f); worst = std::max(worst, std::fabs(G.height(x + d.x, y + d.y) - z) / (R * .8f)); } if (worst > h.slope.y || fit(k, h, x, y, z, len(G.grad(x, y)), size) < .5f) continue; place(k, h, x, y, size, r.range(0, kTau), big); break; } }
	// Schichten: Felsen, Baeume, Straeucher, dann alles Kleine
	struct Cand { int k; const Habit* h; std::vector<float> d; }; for (PlantLayer layer : {PlantLayer::Rock, PlantLayer::Tree, PlantLayer::Shrub, PlantLayer::Herb}) {
		std::vector<Cand> C; std::vector<float> sum(size_t(kM * kM), 0.f); for (size_t k = 0; k < K.size(); ++k) { const size_t l = size_t(K[k].land); if (K[k].layer != layer || l >= kLands || !G.on[l]) continue; const Habit& h = habit(int(k)); Cand c{int(k), &h, std::vector<float>(size_t(kM * kM), 0.f)}; bool any = false; for (int j = 0; j < kM; ++j) for (int i = 0; i < kM; ++i) { const size_t q = size_t(j * kM + i); float f = G.mixW[l][q]; if (f < .02f) continue; f *= f; const float z = G.at(i * 2, j * 2); f *= ramp(h.wet, G.wet[q], .12f) * ramp(h.wood, G.wood[l][q], .14f) * ramp(h.sea, z - G.sea[q], 1.2f); if (f <= .001f) continue; const float x = G.x0 + float(i) * kStep, y = G.y0 + float(j) * kStep; f *= ramp(h.slope, len(G.grad(x, y)), .16f); if (h.wall > 0) f *= smooth(.075f, .015f, std::fabs(patchAt(h, int(k), x, y) - .5f)) * 6; else if (h.patch > 0) f *= mix(1.f, 2.3f * smooth(.47f, .63f, patchAt(h, int(k), x, y)), h.patch); c.d[q] = f * h.per * 1e-4f; sum[q] += c.d[q]; any = any || c.d[q] > 0; } if (any) C.push_back(std::move(c)); }
		float top = 0; for (float s : sum) top = std::max(top, s); if (top <= 1e-7f) continue; const float cell = std::max(.55f, 1 / std::sqrt(top * 1.15f)); const int n = int(std::ceil(kLandTile / cell)); const bool herb = layer == PlantLayer::Herb; std::vector<Plant>& out = herb ? small : big; const size_t first = out.size();
		for (int j = 0; j < n; ++j) for (int i = 0; i < n; ++i) { const float x = G.x0 + (float(i) + .5f + r.range(-.48f, .48f)) * cell, y = G.y0 + (float(j) + .5f + r.range(-.48f, .48f)) * cell, luck = r.f(), pick = r.f(), big01 = r.f(), turn = r.range(0, kTau); if (x >= G.x0 + kLandTile || y >= G.y0 + kLandTile) continue; const float D = G.field(sum, x, y) * cell * cell; if (luck >= D) continue; float w = 0, all = 0; for (const Cand& c : C) all += G.field(c.d, x, y); int k = -1; const Habit* h = nullptr; for (const Cand& c : C) { w += G.field(c.d, x, y); if (w >= pick * all) { k = c.k; h = c.h; break; } } if (k < 0) continue;
			const PlantKind& P = K[size_t(k)]; float size = mix(h->size.x, h->size.y, std::pow(big01, 1.5f)); if (h->wave > 0) { const float u = x * std::cos(kWindYaw) + y * std::sin(kWindYaw), v = y * std::cos(kWindYaw) - x * std::sin(kWindYaw); size *= 1 + h->wave * std::sin(u * .27f + 2.6f * fbm(v / 40, u / 90, 2, 77) * 3); } float yaw = turn; if (h->wall > 0) { const float e = 1.5f; const V2 g{patchAt(*h, k, x + e, y) - patchAt(*h, k, x - e, y), patchAt(*h, k, x, y + e) - patchAt(*h, k, x, y - e)}; yaw = std::atan2(g.x, -g.y) + r.range(-.10f, .10f); }
			const float z = G.height(x, y), slope = len(G.grad(x, y)); if (r.f() >= fit(k, *h, x, y, z, slope, size)) continue; const float R = P.r * size; if (herb ? !stems.free(x, y, std::min(.35f, R * .4f), 6) : !taken.free(x, y, h->wall > 0 ? R * .62f : P.layer == PlantLayer::Tree ? R * .56f : R * .8f, 14)) continue; place(k, *h, x, y, size, yaw, out);
			for (int m = 1; m < h->group; ++m) { const float s2 = size * r.range(.32f, .66f), a = r.range(0, kTau), d = (R + P.r * s2) * r.range(.85f, 1.35f), x2 = x + std::cos(a) * d, y2 = y + std::sin(a) * d; const float luck2 = r.f(); if (x2 < G.x0 || y2 < G.y0 || x2 >= G.x0 + kLandTile || y2 >= G.y0 + kLandTile) continue; if (luck2 >= fit(k, *h, x2, y2, G.height(x2, y2), len(G.grad(x2, y2)), s2)) continue; if (!herb && !taken.free(x2, y2, P.r * s2 * .45f, 14)) continue; place(k, *h, x2, y2, s2, r.range(0, kTau), out); } }
		if (herb) for (size_t i = out.size(); i > first + 1; --i) std::swap(out[i - 1], out[first + r.next() % uint32_t(i - first)]); } // gemischt: jeder Anfang der Liste ist eine gleichmaessige Auswahl, so laesst sich in der Ferne ausduennen
	for (auto* l : {&big, &small}) std::erase_if(*l, [](const Plant& q) { return lotSite(Realm::Valley, q.p.x, q.p.y, plantKinds()[q.kind].r * q.scale * .5f); }); // Grundstuecke und ihr Zugang, erst zuletzt: der uebrige Wald bleibt gleich
}
} // namespace aether
