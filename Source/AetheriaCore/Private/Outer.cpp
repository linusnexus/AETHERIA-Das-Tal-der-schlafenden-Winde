#include "Aether/Outer.h"
#include "Hits.h"
#include <bit>
#include <cstring>
#include <mutex>

namespace aether {
// ------------------------------------------------------------------ Boden: jede Ecke des 2.5-m-Netzes wird beim ersten Bedarf gerechnet und bleibt liegen. Zwei Faeden, die dieselbe Ecke rechnen, schreiben denselben Wert.
constexpr int kN = kLandTiles * int(kLandTile / kLandCell), kRow = kN + 1; // 1024 Zellen
constexpr float kC = kLandCell, kH = kLandHalf, kTop = 230.f;              // darueber gibt es keinen Boden
static std::atomic<uint32_t> gNode[size_t(kRow) * size_t(kRow)];           // Bits der Hoehe, 0 = noch nicht gerechnet
static void put(size_t k, float h) { gNode[k].store(std::bit_cast<uint32_t>(h == 0.f ? 1e-6f : h), std::memory_order_relaxed); }
static float cold(int i, int j) { const size_t k = size_t(j) * size_t(kRow) + size_t(i); put(k, outland(float(i) * kC - kH, float(j) * kC - kH)); return std::bit_cast<float>(gNode[k].load(std::memory_order_relaxed)); }
static inline float node(int i, int j) { const uint32_t b = gNode[size_t(j) * size_t(kRow) + size_t(i)].load(std::memory_order_relaxed); return b ? std::bit_cast<float>(b) : cold(i, j); }
float landNode(int i, int j) { return i < 0 || j < 0 || i > kN || j > kN ? outland(float(i) * kC - kH, float(j) * kC - kH) : node(i, j); }
static inline float grid(float v, int& i) { const float g = clampf((v + kH) / kC, 0, float(kN) - .001f); i = int(g); return g - float(i); }

float landGround(float x, float y) {
	int i, j; const float u = grid(x, i), v = grid(y, j), a = node(i, j), c = node(i + 1, j + 1); if (u > v) { const float b = node(i + 1, j); return a + (b - a) * u + (c - b) * v; } const float d = node(i, j + 1); return a + (c - d) * u + (d - a) * v;
}
V3 landFace(float x, float y) {
	int i, j; const float u = grid(x, i), v = grid(y, j), a = node(i, j), c = node(i + 1, j + 1); if (u > v) { const float b = node(i + 1, j); return norm({a - b, b - c, kC}); } const float d = node(i, j + 1); return norm({d - c, a - d, kC});
}
V3 landNormal(float x, float y) {
	int i, j; const float u = grid(x, i), v = grid(y, j); auto N = [](int a, int b) { return norm({node(std::max(a - 1, 0), b) - node(std::min(a + 1, kN), b), node(a, std::max(b - 1, 0)) - node(a, std::min(b + 1, kN)), 2 * kC}); };
	return norm(mix(mix(N(i, j), N(i + 1, j), u), mix(N(i, j + 1), N(i + 1, j + 1), u), v));
}
void landFeed(int ix, int iy, const float* h) {
	if (ix < 0 || iy < 0 || ix >= kLandTiles || iy >= kLandTiles || !h) return; constexpr int n = kN / kLandTiles;
	for (int j = 0; j <= n; ++j) for (int i = 0; i <= n; ++i) put(size_t(iy * n + j) * size_t(kRow) + size_t(ix * n + i), h[j * (n + 1) + i]);
}

// ------------------------------------------------------------------ Wasser: ein grobes Raster merkt sich, wo sicher keines ist. Nur dort, wo welches sein kann, wird seaAt gerufen
constexpr int kWet = 256; constexpr float kWetCell = kLandHalf * 2 / float(kWet); static std::atomic<uint8_t> gWet[size_t(kWet) * size_t(kWet)]; // 0 unbekannt, 1 trocken, 2 vielleicht nass
struct Run { V2 a, u; float L, za, zb, wa, wb; const char* id; };
static const std::vector<Run>& runs() { static const std::vector<Run> v = [] { std::vector<Run> o; for (const LandRiver& r : landRivers()) for (size_t k = 0; k + 1 < r.pts.size(); ++k) { const V3 a = r.pts[k], b = r.pts[k + 1]; const float L = len(V2{b.x - a.x, b.y - a.y}); if (L > 1e-3f) o.push_back({{a.x, a.y}, {(b.x - a.x) / L, (b.y - a.y) / L}, L, a.z, b.z, r.w[k], r.w[k + 1], r.id}); } return o; }(); return v; }
static uint8_t wetCell(int i, int j) {
	std::atomic<uint8_t>& c = gWet[size_t(j) * size_t(kWet) + size_t(i)]; uint8_t w = c.load(std::memory_order_relaxed); if (w) return w; w = 1; const float x = float(i) * kWetCell - kH, y = float(j) * kWetCell - kH;
	for (const Run& q : runs()) { const V2 d{x + kWetCell * .5f - q.a.x, y + kWetCell * .5f - q.a.y}; const float t = clampf(dot(d, q.u), 0, q.L); if (len(d - q.u * t) < std::max(q.wa, q.wb) + kWetCell * .75f + 1.f) { w = 2; break; } }
	for (int k = 0; k < 25 && w == 1; ++k) if (seaAt(x + kWetCell * .25f * float(k % 5), y + kWetCell * .25f * float(k / 5)) > -1e8f) w = 2;
	c.store(w, std::memory_order_relaxed); return w;
}
LandWater landWater(float x, float y) {
	LandWater w; const int i = int(std::floor((x + kH) / kWetCell)), j = int(std::floor((y + kH) / kWetCell)); if (i < 0 || j < 0 || i >= kWet || j >= kWet || wetCell(i, j) == 1) return w;
	w.z = seaAt(x, y); if (w.z < -1e8f) return w; w.id = std::fabs(w.z - kSeaZ) < .02f ? "meer" : "see"; float best = 1e9f; const Run* q = nullptr; float at = 0;
	for (const Run& r : runs()) { const V2 d{x - r.a.x, y - r.a.y}; const float t = clampf(dot(d, r.u), 0, r.L), l = len(d - r.u * t) - mix(r.wa, r.wb, t / r.L); if (l < best) { best = l; q = &r; at = t; } }
	if (q && best < 1.f && std::fabs(mix(q->za, q->zb, at / q->L) - w.z) < .8f) { const float fall = sat((q->za - q->zb) / q->L * 9.f), mouth = smooth(.3f, 2.5f, w.z - kSeaZ); w.flow = V3{q->u.x, q->u.y, 0} * (mix(1.2f, 2.3f, fall) * mouth * (1.f - .6f * smooth(-1.6f, .4f, best))); if (mouth > .01f) w.id = q->id; } // am Ufer zieht es weniger, an der Muendung laeuft es aus
	return w;
}

// ------------------------------------------------------------------ Rand
static float innerRim() { static const float r = [] { float m = 1e9f; for (int i = 0; i < 1440; ++i) m = std::min(m, landEdge(kTau * float(i) / 1440 - kPi)); return m - 24.f; }(); return r; }
RimHit landRim(V3 p) {
	RimHit h; const float q = p.x * p.x + p.y * p.y, in = innerRim(); if (q < in * in) return h; const float r = std::sqrt(q), e = landEdge(std::atan2(p.y, p.x)) - 9.f; h.in = {-p.x / r, -p.y / r, 0}; h.over = r - e; if (h.over > 0) h.top = landGround(p.x / r * (e - 5.f), p.y / r * (e - 5.f)); return h;
}
bool inLand(float x, float y, float m) { const float q = x * x + y * y, in = innerRim() - m; if (in > 0 && q < in * in) return true; return std::sqrt(q) < landEdge(std::atan2(y, x)) - m; }

// ------------------------------------------------------------------ Boden gegen Strahl und Kapsel, nur ausserhalb des Quadrats
static void groundTri(V3 o, V3 d, RayHit& r, const V3& a, const V3& b, const V3& c) { float t; if (rayTri(o, d, a, b, c, t) && t < r.t) { r.hit = true; r.t = t; r.n = norm(cross(b - a, c - a)); r.mat = uint8_t(Mat::Terrain); r.flags = 0; } }
static void groundPiece(V3 o, V3 d, float ta, float tb, RayHit& r) {
	if (std::fabs(d.z) > 1e-7f) { const float t = (kTop - o.z) / d.z; if (d.z < 0) ta = std::max(ta, t); else tb = std::min(tb, t); } else if (o.z > kTop) return; if (ta >= tb) return;
	walkCells(o, d, ta, tb, -kH, -kH, kC, [&](int i, int j, float t0, float t1) {
		if (i < 0 || j < 0 || i >= kN || j >= kN) return true; const float z0 = o.z + d.z * t0, z1 = o.z + d.z * t1, a = node(i, j), b = node(i + 1, j), c = node(i + 1, j + 1), e = node(i, j + 1);
		if (std::max(z0, z1) + .02f < std::min(std::min(a, b), std::min(c, e)) || std::min(z0, z1) - .02f > std::max(std::max(a, b), std::max(c, e))) return true;
		const float X = float(i) * kC - kH, Y = float(j) * kC - kH; const V3 A{X, Y, a}, B{X + kC, Y, b}, C{X + kC, Y + kC, c}, E{X, Y + kC, e}; groundTri(o, d, r, A, B, C); groundTri(o, d, r, A, C, E); return !(r.hit && r.t <= t1);
	});
}
void groundRay(V3 o, V3 d, RayHit& r) {
	if (std::fabs(d.x) < 1e-6f && std::fabs(d.y) < 1e-6f) { // senkrecht: der haeufigste Fall
		if (!outerAt(o.x, o.y)) return; const float t = (landGround(o.x, o.y) - o.z) / d.z; if (t > 1e-5f && t < r.t) { r.hit = true; r.t = t; r.n = landFace(o.x, o.y); r.mat = uint8_t(Mat::Terrain); r.flags = 0; } return;
	}
	float in = 0, out = r.t; for (int k = 0; k < 2; ++k) { const float O = k ? o.y : o.x, D = k ? d.y : d.x; if (std::fabs(D) < 1e-8f) { if (std::fabs(O) >= kOuterIn) out = -1; continue; } float a = (-kOuterIn - O) / D, b = (kOuterIn - O) / D; if (a > b) std::swap(a, b); in = std::max(in, a); out = std::min(out, b); }
	const float T = r.t; if (in >= out) { groundPiece(o, d, 0, T, r); return; } if (in > 0) groundPiece(o, d, 0, in, r); if (out < r.t) groundPiece(o, d, out, r.t, r); // das alte Quadrat dazwischen gehoert dem Tal
}
void groundCap(const CapHit& h) {
	const int i0 = std::clamp(int(std::floor((h.lo.x + kH) / kC)), 0, kN - 1), i1 = std::clamp(int(std::floor((h.hi.x + kH) / kC)), 0, kN - 1), j0 = std::clamp(int(std::floor((h.lo.y + kH) / kC)), 0, kN - 1), j1 = std::clamp(int(std::floor((h.hi.y + kH) / kC)), 0, kN - 1);
	constexpr int in0 = int((kLandHalf - kOuterIn) / kLandCell), in1 = kN - in0; // Zellen des Tals
	for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) { if (i >= in0 && i < in1 && j >= in0 && j < in1) continue; const float a = node(i, j), b = node(i + 1, j), c = node(i + 1, j + 1), e = node(i, j + 1); if (std::max(std::max(a, b), std::max(c, e)) < h.lo.z) continue;
		const float X = float(i) * kC - kH, Y = float(j) * kC - kH; const V3 A{X, Y, a}, B{X + kC, Y, b}, C{X + kC, Y + kC, c}, E{X, Y + kC, e}; h.tri(A, B, C, uint8_t(Mat::Terrain), 0); h.tri(A, C, E, uint8_t(Mat::Terrain), 0); }
}

