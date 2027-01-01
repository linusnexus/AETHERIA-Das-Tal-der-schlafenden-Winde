#include "Aether/Occlude.h"
#include "Aether/Layout.h"
#include "Aether/Outland.h"
#include "Aether/Berg.h"
#include "Aether/World.h"
#include <cstring>
#include <type_traits>

namespace aether {
using namespace layout;
namespace {
constexpr float kSize[3] = {8, 16, 32}, kMargin = .35f; // so weit bleibt das grobe Gelaende unter dem wirklichen: gezeichnet wird es fern vereinfacht
inline bool opaque(Mat m) { switch (m) { case Mat::Rock: case Mat::Planks: case Mat::Timber: case Mat::Plaster: case Mat::Stone: case Mat::Shingle: case Mat::Floor: case Mat::Log: case Mat::Marble: case Mat::Brass: case Mat::Iron: return true; default: return false; } }
constexpr float kB = 5, kBx = kVolX0, kBy = kVolY0, kBz = 20; // Bloecke der Felswand
}

void Occlude::ground(const Terrain& t) {
	for (int l = 0; l < Levels; ++l) { const float s = kSize[l]; const int n = int(2 * Terrain::kHalf / s), r = int(s / Terrain::kCell + .999f); low[l].assign(size_t((n + 1) * (n + 1)), 0);
		for (int y = 0; y <= n; ++y) for (int x = 0; x <= n; ++x) { const float X = -Terrain::kHalf + float(x) * s, Y = -Terrain::kHalf + float(y) * s; const int cx = int((X + Terrain::kHalf) / Terrain::kCell + .01f), cy = int((Y + Terrain::kHalf) / Terrain::kCell + .01f); float h = 1e9f; for (int j = std::max(0, cy - r); j <= std::min(Terrain::N, cy + r); ++j) for (int i = std::max(0, cx - r); i <= std::min(Terrain::N, cx + r); ++i) h = std::min(h, t.at(i, j)); low[l][size_t(y * (n + 1) + x)] = h - kMargin; } }
}

float landNode(int i, int j); // Outer.cpp: Ecke des 2.5-m-Netzes, gemerkt
// Land um das Tal. Jedes Feld zu 20 m merkt sich seine tiefste Ecke des 2.5-m-Netzes, jede Ecke der Zeichnung nimmt das tiefste der Felder ringsum: so liegt auch eine grob gezeichnete Kachel nie darunter
void Occlude::land(V3 auge, int most) {
	constexpr float s = 20; constexpr int je = int(s / kLandCell); if (feld.empty()) { feld.assign(size_t(LN * LN), -4000.f); for (auto& l : lowL) l.clear(); lowL[0].assign(size_t((LN + 1) * (LN + 1)), -4000.f); lowL[1].assign(size_t((LN / 2 + 1) * (LN / 2 + 1)), -4000.f); folge.resize(feld.size()); for (size_t i = 0; i < folge.size(); ++i) folge[i] = uint32_t(i); landN = 0; landAuge = auge + V3{1e6f, 0, 0}; }
	if (landDa() || most <= 0) return; const auto weg = [&](uint32_t k) { return sqr(-kLandHalf + (float(k % LN) + .5f) * s - auge.x) + sqr(-kLandHalf + (float(k / LN) + .5f) * s - auge.y); };
	if (distXY(auge, landAuge) > 160) { landAuge = auge; std::sort(folge.begin() + landN, folge.end(), [&](uint32_t a, uint32_t b) { return weg(a) < weg(b); }); }
	for (; most > 0 && landN < LN * LN; --most, ++landN) { const int x = int(folge[size_t(landN)]) % LN, y = int(folge[size_t(landN)]) / LN; float h = 1e9f; for (int j = 0; j <= je; ++j) for (int i = 0; i <= je; ++i) h = bergLoch(x * je + i, y * je + j) ? -4000.f : std::min(h, landNode(x * je + i, y * je + j)); /* das Tor im Berg steht offen */ feld[size_t(y * LN + x)] = h - kMargin;
		for (int l = 0; l < 2; ++l) { const int m = 1 << l, n = LN / m; for (int b = y / m; b <= y / m + 1; ++b) for (int a = x / m; a <= x / m + 1; ++a) { float t = 1e9f; for (int q = std::max(0, (b - 1) * m); q < std::min(LN, (b + 1) * m); ++q) for (int p = std::max(0, (a - 1) * m); p < std::min(LN, (a + 1) * m); ++p) t = std::min(t, feld[size_t(q * LN + p)]); lowL[l][size_t(b * (n + 1) + a)] = t; } } }
}

bool Occlude::sync(const World& w, const Geo* built) {
	const size_t b = built ? built->triangles() : 0; if (geoN == w.geos.size() && builtN == b && tris == w.col.count()) return false; const bool all = geoN != w.geos.size() || low[0].empty(); geoN = w.geos.size(); builtN = b; tris = w.col.count();
	if (all) { ground(w.terrain); block.assign(size_t(Blocks), 2); next = 0; rock.clear(); } face.clear();
	const auto frei = [](const auto& p) { if constexpr (std::is_same_v<std::decay_t<decltype(p)>, Ecke28>) return p.c[3] == 255; else return p.c.a >= .999f; }; const auto wohin = [](const auto& p) { if constexpr (std::is_same_v<std::decay_t<decltype(p)>, Ecke28>) return V3{float(p.n[0]), float(p.n[1]), float(p.n[2])}; else return p.n; };
	auto netz = [&](const auto& v, const std::vector<uint32_t>& I, uint32_t nr) { for (size_t i = 0; i + 2 < I.size(); i += 3) { const auto &p = v[I[i]], &q = v[I[i + 1]], &r = v[I[i + 2]]; if (!frei(p) || !frei(q) || !frei(r)) continue; V3 n = cross(q.p - p.p, r.p - p.p); const float A = len(n) * .5f; if (A < 2.f) continue; n = n * (.5f / A); if (dot(n, wohin(p)) < 0) n = -n; face.push_back({p.p, q.p, r.p, n, A, nr}); } };
	auto take = [&](const Geo& g, uint32_t nr) { for (size_t m = 0; m < size_t(Mat::Count); ++m) { if (!opaque(Mat(m))) continue; if (const auto* d = w.gepackt(nr, m)) netz(*d, g.m[m].i, nr); else netz(g.m[m].v, g.m[m].i, nr); } };
	for (size_t k = 0; k < w.geos.size(); ++k) if (w.geos[k].id.compare(0, 9, "gelaende.") != 0) take(w.geos[k], uint32_t(k)); if (built) take(*built, ~0u); bins(); return true;
}

void Occlude::bins() { // Felder zu 24 m, darin die groessten Flaechen zuerst
	std::vector<std::pair<uint64_t, uint32_t>> key; std::vector<Face> all = face; all.insert(all.end(), rock.begin(), rock.end()); key.reserve(all.size()); auto cell = [](float v) { return uint64_t(int(std::floor(v / 24)) + 4096); };
	for (uint32_t i = 0; i < all.size(); ++i) { const V3 m = (all[i].a + all[i].b + all[i].c) * (1 / 3.f); key.push_back({cell(m.x) << 32 | cell(m.y) << 16 | cell(m.z), i}); } std::sort(key.begin(), key.end(), [&](const auto& a, const auto& b) { return a.first != b.first ? a.first < b.first : all[a.second].area > all[b.second].area; });
	tri.clear(); bin.clear(); for (size_t i = 0; i < key.size(); ++i) { const Face& f = all[key[i].second]; if (!i || key[i].first != key[i - 1].first) { Bin q; q.lo = {1e9f, 1e9f, 1e9f}; q.hi = -q.lo; q.first = uint32_t(i); q.most = f.area; bin.push_back(q); } Bin& q = bin.back(); ++q.n; for (V3 p : {f.a, f.b, f.c}) { q.lo = {std::min(q.lo.x, p.x), std::min(q.lo.y, p.y), std::min(q.lo.z, p.z)}; q.hi = {std::max(q.hi.x, p.x), std::max(q.hi.y, p.y), std::max(q.hi.z, p.z)}; } tri.push_back(f); }
}

void Occlude::work(const Terrain& t, int most) {
	if (next >= Blocks || block.empty()) return; for (; most > 0 && next < Blocks; --most, ++next) { const int x = next % BX, y = next / BX % BY, z = next / (BX * BY); bool full = true; for (int k = 0; k <= 5 && full; ++k) for (int j = 0; j <= 5 && full; ++j) for (int i = 0; i <= 5; ++i) if (t.density({kBx + (float(x) + float(i) * .2f) * kB, kBy + (float(y) + float(j) * .2f) * kB, kBz + (float(z) + float(k) * .2f) * kB}) > -.15f) { full = false; break; } block[size_t(next)] = full; }
	if (next >= Blocks) { rocks(); bins(); }
}
void Occlude::rocks() { // Aussenseiten der vollen Bloecke, in Streifen zusammengefasst
	rock.clear(); const int n[3] = {BX, BY, BZ}; const float o[3] = {kBx, kBy, kBz}; auto full = [&](const int* c) { for (int k = 0; k < 3; ++k) if (c[k] < 0 || c[k] >= n[k]) return false; return block[size_t((c[2] * BY + c[1]) * BX + c[0])] == 1; };
	for (int a = 0; a < 3; ++a) for (int sg = 0; sg < 2; ++sg) { const int u = (a + 1) % 3, v = (a + 2) % 3; for (int l = 0; l < n[a]; ++l) { std::vector<uint8_t> need(size_t(n[u] * n[v])); int c[3]; c[a] = l; for (c[v] = 0; c[v] < n[v]; ++c[v]) for (c[u] = 0; c[u] < n[u]; ++c[u]) { int d[3] = {c[0], c[1], c[2]}; d[a] += sg ? 1 : -1; need[size_t(c[v] * n[u] + c[u])] = full(c) && !full(d); }
			for (int j = 0; j < n[v]; ++j) for (int i = 0; i < n[u]; ++i) { if (!need[size_t(j * n[u] + i)]) continue; int i1 = i; while (i1 < n[u] && need[size_t(j * n[u] + i1)]) ++i1; int j1 = j + 1; for (; j1 < n[v]; ++j1) { bool ok = true; for (int k = i; k < i1; ++k) ok &= need[size_t(j1 * n[u] + k)] != 0; if (!ok) break; } for (int q = j; q < j1; ++q) for (int k = i; k < i1; ++k) need[size_t(q * n[u] + k)] = 0;
					auto corner = [&](int p, int q) { float r[3]; r[a] = o[a] + float(l + sg) * kB; r[u] = o[u] + float(p) * kB; r[v] = o[v] + float(q) * kB; return V3{r[0], r[1], r[2]}; }; float m[3] = {0, 0, 0}; m[a] = sg ? 1.f : -1.f; const V3 N{m[0], m[1], m[2]}; const float A = float((i1 - i) * (j1 - j)) * kB * kB * .5f; rock.push_back({corner(i, j), corner(i1, j), corner(i1, j1), N, A}); rock.push_back({corner(i, j), corner(i1, j1), corner(i, j1), N, A}); } } }
}

// ------------------------------------------------------------------ Zeichnen. Gespeichert wird 1/Tiefe, sie ist im Bild linear
void Occlude::fill(P a, P b, P c) { // Bildpunkte, w = 1/Tiefe in z
	if (a.y > b.y) std::swap(a, b); if (b.y > c.y) std::swap(b, c); if (a.y > b.y) std::swap(a, b); const int y0 = std::max(0, int(std::ceil(a.y - .5f))), y1 = std::min(H - 1, int(std::ceil(c.y - .5f)) - 1); if (y0 > y1) return;
	const float det = (b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y); if (std::fabs(det) < 1e-6f) return; const float gx = ((b.z - a.z) * (c.y - a.y) - (c.z - a.z) * (b.y - a.y)) / det, gy = ((c.z - a.z) * (b.x - a.x) - (b.z - a.z) * (c.x - a.x)) / det;
	const float ac = (c.x - a.x) / (c.y - a.y), ab = b.y > a.y ? (b.x - a.x) / (b.y - a.y) : 0, bc = c.y > b.y ? (c.x - b.x) / (c.y - b.y) : 0; ++drawn;
	for (int y = y0; y <= y1; ++y) { const float Y = float(y) + .5f, xa = a.x + (Y - a.y) * ac, xb = Y < b.y ? a.x + (Y - a.y) * ab : b.x + (Y - b.y) * bc; const int x0 = std::max(0, int(std::ceil(std::min(xa, xb) - .5f))), x1 = std::min(W, int(std::ceil(std::max(xa, xb) - .5f))); if (x0 >= x1) continue; float w = a.z + (float(x0) + .5f - a.x) * gx + (Y - a.y) * gy; float* d = &inv[size_t(y * W)]; for (int x = x0; x < x1; ++x, w += gx) if (w > d[x]) d[x] = w; }
}
void Occlude::draw(P a, P b, P c) { // Blickraum; schneidet an der nahen Ebene
	if ((a.x > a.z && b.x > b.z && c.x > c.z) || (a.x < -a.z && b.x < -b.z && c.x < -c.z) || (a.y > a.z && b.y > b.z && c.y > c.z) || (a.y < -a.z && b.y < -b.z && c.y < -c.z)) return; auto S = [](P p) { const float w = 1 / p.z; return P{std::clamp((p.x * w * .5f + .5f) * W, -1e5f, 1e5f), std::clamp((p.y * w * .5f + .5f) * H, -1e5f, 1e5f), w}; };
	const int in = (a.z > Near) + (b.z > Near) + (c.z > Near); if (!in) return; if (in == 3) { fill(S(a), S(b), S(c)); return; } P q[3] = {a, b, c}, o[4]; int n = 0; for (int k = 0; k < 3; ++k) { const P &p = q[k], &r = q[(k + 1) % 3]; if (p.z > Near) o[n++] = p; if ((p.z > Near) != (r.z > Near)) { const float t = (Near - p.z) / (r.z - p.z); o[n++] = {p.x + (r.x - p.x) * t, p.y + (r.y - p.y) * t, Near}; } }
	for (int k = 2; k < n; ++k) fill(S(o[0]), S(o[k - 1]), S(o[k]));
}

void Occlude::weites() { // das Land ausserhalb von +-320 m, nah zu 20, fern zu 40 m
	if (feld.empty() || eye.z < -100) return; static constexpr float von[2] = {-1, 380}, bis[2] = {420, 3000};
	for (int l = 0; l < 2; ++l) { const float s = l ? 40.f : 20.f; const int n = LN >> l; const auto lim = [&](float v) { return int(std::clamp((v + kLandHalf) / s, 0.f, float(n))); }; const int x0 = lim(eye.x - bis[l]), x1 = std::min(n, lim(eye.x + bis[l]) + 1), y0 = lim(eye.y - bis[l]), y1 = std::min(n, lim(eye.y + bis[l]) + 1); if (x0 >= x1 || y0 >= y1) continue;
		const int w = x1 - x0 + 1; pts.resize(size_t(w * (y1 - y0 + 1))); for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) pts[size_t((y - y0) * w + x - x0)] = at({-kLandHalf + float(x) * s, -kLandHalf + float(y) * s, lowL[l][size_t(y * (n + 1) + x)]});
		for (int y = y0; y < y1; ++y) for (int x = x0; x < x1; ++x) { const float X = -kLandHalf + (float(x) + .5f) * s, Y = -kLandHalf + (float(y) + .5f) * s, d = std::max(std::fabs(X - eye.x), std::fabs(Y - eye.y)); if (d < von[l] || d > bis[l] || std::max(std::fabs(X), std::fabs(Y)) < Terrain::kHalf) continue;
			const float* h = &lowL[l][size_t(y * (n + 1) + x)]; const float a = h[0], b = h[1], c = h[n + 2], e = h[n + 1]; if (std::max({a, b, c, e}) < -1000) continue; const P *p = &pts[size_t((y - y0) * w + x - x0)], &A = p[0], &B = p[1], &C = p[w + 1], &D = p[w]; if (A.z < Near && B.z < Near && C.z < Near && D.z < Near) continue; const float ex = eye.x - (X - .5f * s), ey = eye.y - (Y - .5f * s), ez = eye.z - a;
			if (ez * s > (b - a) * ex + (c - b) * ey) draw(A, B, C); if (ez * s > (c - e) * ex + (e - a) * ey) draw(A, C, D); } }
}

