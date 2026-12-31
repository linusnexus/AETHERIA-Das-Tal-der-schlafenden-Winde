// Stoffbahnen: Raster zuschneiden, Raender umschlagen, Saum, Futter, dazu Schnuere und Baender
#include "Build.h"
#include <unordered_map>

namespace aether {
// ------------------------------------------------------------------ Falten
namespace fold {
float ridge(float x, float crisp) { const float c = .5f + .5f * std::cos(x * kTau); return std::pow(c, mix(.75f, .30f, sat(crisp))) * 2 - 1; }
float pleat(float u, int n, uint32_t seed, float crisp) { // geht rundum auf
	Rng r(seed * 31u + 7u); const float a = r.f() * kTau, b = r.f() * kTau, c = r.f() * kTau, w = mix(.42f, .06f, sat(crisp)); const float x = u * float(n) + w * std::sin(u * kTau * 2 + a) + w * .8f * std::sin(u * kTau * 3 + b); const float h = .78f + .22f * std::sin(u * kTau * 5 + c); return ridge(x, crisp) * h;
}
float crushWave(float u, float y, float len, uint32_t seed, float wave) { // y = 0 in der Mitte der Stauchung
	const float e = 1 - sqr(y / std::max(1e-4f, len)); if (e <= 0) return 0; Rng r(seed * 97u + 13u); const float a = r.f() * kTau, b = r.f() * kTau; const float x = y / wave + .62f * std::sin(u * kTau + a) + .28f * std::sin(u * kTau * 2 + b); return ridge(x, 0) * e * (.7f + .3f * std::sin(u * kTau * 2 + a * 1.7f));
}
float crush(float u, float y, float len, uint32_t seed) { return crushWave(u, y, len, seed, .050f); }
float pull(float dx, float dy, int n, float reach, uint32_t seed) { const float d = std::sqrt(dx * dx + dy * dy), e = 1 - d / std::max(1e-4f, reach); if (e <= 0) return 0; const float a = std::atan2(dy, dx) / kTau; return ridge(a * float(n) + float(seed % 17) * .13f, .3f) * e * smooth(0, .03f, d); }
}

std::vector<float> spaced(float a, float b, int n) { std::vector<float> r; for (int i = 0; i <= n; ++i) r.push_back(mix(a, b, float(i) / float(n))); return r; }
static thread_local float gDense = 1; float wearDense(float k) { if (k > 0) gDense = k; return gDense; }
int coarse(int n, int stage, int least) { return std::max(least, stage == 0 ? (n < 7 ? n : int(float(n) * .74f * gDense + .5f)) : stage == 1 ? int(float(n) * .56f * gDense + .5f) : int(float(n) * (gDense < .2f ? .25f : .30f) + .5f)); }
std::vector<float> coarse(const std::vector<float>& v, int stage) { if (stage == 0 || v.size() < 5) return v; std::vector<float> r; const size_t k = stage == 1 ? 2 : 4; for (size_t i = 0; i + 1 < v.size(); i += k) r.push_back(v[i]); r.push_back(v.back()); return r; }
std::vector<float> pleatCols(int n, uint32_t seed, int per, float u0, float u1) { // sucht die Kaemme und Taeler
	if (gDense < .75f) per = std::max(2, per - (gDense < .6f ? 2 : 1));
	std::vector<float> r{u0}; Rng q(seed * 31u + 7u); const float a = q.f() * kTau, b = q.f() * kTau; auto x = [&](float u) { return u * float(n) + .42f * .65f * std::sin(u * kTau * 2 + a) + .42f * .5f * std::sin(u * kTau * 3 + b); }; float last = x(u0); const int N = 1600; float next = std::floor(last * float(per)) / float(per) + 1.f / float(per);
	for (int i = 1; i <= N; ++i) { const float u = mix(u0, u1, float(i) / N), y = x(u); if (y >= next) { if (u - r.back() > (u1 - u0) * .004f && u1 - u > (u1 - u0) * .004f) r.push_back(u); while (next <= y) next += 1.f / float(per); } } r.push_back(u1); return r;
}

// ------------------------------------------------------------------ Raster
GridV WearGrid::sample(float i, float j) const {
	if (ring) { i = std::fmod(i, float(nu)); if (i < 0) i += float(nu); } i = clampf(i, 0, float(nu)); j = clampf(j, 0, float(nv)); const int a = std::min(int(i), nu - 1), b = std::min(int(j), nv - 1); const float x = i - float(a), y = j - float(b); const GridV& A = at(a, b); const GridV& B = at(a + 1, b); const GridV& C = at(a, b + 1); const GridV& D = at(a + 1, b + 1); const float w[4] = {(1 - x) * (1 - y), x * (1 - y), (1 - x) * y, x * y};
	GridV r; r.p = A.p * w[0] + B.p * w[1] + C.p * w[2] + D.p * w[3]; r.n = norm(A.n * w[0] + B.n * w[1] + C.n * w[2] + D.n * w[3]); r.q = A.q * w[0] + B.q * w[1] + C.q * w[2] + D.q * w[3]; r.uv = A.uv * w[0] + B.uv * w[1] + C.uv * w[2] + D.uv * w[3]; r.c = mix(mix(A.c, B.c, x), mix(C.c, D.c, x), y); r.r = A.r * w[0] + B.r * w[1] + C.r * w[2] + D.r * w[3]; r.keep = A.keep * w[0] + B.keep * w[1] + C.keep * w[2] + D.keep * w[3]; r.tag = (w[0] > w[3] ? A : D).tag; const Bind k[4] = {A.k, B.k, C.k, D.k}; r.k = mixBind(k, w, 4); r.fi = i; r.fj = j; return r;
}
void WearGrid::normals() {
	std::vector<V3> n(v.size()); float side = 0;
	for (int j = 0; j <= nv; ++j) for (int i = 0; i <= nu; ++i) { const int a = ring ? (i + nu - 1) % nu : std::max(0, i - 1), b = ring ? (i + 1) % nu : std::min(nu, i + 1); V3 dv = at(i, std::min(nv, j + 1)).p - at(i, std::max(0, j - 1)).p; const V3 du = at(b, j).p - at(a, j).p; V3 m = cross(du, dv); if (len2(m) < 1e-14f) { const int J = j == 0 ? 1 : j == nv ? nv - 1 : j; m = cross(at(b, J).p - at(a, J).p, at(i, std::min(nv, J + 1)).p - at(i, std::max(0, J - 1)).p); } m = norm(m, at(i, j).n); n[size_t(j * (nu + 1) + i)] = m; side += dot(m, at(i, j).n); }
	flip = side < 0; for (size_t k = 0; k < v.size(); ++k) v[k].n = flip ? -n[k] : n[k];
}
void WearGrid::shade(float k) {
	if (k <= 0) return; std::vector<float> a(v.size()); for (int j = 0; j <= nv; ++j) for (int i = 0; i <= nu; ++i) { const GridV& m = at(i, j); float s = 0; int c = 0; for (int e = 1; e <= 2; ++e) for (int q = 0; q < 4; ++q) { int x = i + (q == 0 ? e : q == 1 ? -e : 0), y = j + (q == 2 ? e : q == 3 ? -e : 0); if (ring) x = (x + nu) % nu; if (x < 0 || x > nu || y < 0 || y > nv) continue; const V3 d = at(x, y).p - m.p; const float l = len(d); if (l > 1e-5f) { s += dot(d, m.n) / l; ++c; } } a[size_t(j * (nu + 1) + i)] = c ? s / float(c) : 0; }
	for (size_t i = 0; i < v.size(); ++i) { const float d = clampf(1 - k * 1.5f * std::max(0.f, a[i] - .01f) + k * .35f * std::max(0.f, -a[i] - .05f), .35f, 1.14f); v[i].c.r *= d; v[i].c.g *= d; v[i].c.b *= d; }
}

namespace {
Cloth tuchKordel(Col c) { Cloth k; k.c = c; k.scale = .7f; return k; }
struct Weld { std::unordered_map<uint64_t, uint32_t> m; std::vector<V3> p; uint32_t id(V3 a) { auto q = [](float x) { return uint64_t(int64_t(std::floor(x * 20000.f + .5f)) + (1 << 20)) & 0x1fffff; }; const uint64_t k = q(a.x) | q(a.y) << 21 | q(a.z) << 42; const auto r = m.emplace(k, uint32_t(p.size())); if (r.second) p.push_back(a); return r.first->second; } };
WearVert out(const GridV& g, const Cloth& c, V3 p, V3 n, Col col, int chart, int lay) { WearVert w; w.p = p; w.n = n; const V2 uv = wearUv(c, g.uv.x, g.uv.y); w.u = uv.x; w.v = uv.y; w.c = col; w.k = g.k; w.chart = int8_t(chart); w.cu = g.q.x; w.cv = g.q.y; w.r = g.r; w.lay = lay; return w; }
Col innerOf(const Cloth& c, Col at) { Col q = c.inner.a < 0 ? tone(at, .62f) : c.inner; q.a = 0; return q; }
}

std::vector<Loop> emitGrid(WearKit& kit, WearGrid& g, const Cloth& c, const std::vector<Border>& border, float lining) {
	WearBuild& B = kit.build(); WearRaw& R = B.of(Mat::Cloth, kit.look); const uint32_t base = uint32_t(R.v.size()); std::vector<GridV> V; std::vector<uint32_t> I; std::vector<uint8_t> from; // from: Marken, auf deren Schnitt der Punkt liegt
	for (int j = 0; j <= g.nv; ++j) for (int i = 0; i <= g.nu; ++i) { GridV& e = g.at(i, j); e.fi = float(i); e.fj = float(j); }
	std::vector<int> id(g.v.size(), -1); std::unordered_map<uint64_t, uint32_t> cutAt; auto corner = [&](uint32_t e) { if (id[e] < 0) { id[e] = int(V.size()); V.push_back(g.v[e]); from.push_back(0); } return uint32_t(id[e]); };
	auto cross2 = [&](uint32_t a, uint32_t b) { if (a > b) std::swap(a, b); const uint64_t k = uint64_t(a) << 32 | b; const auto it = cutAt.find(k); if (it != cutAt.end()) return it->second; const GridV& A = g.v[a]; const GridV& E = g.v[b]; const float t = clampf(A.keep / (A.keep - E.keep), 0, 1); GridV m = g.sample(mix(A.fi, E.fi, t), mix(A.fj, E.fj, t)); m.p = mix(A.p, E.p, t); m.uv = mix(A.uv, E.uv, t); m.q = mix(A.q, E.q, t); m.tag = (A.keep < E.keep ? A : E).tag; V.push_back(m); from.push_back(m.tag); return cutAt[k] = uint32_t(V.size() - 1); };
	auto tri = [&](uint32_t a, uint32_t b, uint32_t d) { const uint32_t t[3] = {a, b, d}; uint32_t o[4]; int n = 0; for (int e = 0; e < 3; ++e) { const uint32_t x = t[e], y = t[(e + 1) % 3]; const bool ix = g.v[x].keep > 0, iy = g.v[y].keep > 0; if (ix) o[n++] = corner(x); if (ix != iy) o[n++] = cross2(x, y); } for (int e = 2; e < n; ++e) { I.push_back(o[0]); if (g.flip) { I.push_back(o[e]); I.push_back(o[e - 1]); } else { I.push_back(o[e - 1]); I.push_back(o[e]); } } };
	const uint32_t W = uint32_t(g.nu + 1); for (int j = 0; j < g.nv; ++j) for (int i = 0; i < g.nu; ++i) { const uint32_t a = uint32_t(j) * W + uint32_t(i), b = a + 1, d = a + W, e = d + 1; if (dist(g.v[a].p, g.v[e].p) < dist(g.v[b].p, g.v[d].p)) { tri(a, b, e); tri(a, e, d); } else { tri(a, b, d); tri(b, e, d); } }
	{ size_t w = 0; for (size_t t = 0; t < I.size(); t += 3) { const V3 a = V[I[t]].p, b = V[I[t + 1]].p, d = V[I[t + 2]].p; if (len2(cross(b - a, d - a)) < 1e-15f) continue; for (int e = 0; e < 3; ++e) I[w + size_t(e)] = I[t + size_t(e)]; w += 3; } I.resize(w); }
	if (I.empty()) return {};
	for (const GridV& e : V) { Col q = e.c; q.a = 0; R.v.push_back(out(e, c, e.p, e.n, q, g.chart, g.lay)); } for (uint32_t e : I) R.i.push_back(base + e);
	if (lining > 0) { // unter 1: Futter nur oberhalb dieser Hoehe, fuer weite Halsausschnitte
		std::vector<uint32_t> neu(V.size(), ~0u); const auto ecke = [&](uint32_t q) { if (neu[q] == ~0u) { const GridV& e = V[q]; neu[q] = uint32_t(R.v.size()); R.v.push_back(out(e, c, e.p - e.n * c.thick, -e.n, innerOf(c, e.c), g.chart, g.lay)); } R.i.push_back(neu[q]); };
		for (size_t t = 0; t < I.size(); t += 3) if (lining >= 1 || std::max({V[I[t]].q.y, V[I[t + 1]].q.y, V[I[t + 2]].q.y}) > lining) { ecke(I[t]); ecke(I[t + 2]); ecke(I[t + 1]); } }

	// Raender: Kanten ohne Gegenkante, zu Zuegen gehaengt, die Flaeche liegt links
	Weld weld; std::vector<uint32_t> w; for (const GridV& e : V) w.push_back(weld.id(e.p)); std::unordered_map<uint64_t, int> have; auto key = [](uint32_t a, uint32_t b) { return uint64_t(a) << 32 | b; }; for (size_t t = 0; t < I.size(); t += 3) for (int e = 0; e < 3; ++e) ++have[key(w[I[t + size_t(e)]], w[I[t + size_t((e + 1) % 3)]])];
	struct Edge { uint32_t a, b; uint8_t tag; bool used; }; std::vector<Edge> E; std::unordered_map<uint32_t, std::vector<uint32_t>> start;
	for (size_t t = 0; t < I.size(); t += 3) for (int e = 0; e < 3; ++e) { const uint32_t a = I[t + size_t(e)], b = I[t + size_t((e + 1) % 3)]; if (w[a] == w[b] || have.count(key(w[b], w[a]))) continue; uint8_t tag = 0; const GridV& A = V[a]; const GridV& D = V[b]; if (from[a] && from[b]) tag = from[a] == from[b] || A.keep > D.keep ? from[b] : from[a]; else if (A.fj <= .001f && D.fj <= .001f) tag = kLow; else if (A.fj >= float(g.nv) - .001f && D.fj >= float(g.nv) - .001f) tag = kHigh; else if (A.fi <= .001f && D.fi <= .001f) tag = kSideA; else if (A.fi >= float(g.nu) - .001f && D.fi >= float(g.nu) - .001f) tag = kSideB; else tag = from[a] ? from[a] : from[b]; if (!tag) continue; start[w[a]].push_back(uint32_t(E.size())); E.push_back({a, b, tag, false}); }
	std::vector<Loop> loops; auto follow = [&](size_t s) { Loop L; L.tag = E[s].tag; std::vector<std::pair<uint32_t, uint32_t>> way; size_t e = s; for (;;) { E[e].used = true; way.push_back({E[e].a, E[e].b}); const auto it = start.find(w[E[e].b]); size_t n = E.size(); if (it != start.end()) for (uint32_t k : it->second) if (!E[k].used && E[k].tag == L.tag) { n = k; break; } if (n == E.size()) { L.closed = w[E[e].b] == w[E[s].a]; break; } e = n; }
		const size_t n = way.size(); for (size_t k = 0; k <= n; ++k) { if (L.closed && k == n) { LoopV q = L.v[0]; static_cast<GridV&>(q) = V[way[n - 1].second]; q.out = L.v[0].out; L.v.push_back(q); break; } LoopV q; static_cast<GridV&>(q) = V[k < n ? way[k].first : way[n - 1].second]; V3 o; if (k < n) o += norm(cross(norm(V[way[k].second].p - V[way[k].first].p), q.n)); if (k > 0) o += norm(cross(norm(V[way[k - 1].second].p - V[way[k - 1].first].p), q.n)); else if (L.closed) o += norm(cross(norm(V[way[n - 1].second].p - V[way[n - 1].first].p), q.n)); q.out = norm(o); L.v.push_back(q); }
		float l = 0; for (size_t k = 0; k < L.v.size(); ++k) { if (k) l += dist(L.v[k].p, L.v[k - 1].p); L.v[k].s = l; } if (L.v.size() > 1) loops.push_back(std::move(L)); };
	auto begins = [&](size_t s) { for (const Edge& e : E) if (!e.used && e.tag == E[s].tag && w[e.b] == w[E[s].a]) return false; return true; };
	for (size_t s = 0; s < E.size(); ++s) if (!E[s].used && begins(s)) follow(s); for (size_t s = 0; s < E.size(); ++s) if (!E[s].used) follow(s);

	auto inside = [&](const LoopV& e, float d) { // Punkt der Bahn, d Meter vom Rand nach innen
		const int i = std::clamp(int(e.fi), 0, g.nu - 1), j = std::clamp(int(e.fj), 0, g.nv - 1); const V3 a = g.at(i + 1, j).p - g.at(i, j).p, b = g.at(i, j + 1).p - g.at(i, j).p, t = e.out * -d; const float aa = dot(a, a) + 1e-9f, bb = dot(b, b) + 1e-9f, ab = dot(a, b), ta = dot(t, a), tb = dot(t, b), det = std::max(1e-12f, aa * bb - ab * ab); return g.sample(e.fi + clampf((ta * bb - tb * ab) / det, -2, 2), e.fj + clampf((tb * aa - ta * ab) / det, -2, 2)); };
	const int stage = kit.stage;
	for (const Loop& L : loops) for (const Border& b : border) {
		if (!(b.tags & L.tag) || b.roll < 0) continue; const size_t n = L.v.size(); const Cloth& bc = b.band > 0 ? b.c : c; const float w0 = b.band > 0 ? b.band : .013f; WearRaw& Q = B.of(Mat::Cloth, kit.look); // of() kann umziehen lassen
		auto strip = [&](uint32_t s0, uint32_t s1, bool turn) { for (uint32_t k = 0; k + 1 < uint32_t(n); ++k) { const uint32_t a = s0 + k, d = s0 + k + 1, e = s1 + k, f = s1 + k + 1; const uint32_t t[6] = {a, e, d, d, e, f}; for (int x = 0; x < 6; x += 3) { Q.i.push_back(t[x]); Q.i.push_back(t[x + (turn ? 2 : 1)]); Q.i.push_back(t[x + (turn ? 1 : 2)]); } } };
		auto row = [&](auto&& f) { const uint32_t s = uint32_t(Q.v.size()); for (const LoopV& e : L.v) f(e); return s; };
		const bool flat = stage == 2; const float th = c.thick, lift = (stage ? .0006f : .0011f) + (b.band > .035f ? .0022f : 0); Col lip = tone(bc.c, .96f);
		std::vector<float> hoch(n, 0.f); auto mehr = [&](const LoopV& e) { return hoch[size_t(&e - L.v.data())]; }; // zwischen den Ecken des Saums woelbt sich der Stoff: so viel hoeher liegt der Saum, sonst stechen helle Fetzen durch
		const float hub = g.chart == int(Chart::Neck) ? .0025f : .0055f * (B.C ? std::min(1.f, B.C->size) : 1.f); // am Hals wenig, dort druecken Kiefer und Nacken dagegen
		if (!flat) { std::vector<float> roh(n, 0.f); for (size_t k = 0; k + 1 < n; ++k) for (float d : {b.inset + w0 * .5f, b.inset + w0}) { const GridV A = inside(L.v[k], d), E2 = inside(L.v[k + 1], d); if (std::fabs(A.fi - E2.fi) > float(g.nu) * .5f || dist(A.p, E2.p) > .12f) continue; for (float t : {.25f, .5f, .75f}) { const GridV m = g.sample(mix(A.fi, E2.fi, t), mix(A.fj, E2.fj, t)); const float h = std::min(hub, dot(m.p - mix(A.p, E2.p, t), norm(A.n + E2.n, A.n))); if (h > 0) { roh[k] = std::max(roh[k], h); roh[k + 1] = std::max(roh[k + 1], h); } } } const float d1 = b.inset + w0; for (size_t x = 0; x < V.size(); ++x) { if (from[x]) continue; const GridV& q = V[x]; float best = d1 * 1.25f; size_t bk = n; float bt = 0; for (size_t k = 0; k + 1 < n; ++k) { const V3 a = L.v[k].p, c1 = L.v[k + 1].p - a; const float t = clampf(dot(q.p - a, c1) / std::max(1e-9f, len2(c1)), 0, 1), d = dist(q.p, a + c1 * t); if (d < best) { best = d; bk = k; bt = t; } } if (bk == n || best < 1e-4f) continue; // Ecken des Stoffs unter dem Saum
				const float d = std::min(best, d1); const V3 u0 = inside(L.v[bk], d).p, u1 = inside(L.v[bk + 1], d).p, f = mix(u0, u1, bt); if (dist(f, q.p) > .02f) continue; const float h = std::min(hub, dot(q.p - f, q.n) + .0004f); if (h > 0) { roh[bk] = std::max(roh[bk], h); roh[bk + 1] = std::max(roh[bk + 1], h); } }
			if (g.chart < 0) for (float& h : roh) h += .0024f; /* frei haengendes Tuch schwingt, der Saum mit etwas Abstand */ if (L.closed) roh[0] = roh[n - 1] = std::max(roh[0], roh[n - 1]); hoch = roh; }
		if (!flat && g.chart >= 0 && g.chart < int(Chart::Skirt) && B.C) { // die naechste Lage muss auch ueber den angehobenen Saum
			const ChartMap& M = B.C->m[size_t(g.chart)]; std::vector<float>& T = B.top[size_t(g.chart)]; if (T.size() == M.r.size()) for (size_t k = 0; k + 1 < n; ++k) { if (hoch[k] < .0004f && hoch[k + 1] < .0004f) continue; for (float d : {b.inset, b.inset + w0 * .5f, b.inset + w0}) { const GridV A = inside(L.v[k], d), E2 = inside(L.v[k + 1], d); if (dist(A.p, E2.p) > .12f || std::fabs(A.q.x - E2.q.x) > .3f) continue; for (float t : {0.f, .25f, .5f, .75f}) {
				const float u = mix(A.q.x, E2.q.x, t), v = mix(A.q.y, E2.q.y, t), r = dot(mix(A.p, E2.p, t) - M.origin(u, v), M.dir(u, v)) + lift + mix(hoch[k], hoch[k + 1], t) + .0006f; int j = 0; while (j + 2 < M.nv && M.vOf(j + 1) <= v) ++j; const int i = int(std::floor((u - std::floor(u)) * float(M.nu))); for (int x = 0; x < 2; ++x) for (int y = 0; y < 2; ++y) { float& q = T[M.at((i + x) % M.nu, j + y)]; if (r > q && r < q + .010f) q = r; } } } } }
		if (!flat || b.band > .02f) { // aufgesetzter Saum: aussen, mit zwei Stichreihen im Shader (c.a laeuft quer)
			auto put = [&](const LoopV& e, float d, float up, float a) { GridV m = d > 1e-5f ? inside(e, d) : static_cast<const GridV&>(e); if (d <= 1e-5f) m.n = e.n; m.uv = {e.s, d}; Col q = b.band > 0 ? tone(bc.c, (m.c.r + m.c.g + m.c.b) / std::max(1e-4f, c.c.r + c.c.g + c.c.b) * .5f + .5f) : tone(m.c, .97f); q.a = a; Q.v.push_back(out(m, bc, m.p + m.n * (up + mehr(e)), m.n, q, g.chart, g.lay)); };
			const uint32_t s0 = row([&](const LoopV& e) { put(e, b.inset, lift, .1f); }); if (b.band > .035f && stage < 2) { uint32_t prior = s0; const int n2 = stage || gDense < .7f ? 2 : gDense < .95f || b.band < .05f ? 3 : 4; for (int q = 1; q <= n2; ++q) { const float t = float(q) / float(n2); const uint32_t to = row([&](const LoopV& e) { put(e, b.inset + w0 * t, lift, mix(.1f, 1.f, t)); }); strip(prior, to, true); prior = to; } } else { const uint32_t s1 = row([&](const LoopV& e) { put(e, b.inset + w0, lift, 1); }); strip(s0, s1, true); }
			if (!stage && b.band > .02f && gDense > .85f) { const uint32_t a = row([&](const LoopV& e) { GridV m = inside(e, b.inset + w0); m.uv = {e.s, w0}; Q.v.push_back(out(m, bc, m.p + m.n * (lift + mehr(e)), norm(m.n * .5f - e.out * .8f), tone(lip, .8f), g.chart, g.lay)); }), d = row([&](const LoopV& e) { GridV m = inside(e, b.inset + w0 + .0006f); m.uv = {e.s, w0}; Q.v.push_back(out(m, bc, m.p - m.n * .0004f, norm(m.n * .5f - e.out * .8f), tone(lip, .55f), g.chart, g.lay)); }); strip(a, d, true); }
		}
		auto edge = [&](V3 p, V3 no, const GridV& m, float s, float d, Col q) { GridV z = m; z.uv = {s, d}; q.a = 0; Q.v.push_back(out(z, bc, p, no, q, g.chart, g.lay)); }; const float top = !flat ? lift : 0;
		const uint32_t e0 = row([&](const LoopV& e) { edge(e.p + e.n * (top + mehr(e)), norm(e.n + e.out * .7f), e, e.s, 0, lip); }); uint32_t e1 = e0; if (!stage && th > .003f) { e1 = row([&](const LoopV& e) { edge(e.p + e.out * th * .7f - e.n * (th * .4f), e.out, e, e.s, .002f, lip); }); strip(e0, e1, false); }
		const uint32_t e2 = row([&](const LoopV& e) { edge(e.p - e.n * (th + .0004f), norm(e.out * .5f - e.n), e, e.s, .004f, tone(lip, .8f)); }); strip(e1, e2, false);
		if (lining <= 0 && b.roll > 0) { const uint32_t e3 = row([&](const LoopV& e) { const GridV m = inside(e, b.roll); edge(m.p - m.n * (th + .0008f), -m.n, m, e.s, b.roll, tone(innerOf(c, m.c), .8f)); }); strip(e2, e3, false); }
		if (b.cord > 0 && stage < 2) { std::vector<Pin> way; for (const LoopV& e : L.v) { Pin q; q.p = e.p + e.out * (b.cord * .4f) + e.n * (b.cord * .35f); q.n = e.n; q.up = e.out; q.k = e.k; way.push_back(q); } if (L.closed) way.pop_back(); emitTube(kit, way, b.cord, b.cordC.a < 0 ? b.c : tuchKordel(b.cordC), stage || b.cord < .003f || gDense < .95f ? 3 : 4, L.closed); }
	}
	return loops;
}

// ------------------------------------------------------------------ Schnuere und Baender
void emitTube(WearKit& kit, const std::vector<Pin>& way, float r, const Cloth& c, int seg, bool closed, float r1, float squash) {
	const size_t n = way.size(); if (n < 2) return; WearRaw& R = kit.build().of(Mat::Cloth, kit.look); const uint32_t base = uint32_t(R.v.size()); const size_t rows = closed ? n + 1 : n; float l = 0;
	for (size_t j = 0; j < rows; ++j) { const Pin& q = way[j % n]; const V3 a = way[closed ? (j + n - 1) % n : j ? j - 1 : 0].p, b = way[closed ? (j + 1) % n : std::min(n - 1, j + 1)].p; if (j) l += dist(way[j % n].p, way[j - 1].p); const V3 t = norm(b - a, q.up), x = norm(q.n - t * dot(q.n, t), q.n), y = cross(t, x); const float k = r1 < 0 ? r : mix(r, r1, float(j) / float(rows - 1));
		for (int i = 0; i <= seg; ++i) { const float A = kTau * float(i) / float(seg); const V3 d = x * std::cos(A) + y * std::sin(A), o = x * (std::cos(A) * squash) + y * std::sin(A); WearVert v; v.p = q.p + o * k; v.n = norm(x * (std::cos(A) / squash) + y * std::sin(A)); const V2 uv = wearUv(c, l, float(i) / float(seg) * kTau * r); v.u = uv.x; v.v = uv.y; v.c = tone(c.c, .82f + .18f * dot(d, x)); v.c.a = 0; v.k = q.k; v.lay = kit.build().lays; R.v.push_back(v); } }
	const uint32_t W = uint32_t(seg + 1); for (uint32_t j = 0; j + 1 < uint32_t(rows); ++j) for (uint32_t i = 0; i < uint32_t(seg); ++i) { const uint32_t a = base + j * W + i, b = a + 1, d = a + W, e = d + 1; for (uint32_t k : {a, b, d, b, e, d}) R.i.push_back(k); }
	if (!closed) for (int s = 0; s < 2; ++s) { const Pin& q = way[s ? n - 1 : 0]; const V3 t = norm(s ? way[n - 1].p - way[n - 2].p : way[0].p - way[1].p); const uint32_t m = uint32_t(R.v.size()), ring = base + uint32_t(s ? rows - 1 : 0) * W; WearVert v = R.v[ring]; v.p = q.p + t * (r1 < 0 || !s ? r * .5f : r1 * .5f); v.n = t; R.v.push_back(v); for (uint32_t i = 0; i < uint32_t(seg); ++i) { R.i.push_back(m); R.i.push_back(ring + (s ? i : i + 1)); R.i.push_back(ring + (s ? i + 1 : i)); } }
}
void emitRibbon(WearKit& kit, const std::vector<Pin>& way, float w, float thick, const Cloth& c, bool closed, float) {
	const size_t n = way.size(); if (n < 2) return; WearRaw& R = kit.build().of(Mat::Cloth, kit.look); const uint32_t base = uint32_t(R.v.size()); const size_t rows = closed ? n + 1 : n; float l = 0; const bool slim = kit.stage > 0; const int W = slim ? 4 : 6; // Ecken je Reihe: Schulter, Deck links, Deck rechts, Schulter
	for (size_t j = 0; j < rows; ++j) { const Pin& q = way[j % n]; const V3 a = way[closed ? (j + n - 1) % n : j ? j - 1 : 0].p, b = way[closed ? (j + 1) % n : std::min(n - 1, j + 1)].p; if (j) l += dist(way[j % n].p, way[j - 1].p); const V3 t = norm(b - a, q.up), x = norm(q.n - t * dot(q.n, t), q.n), y = norm(cross(x, t)); const float h = w * .5f;
		auto put = [&](float s, float up, V3 no, float al, float k) { WearVert v; v.p = q.p + y * (s * h) + x * up; v.n = norm(no); const V2 uv = wearUv(c, l, s * h); v.u = uv.x; v.v = uv.y; v.c = tone(c.c, k); v.c.a = al; v.k = q.k; v.lay = kit.build().lays; R.v.push_back(v); };
		put(-1, -.001f, -y, 0, .7f); put(-.98f, thick * .75f, x - y * .8f, .1f, .95f); if (!slim) { put(-.55f, thick, x, .4f, 1); put(.55f, thick, x, .6f, 1); } put(.98f, thick * .75f, x + y * .8f, .9f, .95f); put(1, -.001f, y, 0, .7f); }
	for (uint32_t j = 0; j + 1 < uint32_t(rows); ++j) for (uint32_t i = 0; i + 1 < uint32_t(W); ++i) { const uint32_t a = base + j * uint32_t(W) + i, b = a + 1, d = a + uint32_t(W), e = d + 1; for (uint32_t k : {a, d, b, b, d, e}) R.i.push_back(k); }
}
} // namespace aether