// ------------------------------------------------------------------ Feste Koerper: je Kachel ein Gitter von 2 m, gebaut beim ersten Bedarf
struct OuterLock { std::recursive_mutex m; };
struct Outer::Grid { std::vector<Tri> more; /* aus Formen, hinter tile.tris gezaehlt */ std::vector<Pole> posts; /* nur gridFest: eigene Abschrift */ std::vector<uint32_t> start, item; /* oberstes Bit: Pfosten */ std::vector<int16_t> lo, hi; /* Hoehen je Zelle in 1/32 m */ float z0 = 1e9f, z1 = -1e9f; };
constexpr uint32_t kPostBit = 0x80000000u; constexpr float kReach = 16.f, kSlack = .01f; // so weit darf Nachschub ueber seine Landkachel hinausragen
static V2 corner(int t) { return {float(t % Outer::kTiles) * Outer::kTile - kH, float(t / Outer::kTiles) * Outer::kTile - kH}; }
static inline int cellOf(float v, float v0) { return std::clamp(int((v - v0) / Outer::kCell), 0, Outer::kCells - 1); }

Outer::Outer() : tile(std::make_unique<Tile[]>(size_t(kTiles) * size_t(kTiles))), filled(std::make_unique<std::atomic<uint8_t>[]>(size_t(kLandTiles) * size_t(kLandTiles))), lock(std::make_unique<OuterLock>()) {}
Outer::~Outer() { for (int t = 0; t < kTiles * kTiles; ++t) { delete tile[size_t(t)].grid.load(); delete tile[size_t(t)].fest.load(); } }
int Outer::tileAt(float x, float y) { const int i = int(std::floor((x + kH) / kTile)), j = int(std::floor((y + kH) / kTile)); return i < 0 || j < 0 || i >= kTiles || j >= kTiles ? -1 : j * kTiles + i; }
template <class F> static void eachTile(V3 lo, V3 hi, F&& f) {
	const int i0 = std::clamp(int(std::floor((lo.x + kH) / Outer::kTile)), 0, Outer::kTiles - 1), i1 = std::clamp(int(std::floor((hi.x + kH) / Outer::kTile)), 0, Outer::kTiles - 1), j0 = std::clamp(int(std::floor((lo.y + kH) / Outer::kTile)), 0, Outer::kTiles - 1), j1 = std::clamp(int(std::floor((hi.y + kH) / Outer::kTile)), 0, Outer::kTiles - 1);
	for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) f(j * Outer::kTiles + i);
}
static const V3 kPad{kSlack, kSlack, 0};
void Outer::add(int, const std::vector<Tri>& ts) { for (const Tri& q : ts) eachTile(vmin(q.a, vmin(q.b, q.c)) - kPad, vmax(q.a, vmax(q.b, q.c)) + kPad, [&](int t) { Tile& T = tile[size_t(t)]; if (T.grid.load(std::memory_order_relaxed)) return; T.tris.push_back(q); T.any = true; }); }
void Outer::add(int, const std::vector<Pole>& ps) { for (const Pole& q : ps) eachTile(q.p - V3{q.r + kSlack, q.r + kSlack, 0}, q.p + V3{q.r + kSlack, q.r + kSlack, q.h}, [&](int t) { Tile& T = tile[size_t(t)]; if (T.grid.load(std::memory_order_relaxed)) return; T.posts.push_back(q); T.any = true; }); }
int Outer::shape(std::vector<Tri> t) { shapes.push_back(std::move(t)); return int(shapes.size()) - 1; }
static Tri moved(const Tri& q, const Xf& x, float s) { return {x.at(q.a * s), x.at(q.b * s), x.at(q.c * s), q.mat, q.flags}; }
void Outer::place(int s, const Xf& x, float scale) {
	if (s < 0 || size_t(s) >= shapes.size() || shapes[size_t(s)].empty()) return; Ref r{s, x, scale, {1e9f, 1e9f, 1e9f}, {-1e9f, -1e9f, -1e9f}}; for (const Tri& q : shapes[size_t(s)]) { const Tri m = moved(q, x, scale); r.lo = vmin(r.lo, vmin(m.a, vmin(m.b, m.c))); r.hi = vmax(r.hi, vmax(m.a, vmax(m.b, m.c))); }
	const uint32_t k = uint32_t(refs.size()); refs.push_back(r); eachTile(r.lo - kPad, r.hi + kPad, [&](int t) { tile[size_t(t)].refs.push_back(k); tile[size_t(t)].any = true; });
}
void Outer::source(Fill f) { if (!f) return; if (fills.empty()) for (int t = 0; t < kTiles * kTiles; ++t) { Tile& T = tile[size_t(t)]; T.tris0 = uint32_t(T.tris.size()); T.posts0 = uint32_t(T.posts.size()); } fills.push_back(f); }

