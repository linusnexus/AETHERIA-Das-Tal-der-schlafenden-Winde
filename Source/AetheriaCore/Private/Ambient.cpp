#include "Aether/Ambient.h"
#include "Aether/Berg.h"
#include "Aether/Realm.h"
#include "Aether/World.h"
#include <cstring>

namespace aether {
namespace {
// Stoffgruppen der Wuerfelwelt und ihre Grundfarben (linear). 0 ist Luft
enum Vox : uint8_t { kAir, kGrass, kPath, kRock, kSnow, kWood, kLight, kStone, kMarble, kGem, kDark, kLeaf, kCloth, kVoxN };
constexpr V3 kAlbedo[kVoxN] = {{0, 0, 0}, {.115f, .150f, .055f}, {.30f, .24f, .17f}, {.24f, .235f, .24f}, {.74f, .78f, .84f}, {.27f, .185f, .11f}, {.62f, .56f, .46f}, {.31f, .31f, .32f}, {.60f, .575f, .53f}, {.22f, .34f, .42f}, {.085f, .078f, .115f}, {.10f, .135f, .045f}, {.34f, .30f, .24f}};
uint8_t voxOf(const Tri& t) { switch (Mat(t.mat)) { case Mat::Terrain: return bergKasten(t.a.x, t.a.y) ? kSnow : kGrass; /* vor dem Tor von Hallgrund liegt Schnee, kein Gras */ case Mat::Rock: return t.a.z < kDeepZ ? kDark : kRock; case Mat::Planks: case Mat::Timber: case Mat::Floor: case Mat::Log: case Mat::Bark: return kWood; case Mat::Plaster: case Mat::Paper: return kLight; case Mat::Marble: return kMarble; case Mat::Crystal: case Mat::Glaze: return kGem; case Mat::Cloth: case Mat::Rope: return kCloth; case Mat::Cloud: return kSnow; default: return kStone; } }
inline int wrap(int v, int n) { v %= n; return v < 0 ? v + n : v; }
inline int fl(float v) { const int i = int(v); return v < float(i) ? i - 1 : i; }
constexpr V3 kAxis[6] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
inline V3 mul(V3 a, V3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
inline V3 rgb(Col c) { return {c.r, c.g, c.b}; }
constexpr V3 kFloorLight{.0075f, .0085f, .0135f}; // ganz schwarz wird es nirgends
}

AmbientSky ambientSky(const Air& a, V3 sunDir) {
	AmbientSky s; const float low = sat(1.f - std::fabs(sunDir.z) * 2.6f) * (1 - a.night), over = a.over; s.sun = rgb(a.sun); s.sunDir = sunDir.z < .05f ? norm(V3{sunDir.x, sunDir.y, .08f}) : sunDir; s.ground = a.heaven < .5f && a.abyss < .5f; s.deep = a.abyss;
	V3 z = mix(V3{.185f, .300f, .560f}, V3{.200f, .235f, .420f}, low), h = mix(V3{.265f, .330f, .430f}, V3{.420f, .300f, .250f}, low); z = mix(z, V3{.290f, .330f, .390f}, over); h = mix(h, V3{.300f, .330f, .370f}, over); z = mix(z, V3{.030f, .050f, .118f}, a.night); h = mix(h, V3{.034f, .050f, .098f}, a.night);
	const V3 hz = mix(V3{.185f, .270f, .520f}, V3{.060f, .080f, .190f}, a.night), hs = mix(V3{.225f, .245f, .360f}, V3{.056f, .070f, .155f}, a.night), hu = mix(V3{.250f, .235f, .290f}, V3{.052f, .060f, .130f}, a.night), az{.044f, .052f, .126f}, as{.054f, .040f, .094f}, au{.064f, .026f, .056f};
	s.zenith = mix(mix(z, hz, a.heaven), az, a.abyss); s.side = mix(mix(h, hs, a.heaven), as, a.abyss); s.under = mix(mix(mul(kAlbedo[kGrass], s.sun * (.8f * std::max(.1f, s.sunDir.z)) + z), hu, a.heaven), au, a.abyss); return s;
}

// ------------------------------------------------------------------ Wuerfelwelt
constexpr V3 kBergDunkel{.0100f, .0078f, .0062f}; // Restlicht im Berg, warm
static V3 bergGrund(V3 p) { return kBergDunkel * mix(1.f, 3.2f, smooth(kSchachtMitte.x - 26.f, kSchachtMitte.x - 16.f, p.x)); } // im weiten Schacht streuen Dunst und Wasser, was die vielen Laternen hergeben
static bool durchsTor(V3 o, V3 d) { if (d.x > -.05f) return false; const V3 p = o + d * ((kLochX0 + 2.f - o.x) / d.x); return std::fabs(p.y - kBergVor.y) < 4.2f && p.z > 100.f && p.z < 121.f; } // der Strahl geht durch Tor oder Loggia hinaus
uint8_t Ambient::voxel(int x, int y, int z) const {
	const int bx = x >> 4, by = y >> 4, bz = z >> 4; const size_t i = size_t(wrap(bz, BZ)) * BX * BX + size_t(wrap(by, BX)) * BX + size_t(wrap(bx, BX)); const Brick& q = brick[i]; if (q.x != bx || q.y != by || q.z != bz || !q.any) return 0; return vox[i * 4096 + size_t((z & 15) << 8 | (y & 15) << 4 | (x & 15))];
}
void Ambient::trees(const World& w) { // Kronen: je Vorlage die Huelle des Laubs, je 16-m-Feld die Staemme
	crownLo.assign(w.protos.size(), {}); crownHi.assign(w.protos.size(), {}); for (size_t i = 0; i < w.protos.size(); ++i) { V3 lo{1e9f, 1e9f, 1e9f}, hi = -lo; for (const Vertex& v : w.protos[i].m[size_t(Mat::Foliage)].v) { lo = {std::min(lo.x, v.p.x), std::min(lo.y, v.p.y), std::min(lo.z, v.p.z)}; hi = {std::max(hi.x, v.p.x), std::max(hi.y, v.p.y), std::max(hi.z, v.p.z)}; } if (hi.z - lo.z > 1.8f) { crownLo[i] = lo; crownHi[i] = hi; } }
	auto key = [](V3 p) { return size_t(std::clamp(int((p.y + 700) / 16), 0, 87)) * 88 + size_t(std::clamp(int((p.x + 700) / 16), 0, 87)); }; treeFirst.assign(88 * 88 + 1, 0); auto good = [&](const Inst& t) { return t.proto < crownHi.size() && crownHi[t.proto].z > crownLo[t.proto].z; };
	for (const Inst& t : w.inst) if (good(t)) ++treeFirst[key(t.x.p) + 1]; for (size_t i = 1; i < treeFirst.size(); ++i) treeFirst[i] += treeFirst[i - 1]; treeId.resize(treeFirst.back()); std::vector<uint32_t> at(treeFirst.begin(), treeFirst.end() - 1); for (uint32_t i = 0; i < w.inst.size(); ++i) if (good(w.inst[i])) treeId[at[key(w.inst[i].x.p)]++] = i;
}
bool Ambient::fill(const World& w, const TriBins& bins, Brick& q) {
	uint8_t* v = &vox[size_t(&q - brick.data()) * 4096]; std::memset(v, 0, 4096); q.any = false; const V3 lo{float(q.x * B), float(q.y * B), float(q.z * B)}, hi = lo + V3{B, B, B}; auto set = [&](float x, float y, float z, uint8_t m) { const int ix = fl(x - lo.x), iy = fl(y - lo.y), iz = fl(z - lo.z); if ((ix | iy | iz) & ~15) return; uint8_t& c = v[iz << 8 | iy << 4 | ix]; if (!c || c == kLeaf) c = m; q.any = true; };
	if (hi.z > kDeepZ && lo.z < 230) for (int y = 0; y < B; ++y) for (int x = 0; x < B; ++x) { const float X = lo.x + float(x) + .5f, Y = lo.y + float(y) + .5f; if (std::fabs(X) > Terrain::kHalf || std::fabs(Y) > Terrain::kHalf || Terrain::inVolume(X, Y)) continue; const float h = w.terrain.height(X, Y); const int top = std::min(15, fl(h - lo.z)); if (top < 0) continue; const size_t c = size_t(std::clamp(int((Y + Terrain::kHalf) / Terrain::kCell + .5f), 0, Terrain::N)) * size_t(Terrain::N + 1) + size_t(std::clamp(int((X + Terrain::kHalf) / Terrain::kCell + .5f), 0, Terrain::N)); const Col mk = c < w.terrain.mask.size() ? w.terrain.mask[c] : Col{0, 0, 0, 1}; const uint8_t m = mk.b > .5f ? kSnow : mk.r > .5f ? kRock : mk.g > .45f ? kPath : kGrass; for (int z = 0; z <= top; ++z) v[z << 8 | y << 4 | x] = m; q.any = true; }
	bins.each(lo, hi, [&](const Tri& t) { if (t.mat == uint8_t(Mat::Glass) || t.mat == uint8_t(Mat::Rope)) return; const uint8_t m = voxOf(t); const V3 e = t.b - t.a, f = t.c - t.a; const float L = std::sqrt(std::max({len2(e), len2(f), len2(t.c - t.b)})); const int n = std::min(64, int(L / .7f) + 1); for (int i = 0; i <= n; ++i) for (int j = 0; j <= n - i; ++j) { const V3 p = t.a + e * ((float(i) + .02f) / (float(n) + .06f)) + f * ((float(j) + .02f) / (float(n) + .06f)); set(p.x, p.y, p.z, m); } });
	if (!treeFirst.empty() && std::fabs(lo.x) < 680 && std::fabs(lo.y) < 680) { const int ax = int((lo.x + 700) / 16), ay = int((lo.y + 700) / 16); for (int by = std::max(0, ay - 1); by <= std::min(87, ay + 1); ++by) for (int bx = std::max(0, ax - 1); bx <= std::min(87, ax + 1); ++bx) for (uint32_t k = treeFirst[size_t(by * 88 + bx)]; k < treeFirst[size_t(by * 88 + bx) + 1]; ++k) { const Inst& t = w.inst[treeId[k]]; const V3 a = crownLo[t.proto] * t.scale, b = crownHi[t.proto] * t.scale, m = t.x.p + V3{0, 0, (a.z + b.z) * .5f}; const float rz = (b.z - a.z) * .5f, r = std::max(b.x - a.x, b.y - a.y) * .42f; for (float z = std::max(lo.z, m.z - rz) + .5f; z < std::min(hi.z, m.z + rz); z += 1) { const float u = (z - m.z) / rz, R = r * std::sqrt(std::max(0.f, 1 - u * u)) * (1.05f - .25f * u); for (float y = std::floor(m.y - R) + .5f; y <= m.y + R; y += 1) for (float x = std::floor(m.x - R) + .5f; x <= m.x + R; x += 1) if (sqr(x - m.x) + sqr(y - m.y) < R * R && x >= lo.x && x < hi.x && y >= lo.y && y < hi.y) { uint8_t& c = v[(fl(z - lo.z) & 15) << 8 | (fl(y - lo.y) & 15) << 4 | (fl(x - lo.x) & 15)]; if (!c) { c = kLeaf; q.any = true; } } } } }
	return q.any;
}

// Strahl durch die Wuerfel; leere Steine werden uebersprungen. Laub laesst je Meter zwei Drittel durch
Ambient::Trace Ambient::trace(V3 o, V3 d, float reach) const {
	Trace r; const V3 lo{float((gx - BX / 2) * B), float((gy - BX / 2) * B), float((gz - BZ / 2) * B)}, hi = lo + V3{BX * B, BX * B, BZ * B}; if (o.x <= lo.x || o.y <= lo.y || o.z <= lo.z || o.x >= hi.x || o.y >= hi.y || o.z >= hi.z) { r.t = 0; r.p = o; return r; }
	for (int k = 0; k < 3; ++k) { const float D = k == 0 ? d.x : k == 1 ? d.y : d.z, O = k == 0 ? o.x : k == 1 ? o.y : o.z, L = k == 0 ? lo.x : k == 1 ? lo.y : lo.z, H = k == 0 ? hi.x : k == 1 ? hi.y : hi.z; if (std::fabs(D) > 1e-7f) reach = std::min(reach, ((D > 0 ? H : L) - O) / D - .01f); }
	int c[3] = {fl(o.x), fl(o.y), fl(o.z)}; const float D[3] = {d.x, d.y, d.z}, O[3] = {o.x, o.y, o.z}; int s[3]; float tn[3], dt[3]; for (int k = 0; k < 3; ++k) { s[k] = D[k] > 0 ? 1 : -1; dt[k] = std::fabs(D[k]) > 1e-7f ? 1 / std::fabs(D[k]) : 1e9f; tn[k] = std::fabs(D[k]) > 1e-7f ? (D[k] > 0 ? float(c[k] + 1) - O[k] : O[k] - float(c[k])) * dt[k] : 1e9f; }
	int ax = 2; float t = 0; const uint8_t* v = nullptr; int bk[3] = {1 << 28, 0, 0}; bool any = false;
	for (int guard = 0; guard < 700; ++guard) {
		if (c[0] >> 4 != bk[0] || c[1] >> 4 != bk[1] || c[2] >> 4 != bk[2]) { for (int k = 0; k < 3; ++k) bk[k] = c[k] >> 4; const size_t i = size_t(wrap(bk[2], BZ)) * BX * BX + size_t(wrap(bk[1], BX)) * BX + size_t(wrap(bk[0], BX)); const Brick& q = brick[i]; any = q.any && q.x == bk[0] && q.y == bk[1] && q.z == bk[2]; v = &vox[i * 4096]; }
		if (any) { if (const uint8_t m = v[(c[2] & 15) << 8 | (c[1] & 15) << 4 | (c[0] & 15)]) { if (m == kLeaf) { r.clear *= .66f; if (r.clear < .08f) { r.hit = true; r.mat = kLeaf; } } else if (t > 0) { r.hit = true; r.mat = m; } if (r.hit) { r.t = t; r.p = o + d * t; r.n = {}; (ax == 0 ? r.n.x : ax == 1 ? r.n.y : r.n.z) = float(-s[ax]); return r; } } ax = tn[0] < tn[1] ? (tn[0] < tn[2] ? 0 : 2) : tn[1] < tn[2] ? 1 : 2; t = tn[ax]; tn[ax] += dt[ax]; c[ax] += s[ax]; }
		else { // bis zum Rand des Steins springen
			float te = 1e9f; int ea = 0; for (int k = 0; k < 3; ++k) if (dt[k] < 1e8f) { const int n = D[k] > 0 ? 15 - (c[k] & 15) : (c[k] & 15); const float e = tn[k] + float(n) * dt[k]; if (e < te) { te = e; ea = k; } } for (int k = 0; k < 3; ++k) if (dt[k] < 1e8f) { int n = k == ea ? (D[k] > 0 ? 16 - (c[k] & 15) : (c[k] & 15) + 1) : std::max(0, int((te - tn[k]) / dt[k]) + (te >= tn[k] ? 1 : 0)); if (k != ea) n = std::min(n, D[k] > 0 ? 15 - (c[k] & 15) : (c[k] & 15)); c[k] += s[k] * n; tn[k] += dt[k] * float(n); } ax = ea; t = te; }
		if (t > reach) break; }
	r.t = reach; r.p = o + d * reach; return r;
}

V3 Ambient::sky(const Look& k, V3 d) const { if (d.z < 0) return mix(k.s.side, k.s.under, smooth(0, .35f, -d.z)); return mix(k.s.side, k.s.zenith, std::sqrt(std::max(0.f, d.z))); }

float Ambient::sunAt(const Look& k, V3 p, V3 n) { // Sonne an einem Wuerfel, einige Sekunden gemerkt
	if (k.s.sun.x + k.s.sun.y + k.s.sun.z < .02f) return 0; const V3 q = p + n * .6f; const uint32_t key = uint32_t(fl(q.x)) * 73856093u ^ uint32_t(fl(q.y)) * 19349663u ^ uint32_t(fl(q.z)) * 83492791u; Shade& c = shade[key & (shade.size() - 1)]; if (c.key == key && tick - c.when < 260 + (key >> 20 & 127)) return c.v;
	const V3 o{float(fl(q.x)) + .5f, float(fl(q.y)) + .5f, float(fl(q.z)) + .5f}; Trace t = trace(o + k.s.sunDir * .9f, k.s.sunDir, 120); float v = t.hit ? 0 : t.clear; if (v > 0 && k.s.ground) for (float e : {20.f, 60.f, 140.f, 260.f}) { const V3 a = t.p + k.s.sunDir * e; if (std::fabs(a.x) < Terrain::kHalf && std::fabs(a.y) < Terrain::kHalf && k.w.terrain.height(a.x, a.y) > a.z) { v = 0; break; } }
	c = {key, tick, v}; return v;
}
V3 Ambient::lit(const Look& k, V3 p, V3 n, uint8_t mat, const std::vector<int>& close, V3 bounce) {
	V3 e = bounce; if (const float f = dot(n, k.s.sunDir); f > .02f) e += k.s.sun * (f * sunAt(k, p, n));
	for (int i : close) { const AmbientLamp& l = k.lamps[size_t(i)]; const V3 d = l.p - p; const float D = len(d); if (D >= l.r) continue; const float q = D / l.r, w = (1 - q * q) * (1 - q * q) / (1 + l.tight * q * q); if (l.wall && l.wall->beyond(p) > .9f) continue; e += l.c * (w * (.15f + .85f * std::max(0.f, dot(n, d) / std::max(.05f, D)))); }
	return mul(kAlbedo[mat], e);
}
V3 Ambient::radiance(const Look& k, V3 o, V3 d, const std::vector<int>& close) {
	const Trace t = trace(o, d, 110); V3 L; const V3 leaf = t.clear < 1 ? mul(kAlbedo[kLeaf], k.s.zenith * 1.4f + k.s.sun * .35f) * (1 - t.clear) : V3{};
	if (t.hit && t.mat != kLeaf) { const V3 n = t.mat <= kSnow && d.z < .2f && t.p.z > kDeepZ ? norm(V3{t.n.x * .4f, t.n.y * .4f, 1}) : t.n; L = lit(k, t.p, n, t.mat, close, at(t.p + n * 2.f).at(n)); if (bergInnen(o)) L += bergGrund(o) * .6f; }
	else if (!t.hit && bergInnen(o) && !durchsTor(o, d)) L = bergGrund(o); // Ritze zwischen zwei Wuerfeln: dahinter ist Fels, nicht Himmel
	else if (!t.hit) { L = sky(k, d); if (k.s.ground && d.z < .7f) for (float e : {12.f, 30.f, 70.f, 150.f}) { const V3 a = t.p + d * e; if (std::fabs(a.x) > Terrain::kHalf || std::fabs(a.y) > Terrain::kHalf) break; if (k.w.terrain.height(a.x, a.y) > a.z) { L = mix(mul(kAlbedo[kGrass] * .5f + kAlbedo[kRock] * .5f, k.s.sun * (.55f * std::max(.1f, k.s.sunDir.z)) + k.s.zenith), k.s.side, .25f + .001f * e); break; } } }
	return L * t.clear + leaf;
}

void Ambient::place(Node& n) { // im Freien der Zelle messen, nicht im Fels und nicht im Haus: der Ort mit der weitesten Sicht
	const V3 c{(float(n.x) + .5f) * Cell, (float(n.y) + .5f) * Cell, (float(n.z) + .5f) * Cell}; static const V3 off[11] = {{0, 0, 0}, {0, 0, 2.6f}, {0, 0, -2.6f}, {2.6f, 0, 0}, {-2.6f, 0, 0}, {0, 2.6f, 0}, {0, -2.6f, 0}, {2.4f, 2.4f, 1.5f}, {-2.4f, -2.4f, 1.5f}, {2.4f, -2.4f, 1.5f}, {-2.4f, 2.4f, 1.5f}}; float best = -1; n.p = c;
	for (int i = 0; i < 11; ++i) { const V3 p = c + off[i]; const uint8_t v = voxel(fl(p.x), fl(p.y), fl(p.z)); if (v && v != kLeaf) continue; float s = i ? 0 : 9.f; for (const V3& a : kAxis) s += trace(p, a, 24).t; if (s > best) { best = s; n.p = p; } }
	n.state = best < 0 ? 2 : n.state == 2 ? 0 : n.state; n.placed = true;
}
void Ambient::solve(const Look& k, Node& n) {
	if (!n.placed) place(n); if (n.state == 2) { // im Fels: Mittel der gerechneten Nachbarn, damit an der Wand nichts Schwarzes hereinzieht
		Cube s; float m = 0; for (const V3& a : kAxis) { const int x = n.x + int(a.x), y = n.y + int(a.y), z = n.z + int(a.z); const Node& q = node[size_t(wrap(z, NZ)) * NX * NX + size_t(wrap(y, NX)) * NX + size_t(wrap(x, NX))]; if (q.x != x || q.y != y || q.z != z || (q.state != 1 && len2(q.want.c[4]) < 1e-9f)) continue; const float w = q.state == 1 ? 1.f : .2f; for (int i = 0; i < 6; ++i) s.c[i] += q.want.c[i] * w; m += w; } if (m > 0) for (int i = 0; i < 6; ++i) n.want.c[i] = s.c[i] * (1 / m); return; }
	std::vector<int> close; for (size_t i = 0; i < k.lamps.size(); ++i) if (dist(k.lamps[i].p, n.p) < k.lamps[i].r + 26) close.push_back(int(i)); if (close.size() > 20) { std::partial_sort(close.begin(), close.begin() + 20, close.end(), [&](int a, int b) { const AmbientLamp &p = k.lamps[size_t(a)], &q = k.lamps[size_t(b)]; return dist(p.p, n.p) - p.r < dist(q.p, n.p) - q.r; }); close.resize(20); }
	Cube s; float m[6] = {}; const Quat turn = qYaw(float((uint32_t(n.x * 7 + n.y * 13 + n.z * 29) & 63)) * .0981f); for (const V3& d0 : dirs) { const V3 d = rot(turn, d0), L = radiance(k, n.p, d, close); const float w[6] = {d.x, -d.x, d.y, -d.y, d.z, -d.z}; for (int i = 0; i < 6; ++i) if (w[i] > 0) { s.c[i] += L * w[i]; m[i] += w[i]; } } for (int i = 0; i < 6; ++i) n.want.c[i] = s.c[i] * (1 / std::max(.01f, m[i])) + kFloorLight; n.state = 1;
}

// Raum: genaue Strahlen aus der Mitte, einmal; danach nur noch Licht. Die Sonne kommt durch die Scheiben herein
void Ambient::solveRoom(const Look& k, const TriBins& bins, size_t r) {
	const Prism& R = k.rooms.room[r]; std::vector<Surfel>& S = surf[r]; const bool moved = len2(roomWas[r].p - R.p) > 1e-6f || std::fabs(roomWas[r].side[0] - R.side[0]) > .01f; if (S.empty() || moved) {
		S.clear(); roomWas[r] = R; const V3 c = R.mid(), o{c.x, c.y, R.p.z + R.lo + 1.5f}; near.build(bins, &k.w.terrain, o, 15); std::vector<V3> from{o}; for (int i = 0; i < 4; ++i) { const V3 d = yawDir(R.yaw + .7f + float(i) * kPi * .5f); const RayHit h = near.cast(o, d, 3); if (h.t > .8f) from.push_back(o + d * (h.t * .7f)); }
		for (size_t i = 0; i < dirs.size() * 2; ++i) { const V3 a = from[i % from.size()], d = rot(qYaw(float(i) * .37f), dirs[i % dirs.size()]); Surfel s; s.d = d; V3 p = a; float t = 0; for (int n = 0; n < 4; ++n) { const RayHit h = near.cast(p, d, 14); t += h.t; s.p = h.p; s.n = h.n; if (!h.hit) { s.leaves = true; break; } if (h.mat != uint8_t(Mat::Glass)) { Tri q; q.mat = h.mat; q.a = h.p; s.mat = voxOf(q); s.leaves = R.beyond(h.p) > .45f; break; } p = h.p + d * .06f; } s.far = t; S.push_back(s); }
		float ao = 0; int n = 0; for (const Surfel& s : S) if (!s.leaves) { ao += smooth(0, 3.2f, s.far); ++n; } room[r].ao = clampf(n ? .55f * (.35f + .5f * ao / float(n)) : .4f, .2f, .6f); }
	std::vector<int> close; for (size_t i = 0; i < k.lamps.size(); ++i) if (dist(k.lamps[i].p, R.p) < k.lamps[i].r + 9 && R.beyond(k.lamps[i].p) < .2f) close.push_back(int(i)); const std::vector<int> none; Cube s; float m[6] = {}; RoomGlow& G = room[r];
	for (const Surfel& q : S) { V3 L; if (q.leaves) L = radiance(k, q.p + q.d * .4f, q.d, none) * 1.8f; // Fenster duerfen etwas mehr geben, als sie muessten
		else { V3 e = G.want.at(q.n); if (const float f = dot(q.n, k.s.sunDir); f > .02f && k.s.sun.x + k.s.sun.z > .05f) for (int g : k.rooms.glass[r]) { const Pane& P = k.rooms.pane[size_t(g)]; const float v = dot(k.s.sunDir, P.out); if (v < .05f) continue; const float t = dot(P.mid - q.p, P.out) / v; if (t < 0 || t > 20) continue; const V3 h = q.p + k.s.sunDir * t - P.mid; if (std::fabs(h.z) > P.hh || std::fabs(dot(h, V3{-P.out.y, P.out.x, 0})) > P.hw) continue; e += k.s.sun * (f * .8f * sunAt(k, P.mid + P.out * 1.2f, P.out)); break; }
			L = lit({k.w, {}, k.lamps, k.rooms}, q.p, q.n, q.mat, close, e); }
		const float w[6] = {q.d.x, -q.d.x, q.d.y, -q.d.y, q.d.z, -q.d.z}; for (int i = 0; i < 6; ++i) if (w[i] > 0) { s.c[i] += L * w[i]; m[i] += w[i]; } }
	const float dusk = sat(1 - (k.s.zenith.x + k.s.zenith.y + k.s.zenith.z) * 1.1f); const V3 cool = k.rooms.glass[r].empty() ? V3{} : k.s.zenith * (.40f * dusk); // nachts ein kuehler Rest vom Himmel: neben der Lampe wird es blau statt braun
	for (int i = 0; i < 6; ++i) { V3 c = s.c[i] * (1 / std::max(.01f, m[i])); const float Y = c.x * .25f + c.y * .6f + c.z * .15f; c = mix(c, V3{Y, Y, Y}, .20f) * mix(1.f, .72f, dusk); G.want.c[i] = c + cool + kFloorLight; } if (!G.ready) { for (int again = 0; again < 2; ++again) { G.ready = true; solveRoom(k, bins, r); } G.now = G.want; }
}

void Ambient::write(int z0, int z1) {
	for (int z = z0; z < z1; ++z) for (int i = 0; i < NX * NX; ++i) { const Node& n = node[size_t(z * NX * NX + i)]; const float up = lift(n.now); for (int c = 0; c < 6; ++c) { const uint32_t v = rgb9e5(n.now.c[c] * up); tex[size_t((c * (NZ + 1) + z) * NX * NX + i)] = v; if (!z) tex[size_t((c * (NZ + 1) + NZ) * NX * NX + i)] = v; } } ++rev;
}
float Ambient::lift(const Cube& c) const { auto Y = [](const Cube& q) { V3 s; for (const V3& a : q.c) s += a; return s.x * .25f + s.y * .6f + s.z * .15f; }; return clampf(std::pow(Y(open) / std::max(1e-5f, Y(c)), .28f), 1.f, 1.9f); }
float Ambient::settled() const { size_t n = 0; for (const Node& q : node) n += q.state != 0; return node.empty() ? 0.f : float(n) / float(node.size()); }
Cube Ambient::at(V3 p) const {
	const float x = p.x / Cell - .5f, y = p.y / Cell - .5f, z = p.z / Cell - .5f; const int ix = fl(x), iy = fl(y), iz = fl(z); Cube r; if (node.empty()) return open; for (int k = 0; k < 8; ++k) { const int a = ix + (k & 1), b = iy + (k >> 1 & 1), c = iz + (k >> 2); const float w = (k & 1 ? x - float(ix) : 1 - x + float(ix)) * (k & 2 ? y - float(iy) : 1 - y + float(iy)) * (k & 4 ? z - float(iz) : 1 - z + float(iz)); const Node& n = node[size_t(wrap(c, NZ)) * NX * NX + size_t(wrap(b, NX)) * NX + size_t(wrap(a, NX))]; const Cube& q = n.x == a && n.y == b && n.z == c && n.state ? n.now : open; for (int i = 0; i < 6; ++i) r.c[i] += q.c[i] * w; } return r;
}

void Ambient::build(const World& w, const TriBins& bins, const Rooms& rooms, V3 eye, const AmbientSky& s, const std::vector<AmbientLamp>& lamps, float dt, bool cut) {
	++tick; if (dirs.empty()) { for (int i = 0; i < Rays; ++i) { const float z = 1 - (2 * float(i) + 1) / Rays, r = std::sqrt(1 - z * z), a = 2.399963f * float(i); dirs.push_back({std::cos(a) * r, std::sin(a) * r, z}); } brick.assign(BN, {}); vox.assign(size_t(BN) * 4096, 0); node.assign(NX * NX * NZ, {}); shade.assign(16384, {}); tex.assign(size_t(NX * NX * Layers), 0); }
	const Look k{w, s, lamps, rooms}; { Cube o; float m[6] = {}; for (const V3& d : dirs) { const V3 L = sky(k, d); const float v[6] = {d.x, -d.x, d.y, -d.y, d.z, -d.z}; for (int i = 0; i < 6; ++i) if (v[i] > 0) { o.c[i] += L * v[i]; m[i] += v[i]; } } for (int i = 0; i < 6; ++i) open.c[i] = o.c[i] * (1 / m[i]) + kFloorLight; if (const float b = bergAnteil(eye); b > 0) for (V3& c : open.c) c = mix(c, bergGrund(eye), b); /* was hinter den Zellen liegt, ist im Berg dunkel */ }
	const bool changed = trisWas != w.col.count(); if (changed || instWas != w.inst.size()) { if (instWas != w.inst.size() || treeFirst.empty()) trees(w); for (Brick& q : brick) q.x = 1 << 28; for (Node& n : node) n.placed = false; trisWas = w.col.count(); instWas = w.inst.size(); }
	gx = fl(eye.x / B + .5f); gy = fl(eye.y / B + .5f); gz = fl(eye.z / B + .5f); const int cx = fl(eye.x / Cell + .5f), cy = fl(eye.y / Cell + .5f), cz = fl(eye.z / Cell + .5f); centre = {float(cx) * Cell, float(cy) * Cell, float(cz) * Cell};
	// Steine: naechste zuerst
	builtBricks = doneCells = 0; const int mostB = cut ? BN : 2; for (int pass = 0; pass < (cut ? 1 : mostB); ++pass) { int best = -1; float bd = 1e9f; for (int z = -BZ / 2; z < BZ / 2; ++z) for (int y = -BX / 2; y < BX / 2; ++y) for (int x = -BX / 2; x < BX / 2; ++x) { const int X = gx + x, Y = gy + y, Z = gz + z; Brick& q = brick[size_t(wrap(Z, BZ)) * BX * BX + size_t(wrap(Y, BX)) * BX + size_t(wrap(X, BX))]; if (q.x == X && q.y == Y && q.z == Z) continue; if (cut) { q.x = X; q.y = Y; q.z = Z; fill(w, bins, q); ++builtBricks; continue; } const float d = sqr(float(x) + .5f) + sqr(float(y) + .5f) + 2 * sqr(float(z) + .5f); if (d < bd) { bd = d; best = int(&q - brick.data()); q.any = false; } } if (best < 0) break; for (int z = -BZ / 2; z < BZ / 2; ++z) if (wrap(gz + z, BZ) == best / (BX * BX)) brick[size_t(best)].z = gz + z; for (int y = -BX / 2; y < BX / 2; ++y) { if (wrap(gy + y, BX) == best / BX % BX) brick[size_t(best)].y = gy + y; if (wrap(gx + y, BX) == best % BX) brick[size_t(best)].x = gx + y; } fill(w, bins, brick[size_t(best)]); ++builtBricks; }
	// Zellen: neue zuerst (naechste vorn), dann reihum
	auto cellAt = [&](int x, int y, int z) -> Node& { return node[size_t(wrap(z, NZ)) * NX * NX + size_t(wrap(y, NX)) * NX + size_t(wrap(x, NX))]; }; std::vector<std::pair<float, int>> fresh; for (int z = -NZ / 2; z < NZ / 2; ++z) for (int y = -NX / 2; y < NX / 2; ++y) for (int x = -NX / 2; x < NX / 2; ++x) { Node& n = cellAt(cx + x, cy + y, cz + z); if (n.x != cx + x || n.y != cy + y || n.z != cz + z) { n = {}; n.x = cx + x; n.y = cy + y; n.z = cz + z; n.want = n.now = open; if (bergInnen(V3{float(n.x) + .5f, float(n.y) + .5f, float(n.z) + .5f} * Cell)) for (V3& c : n.want.c) c = kBergDunkel; n.now = n.want; } if (!n.state) fresh.push_back({sqr(float(x) + .5f) + sqr(float(y) + .5f) + 3 * sqr(float(z) + .5f), int(&n - node.data())}); }
	const int budget = cut ? int(node.size()) : 10; std::sort(fresh.begin(), fresh.end()); for (size_t i = 0; i < fresh.size() && doneCells < budget; ++i) { Node& n = node[size_t(fresh[i].second)]; solve(k, n); n.now = n.want; ++doneCells; }
	if (cut) for (int again = 0; again < 1; ++again) for (Node& n : node) { solve(k, n); n.now = n.want; } else while (doneCells < budget) { solve(k, node[size_t(next)]); next = (next + 677) % int(node.size()); ++doneCells; } // 677 ist teilerfremd zu 2048: Nachbarn kommen nicht nacheinander dran
	const float a = 1 - std::exp(-dt * 2.2f); for (Node& n : node) for (int i = 0; i < 6; ++i) n.now.c[i] += (n.want.c[i] - n.now.c[i]) * a;
	if (cut) write(0, NZ); else { write(slab, slab + 2); slab = (slab + 2) % NZ; }
	// Raeume: in jedem Bild einer, der am laengsten gewartet hat und nah genug ist
	room.resize(rooms.room.size()); surf.resize(room.size()); roomAge.resize(room.size(), 1e6f); roomWas.resize(room.size()); if (changed) for (auto& q : surf) q.clear(); int pick = -1; float old = 0; for (size_t r = 0; r < room.size(); ++r) { const float d = dist(rooms.room[r].p, eye); roomAge[r] += dt; if (d > 90) continue; if (cut && d < 60) { solveRoom(k, bins, r); roomAge[r] = 0; room[r].now = room[r].want; continue; } const float v = roomAge[r] / (8 + d); if (v > old && roomAge[r] > .1f) { old = v; pick = int(r); } for (int i = 0; i < 6; ++i) room[r].now.c[i] += (room[r].want.c[i] - room[r].now.c[i]) * (1 - std::exp(-dt * 3.f)); } if (pick >= 0) { solveRoom(k, bins, size_t(pick)); roomAge[size_t(pick)] = 0; }
}
} // namespace aether