void Occlude::build(const ClusterView& v) {
	inv.assign(size_t(W * H), 0.f); drawn = 0; eye = v.eye; fw = v.fw(); rt = v.rt() * (1 / v.tx()); up = v.up() * (1 / v.ty()); const float px = 4 * v.tx() * v.ty() / float(W * H); // Raumwinkel eines Bildpunkts
	// Gelaende: nah fein, fern grob, an der Naht eine Zelle Ueberlappung; nur von oben
	static constexpr float kFrom[3] = {-1, 88, 200}, kTo[3] = {104, 232, 2000}; auto lim = [](float x, int n) { return int(std::clamp(x, 0.f, float(n))); }; if (!low[0].empty()) for (int l = 0; l < Levels; ++l) { const float s = kSize[l]; const int n = int(2 * Terrain::kHalf / s), x0 = lim((eye.x - kTo[l] + Terrain::kHalf) / s, n), x1 = lim((eye.x + kTo[l] + Terrain::kHalf) / s + 1, n), y0 = lim((eye.y - kTo[l] + Terrain::kHalf) / s, n), y1 = lim((eye.y + kTo[l] + Terrain::kHalf) / s + 1, n); if (x0 >= x1 || y0 >= y1) continue;
			const int w = x1 - x0 + 1; pts.resize(size_t(w * (y1 - y0 + 1))); for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) pts[size_t((y - y0) * w + x - x0)] = at({-Terrain::kHalf + float(x) * s, -Terrain::kHalf + float(y) * s, low[l][size_t(y * (n + 1) + x)]});
			for (int y = y0; y < y1; ++y) for (int x = x0; x < x1; ++x) { const float X = -Terrain::kHalf + (float(x) + .5f) * s, Y = -Terrain::kHalf + (float(y) + .5f) * s, d = std::max(std::fabs(X - eye.x), std::fabs(Y - eye.y)); if (d < kFrom[l] || d > kTo[l] || (X > kVolX0 - .5f * s - 1 && X < kVolX1 + .5f * s + 1 && Y > kVolY0 - .5f * s - 1 && Y < kVolY1 + .5f * s + 1)) continue;
				const P *p = &pts[size_t((y - y0) * w + x - x0)], &A = p[0], &B = p[1], &C = p[w + 1], &D = p[w]; if (A.z < Near && B.z < Near && C.z < Near && D.z < Near) continue; const float* h = &low[l][size_t(y * (n + 1) + x)]; const float a = h[0], b = h[1], c = h[n + 2], e = h[n + 1], ex = eye.x - (X - .5f * s), ey = eye.y - (Y - .5f * s), ez = eye.z - a; // Auge ueber der Ebene des Dreiecks?
				if (ez * s > (b - a) * ex + (c - b) * ey) draw(A, B, C); if (ez * s > (c - e) * ex + (e - a) * ey) draw(A, C, D); } }
	weites();
	// Grosse Flaechen: was im Bild am meisten deckt
	pick.clear(); const float need = 14 * px; for (const Bin& q : bin) { const V3 m{std::clamp(eye.x, q.lo.x, q.hi.x), std::clamp(eye.y, q.lo.y, q.hi.y), std::clamp(eye.z, q.lo.z, q.hi.z)}; const float d2 = std::max(1.f, len2(m - eye)); if (q.most < need * d2) continue; const V3 c = (q.lo + q.hi) * .5f - eye, h = (q.hi - q.lo) * .5f; if (dot(c, fw) + std::fabs(fw.x) * h.x + std::fabs(fw.y) * h.y + std::fabs(fw.z) * h.z < Near) continue;
		for (uint32_t i = q.first; i < q.first + q.n; ++i) { const Face& f = tri[i]; if (f.area < need * d2) break; if (f.geo < off.size() && off[f.geo]) continue; const V3 e = eye - f.a; const float up1 = dot(e, f.n); if (up1 <= .02f) continue; const V3 g = eye - (f.a + f.b + f.c) * (1 / 3.f); const float D2 = std::max(.5f, std::min({len2(g), len2(e), len2(eye - f.b), len2(eye - f.c)})), score = f.area * up1 / (D2 * std::sqrt(D2)); if (score > need) pick.push_back({score, i}); } }
	constexpr size_t kMost = 1100; if (pick.size() > kMost) { std::nth_element(pick.begin(), pick.begin() + kMost, pick.end(), [](const auto& a, const auto& b) { return a.first > b.first; }); pick.resize(kMost); } for (const auto& p : pick) { const Face& f = tri[p.second]; draw(at(f.a), at(f.b), at(f.c)); }
	for (int y = 0; y < TH; ++y) for (int x = 0; x < TW; ++x) { float m = 1e9f; for (int j = 0; j < 8; ++j) { const float* d = &inv[size_t((y * 8 + j) * W + x * 8)]; for (int i = 0; i < 8; ++i) m = std::min(m, d[i]); } tile[y * TW + x] = m; }
}