void Outer::fill(int land) const { // unter dem Schloss
	if (filled[size_t(land)].load(std::memory_order_relaxed)) return; filled[size_t(land)].store(1, std::memory_order_relaxed); std::vector<Tri> t; std::vector<Pole> p; for (Fill f : fills) f(land % kLandTiles, land / kLandTiles, t, p); Outer& me = const_cast<Outer&>(*this); me.add(-1, t); me.add(-1, p); // nur Kacheln, deren Gitter noch nicht steht
}
void Outer::build(const Outer& o, int t, Grid& g, bool fest) {
	const Tile& T = o.tile[size_t(t)]; if (fest) { g.more.assign(T.tris.begin(), T.tris.begin() + T.tris0); g.posts.assign(T.posts.begin(), T.posts.begin() + T.posts0); } const std::vector<Pole>& P = fest ? g.posts : T.posts; const V2 c0 = corner(t); const float x1 = c0.x + kTile, y1 = c0.y + kTile;
	for (uint32_t k : T.refs) { const Ref& r = o.refs[k]; for (const Tri& q : o.shapes[size_t(r.shape)]) { const Tri m = moved(q, r.x, r.scale); const V3 lo = vmin(m.a, vmin(m.b, m.c)) - kPad, hi = vmax(m.a, vmax(m.b, m.c)) + kPad; if (hi.x >= c0.x && lo.x <= x1 && hi.y >= c0.y && lo.y <= y1) g.more.push_back(m); } }
	const uint32_t n0 = fest ? 0 : uint32_t(T.tris.size()), n = n0 + uint32_t(g.more.size()); constexpr size_t C2 = size_t(kCells) * size_t(kCells); if (!n && P.empty()) return;
	g.start.assign(C2 + 1, 0); g.lo.assign(C2, INT16_MAX); g.hi.assign(C2, INT16_MIN); std::vector<uint32_t> at;
	auto each = [&](auto&& f) { // f(Eintrag, x0, x1, y0, y1, z0, z1)
		for (uint32_t i = 0; i < n; ++i) { const Tri& q = i < n0 ? T.tris[i] : g.more[i - n0]; const V3 lo = vmin(q.a, vmin(q.b, q.c)), hi = vmax(q.a, vmax(q.b, q.c)); f(i, cellOf(lo.x - kSlack, c0.x), cellOf(hi.x + kSlack, c0.x), cellOf(lo.y - kSlack, c0.y), cellOf(hi.y + kSlack, c0.y), lo.z, hi.z); }
		for (uint32_t i = 0; i < uint32_t(P.size()); ++i) { const Pole& q = P[i]; const float e = q.r + kSlack; f(i | kPostBit, cellOf(q.p.x - e, c0.x), cellOf(q.p.x + e, c0.x), cellOf(q.p.y - e, c0.y), cellOf(q.p.y + e, c0.y), q.p.z, q.p.z + q.h); } };
	each([&](uint32_t, int a, int b, int c, int d, float z0, float z1) { const int16_t l = int16_t(clampf(std::floor(z0 * 32.f), -32000, 32000)), h = int16_t(clampf(std::ceil(z1 * 32.f), -32000, 32000)); g.z0 = std::min(g.z0, z0); g.z1 = std::max(g.z1, z1); for (int y = c; y <= d; ++y) for (int x = a; x <= b; ++x) { const size_t k = size_t(y * kCells + x); ++g.start[k + 1]; g.lo[k] = std::min(g.lo[k], l); g.hi[k] = std::max(g.hi[k], h); } });
	for (size_t k = 0; k < C2; ++k) g.start[k + 1] += g.start[k]; at.assign(g.start.begin(), g.start.end() - 1); g.item.resize(g.start[C2]); each([&](uint32_t i, int a, int b, int c, int d, float, float) { for (int y = c; y <= d; ++y) for (int x = a; x <= b; ++x) g.item[at[size_t(y * kCells + x)]++] = i; });
}
const Outer::Grid* Outer::grid(int t) const {
	Tile& T = tile[size_t(t)]; if (const Grid* g = T.grid.load(std::memory_order_acquire)) return g; const std::lock_guard<std::recursive_mutex> hold(lock->m); if (const Grid* g = T.grid.load(std::memory_order_relaxed)) return g;
	if (!fills.empty()) { const V2 c = corner(t); const int i0 = std::max(0, int(std::floor((c.x - kReach + kH) / kLandTile))), i1 = std::min(kLandTiles - 1, int(std::floor((c.x + kTile + kReach + kH) / kLandTile))), j0 = std::max(0, int(std::floor((c.y - kReach + kH) / kLandTile))), j1 = std::min(kLandTiles - 1, int(std::floor((c.y + kTile + kReach + kH) / kLandTile))); for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) fill(j * kLandTiles + i); }
	auto g = std::make_unique<Grid>(); build(*this, t, *g); T.grid.store(g.get(), std::memory_order_release); return g.release();
}
const Outer::Grid* Outer::gridFest(int t) const { // haengt an nichts, was spaeter noch waechst: darum mit eigener Abschrift
	if (fills.empty()) return grid(t); Tile& T = tile[size_t(t)]; if (const Grid* g = T.fest.load(std::memory_order_acquire)) return g; const std::lock_guard<std::recursive_mutex> hold(lock->m); if (const Grid* g = T.fest.load(std::memory_order_relaxed)) return g;
	auto g = std::make_unique<Grid>(); build(*this, t, *g, true); T.fest.store(g.get(), std::memory_order_release); return g.release();
}
void Outer::festWeg() const { const std::lock_guard<std::recursive_mutex> hold(lock->m); for (int t = 0; t < kTiles * kTiles; ++t) delete tile[size_t(t)].fest.exchange(nullptr); }

void Outer::ray(V3 o, V3 d, RayHit& r, bool camera, bool fest) const {
	const bool eigen = fest && !fills.empty();
	groundRay(o, d, r);
	walkCells(o, d, 0, r.t, -kH, -kH, kTile, [&](int i, int j, float t0, float t1) {
		if (i < 0 || j < 0 || i >= kTiles || j >= kTiles) return t0 < r.t; const int t = j * kTiles + i; const Tile& T = tile[size_t(t)]; if (!T.any && (fest || fills.empty())) return t0 < r.t; const Grid& g = *(fest ? gridFest(t) : grid(t)); if (g.item.empty()) return t0 < r.t;
		const float za = o.z + d.z * t0, zb = o.z + d.z * t1; if (std::max(za, zb) < g.z0 || std::min(za, zb) > g.z1) return t0 < r.t; const V2 c0 = corner(t); const uint32_t n0 = eigen ? 0 : uint32_t(T.tris.size()); const std::vector<Pole>& P = eigen ? g.posts : T.posts;
		walkCells(o, d, t0, std::min(t1, r.t), c0.x, c0.y, kCell, [&](int x, int y, float u0, float u1) {
			const size_t k = size_t(std::clamp(y, 0, kCells - 1) * kCells + std::clamp(x, 0, kCells - 1)); const float ya = (o.z + d.z * u0) * 32.f, yb = (o.z + d.z * u1) * 32.f; if (std::max(ya, yb) + 1 < float(g.lo[k]) || std::min(ya, yb) - 1 > float(g.hi[k])) return u0 < r.t;
			for (uint32_t s = g.start[k]; s < g.start[k + 1]; ++s) { const uint32_t e = g.item[s];
				if (e & kPostBit) { const Pole& q = P[e & ~kPostBit]; if (camera && (q.flags & kTriThin)) continue; float h; V3 n; if (rayPost(o, d, q, r.t, h, n)) { r.hit = true; r.t = h; r.n = n; r.mat = q.mat; r.flags = q.flags; } }
				else { const Tri& q = e < n0 ? T.tris[e] : g.more[e - n0]; if (camera && (q.flags & kTriThin) && q.mat != uint8_t(Mat::Glass)) continue; float h; if (rayTri(o, d, q.a, q.b, q.c, h) && h < r.t) { r.hit = true; r.t = h; r.n = norm(cross(q.b - q.a, q.c - q.a)); r.mat = q.mat; r.flags = q.flags; } } }
			return u1 < r.t; });
		return t1 < r.t; });
}