bool Occlude::seen(V3 lo, V3 hi) const {
	if (inv.empty()) return true; const V3 c = (lo + hi) * .5f - eye, h = (hi - lo) * .5f; const float zc = dot(c, fw), zh = std::fabs(fw.x) * h.x + std::fabs(fw.y) * h.y + std::fabs(fw.z) * h.z, z0 = zc - zh; if (zc + zh < 0) return false; float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
	if (z0 < Near) { const float xc = dot(c, rt), xh = std::fabs(rt.x) * h.x + std::fabs(rt.y) * h.y + std::fabs(rt.z) * h.z, yc = dot(c, up), yh = std::fabs(up.x) * h.x + std::fabs(up.y) * h.y + std::fabs(up.z) * h.z, z1 = zc + zh; return xc - xh <= z1 && xc + xh >= -z1 && yc - yh <= z1 && yc + yh >= -z1; } // reicht bis ans Auge
	for (int k = 0; k < 8; ++k) { const P p = at({k & 1 ? hi.x : lo.x, k & 2 ? hi.y : lo.y, k & 4 ? hi.z : lo.z}); const float w = 1 / p.z, x = p.x * w, y = p.y * w; x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); } if (x1 < -1 || x0 > 1 || y1 < -1 || y0 > 1) return false;
	const int a = std::max(0, int((x0 * .5f + .5f) * W - 1.f)), b = std::min(W - 1, int((x1 * .5f + .5f) * W + 1.f)), e = std::max(0, int((y0 * .5f + .5f) * H - 1.f)), f = std::min(H - 1, int((y1 * .5f + .5f) * H + 1.f)); const float w = 1.004f / z0; // ein Punkt Rand: dort endet der verdeckende Koerper vielleicht frueher
	for (int ty = e >> 3; ty <= f >> 3; ++ty) for (int tx = a >> 3; tx <= b >> 3; ++tx) { if (tile[ty * TW + tx] > w) continue; const int xa = std::max(a, tx * 8), xb = std::min(b, tx * 8 + 7), ya = std::max(e, ty * 8), yb = std::min(f, ty * 8 + 7); for (int y = ya; y <= yb; ++y) { const float* d = &inv[size_t(y * W)]; for (int x = xa; x <= xb; ++x) if (d[x] <= w) return true; } } return false;
}
int Occlude::seen(const float* q, int n, uint8_t* out) const { int s = 0; for (int i = 0; i < n; ++i, q += 6) s += out[i] = seen({q[0], q[1], q[2]}, {q[3], q[4], q[5]}); return s; }
} // namespace aether