void Outer::capsule(V3 a, V3 b, float r, std::vector<Contact>& out) const {
	const CapHit h(a, b, r, out); groundCap(h);
	eachTile(h.lo, h.hi, [&](int t) {
		const Tile& T = tile[size_t(t)]; if (!T.any && fills.empty()) return; const Grid& g = *grid(t); if (g.item.empty() || h.hi.z < g.z0 || h.lo.z > g.z1) return; const V2 c0 = corner(t); const uint32_t n0 = uint32_t(T.tris.size());
		const int x0 = cellOf(h.lo.x, c0.x), x1 = cellOf(h.hi.x, c0.x), y0 = cellOf(h.lo.y, c0.y), y1 = cellOf(h.hi.y, c0.y); auto first = [&](float lx, float ly, int x, int y) { return std::max(cellOf(lx - kSlack, c0.x), x0) == x && std::max(cellOf(ly - kSlack, c0.y), y0) == y; }; // jeder Koerper nur in der ersten Zelle, die er mit der Kapsel teilt
		for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) { const size_t k = size_t(y * kCells + x); if (h.hi.z * 32.f + 1 < float(g.lo[k]) || h.lo.z * 32.f - 1 > float(g.hi[k])) continue;
			for (uint32_t s = g.start[k]; s < g.start[k + 1]; ++s) { const uint32_t e = g.item[s];
				if (e & kPostBit) { const Pole& q = T.posts[e & ~kPostBit]; if (first(q.p.x - q.r, q.p.y - q.r, x, y)) h.post(q); }
				else { const Tri& q = e < n0 ? T.tris[e] : g.more[e - n0]; if (first(std::min(q.a.x, std::min(q.b.x, q.c.x)), std::min(q.a.y, std::min(q.b.y, q.c.y)), x, y)) h.tri(q.a, q.b, q.c, q.mat, q.flags); } } }
	});
}
bool Outer::clear(V3 lo, V3 hi) const {
	bool free = true; eachTile(lo, hi, [&](int t) {
		if (!free || (!tile[size_t(t)].any && fills.empty())) return; const Grid& g = *grid(t); if (g.item.empty() || hi.z < g.z0 || lo.z > g.z1) return; const V2 c0 = corner(t);
		for (int y = cellOf(lo.y, c0.y), y1 = cellOf(hi.y, c0.y); y <= y1 && free; ++y) for (int x = cellOf(lo.x, c0.x), x1 = cellOf(hi.x, c0.x); x <= x1; ++x) { const size_t k = size_t(y * kCells + x); if (g.start[k] != g.start[k + 1] && hi.z * 32.f >= float(g.lo[k]) && lo.z * 32.f <= float(g.hi[k])) { free = false; break; } } });
	return free;
}
void Outer::posts(V3 lo, V3 hi, std::vector<Pole>& out) const {
	eachTile(lo, hi, [&](int t) { if (!tile[size_t(t)].any && fills.empty()) return; const Grid& g = *grid(t); if (g.item.empty()) return; const V2 c0 = corner(t); const float ox = std::max(lo.x, c0.x), oy = std::max(lo.y, c0.y);
		for (const Pole& q : tile[size_t(t)].posts) if (q.p.x >= ox && q.p.x <= hi.x && q.p.x < c0.x + kTile && q.p.y >= oy && q.p.y <= hi.y && q.p.y < c0.y + kTile && q.p.z <= hi.z && q.p.z + q.h >= lo.z) out.push_back(q); }); // jeder nur bei der Kachel, in der er steht
}

// ------------------------------------------------------------------ Vorarbeit
constexpr int kBlock = 16, kBlocks = kN / kBlock; constexpr float kBlockM = float(kBlock) * kC; static std::atomic<uint16_t> gBlock[size_t(kBlocks) * size_t(kBlocks)]; // je 40 m: so viele Ecken sind schon da
static float gap(V3 q, float x, float y, float s) { return len(V2{std::max(std::max(x - q.x, q.x - x - s), 0.f), std::max(std::max(y - q.y, q.y - y - s), 0.f)}); }
int Outer::ready(const V3* at, const V3* v, int n, int work) const {
	struct Want { float d; int k; }; thread_local std::vector<Want> want; want.clear(); int used = 0; static const float ahead[4] = {0, 1.2f, 2.4f, 3.6f};
	auto near = [&](float reach, float size, int count, int looks, auto&& open) { for (int p = 0; p < n; ++p) for (int s = 0; s < looks; ++s) { V3 q = at[p] + clampLen(flat(v[p]) * ahead[s], 110.f); if (s && len2(flat(q - at[p])) < 16.f) break; const int i0 = std::max(0, int(std::floor((q.x - reach + kH) / size))), i1 = std::min(count - 1, int(std::floor((q.x + reach + kH) / size))), j0 = std::max(0, int(std::floor((q.y - reach + kH) / size))), j1 = std::min(count - 1, int(std::floor((q.y + reach + kH) / size)));
		for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) { const float x = float(i) * size - kH, y = float(j) * size - kH; if (x >= -kOuterIn && x + size <= kOuterIn && y >= -kOuterIn && y + size <= kOuterIn) continue; const float d = gap(q, x, y, size); if (d <= reach && open(j * count + i)) want.push_back({d + float(s) * 14.f, j * count + i}); } } };
	near(54.f, kBlockM, kBlocks, 4, [](int k) { return gBlock[size_t(k)].load(std::memory_order_relaxed) < kBlock * kBlock; }); std::sort(want.begin(), want.end(), [](const Want& a, const Want& b) { return a.d < b.d || (a.d == b.d && a.k < b.k); });
	for (const Want& w : want) { std::atomic<uint16_t>& B = gBlock[size_t(w.k)]; int k = B.load(std::memory_order_relaxed); const int i0 = w.k % kBlocks * kBlock, j0 = w.k / kBlocks * kBlock; for (; k < kBlock * kBlock && used < work; ++k) { const int i = i0 + k % kBlock, j = j0 + k / kBlock; if (!gNode[size_t(j) * size_t(kRow) + size_t(i)].load(std::memory_order_relaxed)) { cold(i, j); ++used; } } B.store(uint16_t(k), std::memory_order_relaxed); if (used >= work) return used; }
	want.clear(); near(48.f, kTile, kTiles, 3, [&](int t) { const Tile& T = tile[size_t(t)]; return !T.grid.load(std::memory_order_acquire) && (T.any || !fills.empty()); }); std::sort(want.begin(), want.end(), [](const Want& a, const Want& b) { return a.d < b.d || (a.d == b.d && a.k < b.k); });
	for (const Want& w : want) {
		if (used * 2 > work && used) return used; const V2 c = corner(w.k);
		if (!fills.empty()) for (int j = std::max(0, int((c.y - kReach + kH) / kLandTile)); j <= std::min(kLandTiles - 1, int((c.y + kTile + kReach + kH) / kLandTile)); ++j) for (int i = std::max(0, int((c.x - kReach + kH) / kLandTile)); i <= std::min(kLandTiles - 1, int((c.x + kTile + kReach + kH) / kLandTile)); ++i) if (!filled[size_t(j * kLandTiles + i)].load(std::memory_order_relaxed)) { const std::lock_guard<std::recursive_mutex> hold(lock->m); fill(j * kLandTiles + i); return std::max(work, used + 1); } // hoechstens eine Landkachel Nachschub je Aufruf
		if (!tile[size_t(w.k)].grid.load(std::memory_order_acquire)) used += 12 + int(grid(w.k)->item.size() / 48);
	}
	return used;
}

// ------------------------------------------------------------------ Regeldatei: nur Woerter zu 32 Bit, je Kachel ihre Listen in der alten Reihenfolge, darum antwortet eine gelesene Welt bitgleich
namespace {
struct Put { std::vector<uint8_t>& o; void u(uint32_t v) { for (int k = 0; k < 4; ++k) o.push_back(uint8_t(v >> (8 * k))); } void f(float v) { u(std::bit_cast<uint32_t>(v)); } void v(V3 q) { f(q.x); f(q.y); f(q.z); } };
struct Get { const uint8_t*& p; const uint8_t* e; bool ok = true; uint32_t u() { if (e - p < 4) { ok = false; return 0; } const uint32_t v = uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24; p += 4; return v; } float f() { const float v = std::bit_cast<float>(u()); if (!(std::fabs(v) < 1e7f)) ok = false; return v; } V3 v() { V3 q; q.x = f(); q.y = f(); q.z = f(); return q; } size_t n(size_t words) { const size_t k = u(); if (k > size_t(e - p) / (words * 4)) { ok = false; return 0; } return k; } };
void putTris(Put& o, const std::vector<Tri>& t) { o.u(uint32_t(t.size())); for (const Tri& q : t) { o.v(q.a); o.v(q.b); o.v(q.c); o.u(uint32_t(q.mat) | uint32_t(q.flags) << 8); } }
void getTris(Get& r, std::vector<Tri>& t) { const size_t n = r.n(10); t.reserve(n); for (size_t k = 0; k < n && r.ok; ++k) { Tri q; q.a = r.v(); q.b = r.v(); q.c = r.v(); const uint32_t m = r.u(); q.mat = uint8_t(m); q.flags = uint8_t(m >> 8); t.push_back(q); } }
}
constexpr uint32_t kOuterMark = 0x31454F41u; // "AOE1"
size_t Outer::bodies() const { size_t n = 0; for (int t = 0; t < kTiles * kTiles; ++t) n += tile[size_t(t)].tris.size() + tile[size_t(t)].posts.size(); for (const Ref& r : refs) n += shapes[size_t(r.shape)].size(); return n; }
void Outer::write(std::vector<uint8_t>& o) const {
	if (!fills.empty()) { const std::lock_guard<std::recursive_mutex> hold(lock->m); for (int k = 0; k < kLandTiles * kLandTiles; ++k) fill(k); }
	Put w{o}; w.u(kOuterMark); w.u(uint32_t(shapes.size())); for (const auto& s : shapes) putTris(w, s); w.u(uint32_t(refs.size())); for (const Ref& r : refs) { w.u(uint32_t(r.shape)); w.v(r.x.p); w.f(r.x.q.x); w.f(r.x.q.y); w.f(r.x.q.z); w.f(r.x.q.w); w.f(r.scale); w.v(r.lo); w.v(r.hi); }
	for (int t = 0; t < kTiles * kTiles; ++t) { const Tile& T = tile[size_t(t)]; putTris(w, T.tris); w.u(uint32_t(T.posts.size())); for (const Pole& q : T.posts) { w.v(q.p); w.f(q.r); w.f(q.h); w.u(uint32_t(q.mat) | uint32_t(q.flags) << 8); } w.u(uint32_t(T.refs.size())); for (uint32_t k : T.refs) w.u(k); }
}
bool Outer::read(const uint8_t*& p, const uint8_t* end) {
	auto empty = [&] { for (int t = 0; t < kTiles * kTiles; ++t) { Tile& T = tile[size_t(t)]; delete T.grid.exchange(nullptr); T.tris.clear(); T.posts.clear(); T.refs.clear(); T.any = false; } shapes.clear(); refs.clear(); fills.clear(); }; empty(); Get r{p, end};
	if (r.u() != kOuterMark) return false; const size_t ns = r.n(1); for (size_t k = 0; k < ns && r.ok; ++k) { shapes.emplace_back(); getTris(r, shapes.back()); } const size_t nr = r.n(15); for (size_t k = 0; k < nr && r.ok; ++k) { Ref q; q.shape = int(r.u()); q.x.p = r.v(); q.x.q.x = r.f(); q.x.q.y = r.f(); q.x.q.z = r.f(); q.x.q.w = r.f(); q.scale = r.f(); q.lo = r.v(); q.hi = r.v(); if (q.shape < 0 || size_t(q.shape) >= shapes.size()) r.ok = false; refs.push_back(q); }
	for (int t = 0; t < kTiles * kTiles && r.ok; ++t) { Tile& T = tile[size_t(t)]; getTris(r, T.tris); const size_t np = r.n(6); for (size_t k = 0; k < np && r.ok; ++k) { Pole q; q.p = r.v(); q.r = r.f(); q.h = r.f(); const uint32_t m = r.u(); q.mat = uint8_t(m); q.flags = uint8_t(m >> 8); T.posts.push_back(q); } const size_t nk = r.n(1); for (size_t k = 0; k < nk && r.ok; ++k) { const uint32_t q = r.u(); if (q >= refs.size()) r.ok = false; T.refs.push_back(q); } T.any = !T.tris.empty() || !T.posts.empty() || !T.refs.empty(); }
	if (!r.ok) empty(); return r.ok;
}
} // namespace aether
