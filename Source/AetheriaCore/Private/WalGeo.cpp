// Gestalt des Himmelswals. Oben auf dem Ruecken liegen Bild und Kollision auf denselben Dreiecken, sonst stuende man in der Luft; Bauch, Kopf und Augen sind feiner.
#include "WalGeo.h"
#include "Aether/PeltSkin.h"
#include "Arch.h"
#include "WalBau.h"

namespace aether {
namespace {
float rausch(V2 p, uint32_t seed) { return vnoise(p.x, p.y, seed); }
void basis(V3 n, V3& s, V3& t) { s = norm(cross(std::fabs(n.z) < .9f ? V3{0, 0, 1} : V3{1, 0, 0}, n)); t = cross(n, s); }
// ------------------------------------------------------------------ Knochen: 0 Rumpf, 1..4 Schwanz, 5..8 Flossen, danach Augen und Lider (Leib) oder Muschel und Perle (Bewuchs)
constexpr int kAuge = 9, kLidO = 11, kLidU = 13, kDeckel = 9, kPerle = 10; constexpr float kAugR = .60f;
enum { kLookHaut = 1, kLookLid, kLookPocke, kLookSchlund, kLookFlosse, kLookAuge, kLookLaub = 7 /* Blattkarten: der Wind bewegt nur sie */, kLookWimpel = 9, kLookRanke, kLookSchale, kLookPerlmutt, kLookPerle };
BoneMix gew(V3 p) { // dieselbe Rechnung wie Fahrt::hub
	const bool h = p.x < kFahrtVorn; const float q = h ? -p.x : std::fabs(p.y); const auto k = [&](int i) { return h ? -kFahrtX[i] : kFahrtY[i]; }; const auto b = [&](int i) { return i ? (h ? i : 4 + i) : 0; };
	if (q <= k(0)) return onBone(0); for (int i = 0; i + 1 < kFahrtK; ++i) if (q < k(i + 1)) return twoBones(b(i), b(i + 1), (q - k(i)) / (k(i + 1) - k(i))); return onBone(b(kFahrtK - 1));
}
const SkinMaker::Weigh kGew = [](size_t, const Vertex& q) { return gew(q.p); };
void rumpfKnochen(SkinMaker& K) { K.bone("rumpf", -1, {{34, -28, -16}, {}}); for (int i = 1; i < kFahrtK; ++i) K.bone("schwanz" + std::to_string(i), 0, {{i < 4 ? kFahrtX[i] : -38.f, i < 4 ? 0.f : 28.f, i < 4 ? -3.f : 4.f}, {}}); for (int i = 1; i < kFahrtK; ++i) K.bone("flosse" + std::to_string(i), 0, {{8, 0, -11}, {}}); }

// ------------------------------------------------------------------ Haut des Rumpfs
constexpr int kOben = 13; // so viele Felder beiderseits der Mitte sind genau die der Kollision
float mund(float x) { return 1.62f + .44f * std::pow(smooth(34.f, 20.6f, x), 1.2f); } // Winkel der Maulspalte
V3 aussen(float x, float w) { const V3 a = walHaut(std::min(33.98f, x + .05f), w) - walHaut(x - .05f, w), b = walHaut(x, w + .01f) - walHaut(x, w - .01f), n = norm(cross(b, a), {1, 0, 0}); const V3 r = walHaut(x, w) - V3{x, 0, walForm(x).o - (walForm(x).o - walForm(x).u) * .42f}; return dot(n, r) + (x > 33 ? n.x * 3 : 0.f) < 0 ? n * -1.f : n; }
struct AugOrt { V3 e, n, m; Quat q; }; // Punkt der Haut, Richtung nach aussen, Mitte des Apfels, Blick geradeaus als +X
const AugOrt& augOrt(int s) { static const std::array<AugOrt, 2> A = [] { std::array<AugOrt, 2> a; for (int i = 0; i < 2; ++i) { const float w = i ? 1.735f : -1.735f; AugOrt& o = a[size_t(i)]; o.e = walHaut(19.6f, w); o.n = norm(aussen(19.6f, w) + V3{.22f, 0, .02f}); o.m = o.e + o.n * .02f; o.q = lookQuat(o.n); } return a; }(); return A[size_t(s)]; }
float relief(float x, float a, V3 p) { // was die Haut unterhalb des Rueckens an Form hat: Kehlfurchen, Maulspalte, Augenwulst, Wuelste am Schwanzstiel
	float d = 0; const float m = mund(x); d -= .17f * smooth(1.f, 7.f, x) * smooth(33.4f, 30.5f, x) * smooth(m + .10f, m + .26f, a) * (.5f + .5f * std::cos((kPi - a) * 42.f)); // Furchen
	d += smooth(19.8f, 21.4f, x) * (.16f * std::exp(-sqr((a - m + .10f) / .07f)) - .34f * std::exp(-sqr((a - m) / .038f)) + .20f * std::exp(-sqr((a - m - .10f) / .08f))); // Lippen
	const float e = dist(p, augOrt(p.y > 0 ? 1 : 0).e); d += .34f * std::exp(-sqr((e - .95f) / .42f)) - .30f * std::exp(-sqr(e / .62f)); d += .05f * std::sin(x * 2.3f + std::sin(a * 3) * 1.4f) * smooth(-14.f, -21.f, x); return d;
}
float bewuchs(float x, float y) { // 0 nackt .. 1 dicht: Moos auf dem Ruecken
	const float b = walForm(x).b, q = std::fabs(y) / std::max(.1f, b), r = rausch({x * .19f, y * .33f}, 811) - .5f, f = rausch({x * .55f + 7, y * .7f}, 812) - .5f; return sat(1.35f * smooth(26.5f, 18.f, x + r * 9) * smooth(-33.f, -23.f, x + r * 8) * smooth(1.02f, .70f, q + r * .55f + f * .22f)) * (1 - .9f * smooth(2.9f, 1.9f, len(V2{(x - kWalBlasloch.x) * .75f, y - kWalBlasloch.y})));
}
float pfadY(float x) { return .15f + .55f * std::sin(x * .23f + .6f) * smooth(2.5f, 7.f, std::fabs(x + 1.5f)); }
float pfad(float x, float y) { const float l = .55f + .14f * rausch({x * .8f, 3}, 71), a = smooth(l + .5f, l - .15f, std::fabs(y - pfadY(x))) * smooth(20.f, 17.f, x) * smooth(-28.2f, -26.6f, x), h = smooth(3.2f, 2.2f, std::fabs(x - kWalHaus.x)) * smooth(-.35f, .15f, y) * smooth(5.4f, 4.6f, y); return std::max(a, h); }
Col maske(V3 p, float w) { const bool ob = std::cos(w) > -.1f; const float m = ob ? bewuchs(p.x, p.y) : 0, u = ob ? pfad(p.x, p.y) : 0; const float haus = ob ? smooth(.4f, -.5f, std::max(std::fabs(p.x - kWalHaus.x) - kWalHausHalb.x, std::fabs(p.y - kWalHaus.y) - kWalHausHalb.y)) : 0; return {m, u, rausch({p.x * .4f, w * 3}, 913), 1 - .55f * haus}; }

void rumpf(SkinMaker& K, int stufe) {
	const auto& X = walSpanten(); const int nx = int(X.size()) - 1; Mesh M; const auto punkt = [&](V3 p, V3 n, float x, float w) { Vertex q; q.p = p; q.n = n; q.u = w; /* oben mit Vorzeichen, unten 0..2 Pi: die Naht liegt auf den Kanten dazwischen */ q.v = x; q.c = maske(p, w); return M.add(q); };
	const int sx = stufe == 2 ? 2 : 1, sj = stufe == 2 ? 13 : 1; std::vector<int> I, J; for (int i = 0; i < nx; i += (i < 6 ? 1 : sx)) I.push_back(i); I.push_back(nx); for (int j = -kOben; j <= kOben; j += (stufe == 2 ? 2 : 1)) J.push_back(j); if (J.back() != kOben) J.push_back(kOben); (void)sj;
	{ std::vector<uint32_t> v; for (int i : I) for (int j : J) { const float w = kTau * float(j) / float(kWalRund); v.push_back(punkt(walHaut(X[size_t(i)], w), aussen(X[size_t(i)], w), X[size_t(i)], w)); } const size_t n = J.size(); for (size_t i = 0; i + 1 < I.size(); ++i) for (size_t j = 0; j + 1 < n; ++j) M.quad(v[i * n + j], v[i * n + j + 1], v[(i + 1) * n + j + 1], v[(i + 1) * n + j]); }
	// unterer Teil fein: am Rand liegt er genau auf den Kanten des oberen
	const int f = stufe == 0 ? 3 : 1, j1 = kWalRund - 2 * kOben; const int stepI = stufe == 2 ? 2 : 1, stepJ = stufe == 2 ? 2 : 1; std::vector<V2> xs; /* x, Anteil */ std::vector<uint32_t> v; std::vector<int> rows; for (int i = 0; i <= nx * f; i += (i < 6 * f ? 1 : stepI)) rows.push_back(i); if (rows.back() != nx * f) rows.push_back(nx * f);
	std::vector<int> cols; for (int j = 0; j <= j1 * f; j += stepJ) cols.push_back(j); 
	for (int r : rows) for (int c : cols) {
		const int i0 = std::min(r / f, nx - 1), k0 = std::min(c / f, j1 - 1); const float a = float(r) / float(f) - float(i0), b = float(c) / float(f) - float(k0); const auto w = [&](float k) { return kTau * (float(kOben) + k) / float(kWalRund); }; const float x = mix(X[size_t(i0)], X[size_t(i0 + 1)], a), ww = w(float(k0) + b), rand = std::min(float(c), float(j1 * f - c)) / float(f);
		const V3 lin = mix(mix(walHaut(X[size_t(i0)], w(float(k0))), walHaut(X[size_t(i0 + 1)], w(float(k0))), a), mix(walHaut(X[size_t(i0)], w(float(k0 + 1))), walHaut(X[size_t(i0 + 1)], w(float(k0 + 1))), a), b); const auto ort = [&](float x_, float w_) { const V3 q = walHaut(x_, w_); const float ab = w_ > kPi ? kTau - w_ : w_; return q + aussen(x_, w_) * relief(x_, ab, q); };
		const float t = smooth(0, 1.2f, rand); const float xi = std::min(33.95f, x); V3 n = aussen(xi, ww); if (stufe < 2 && x < 33.8f) { const float e = .06f; V3 m = norm(cross(ort(x, ww + .008f) - ort(x, ww - .008f), ort(x + e, ww) - ort(x - e, ww)), n); if (dot(m, n) < 0) m = m * -1.f; n = norm(mix(n, m, t)); } v.push_back(punkt(mix(lin, ort(x, ww), t), n, x, ww));
	}
	{ const size_t n = cols.size(); for (size_t i = 0; i + 1 < rows.size(); ++i) for (size_t j = 0; j + 1 < n; ++j) M.quad(v[i * n + j], v[i * n + j + 1], v[(i + 1) * n + j + 1], v[(i + 1) * n + j]); }
	K.add(Mat::Leather, kLookHaut, M, kGew);
}
template <class F> Mesh blattNetz(int nu, int nv, F&& at, bool um) { // geschlossene Flaeche rundum, uv: laengs, Sehne
	Mesh M; for (int i = 0; i <= nu; ++i) for (int j = 0; j <= nv; ++j) { const V2 uv{float(i) / float(nu), .5f - .5f * std::cos(kTau * float(j) / float(nv))}; Vertex q; q.p = at(i, j % nv); q.u = uv.x; q.v = uv.y; q.c = {j < nv / 2 || j == nv ? 1.f : 0.f, 0, rausch({q.p.x * .4f, q.p.y * .4f}, 77), 1}; M.add(q); }
	for (int i = 0; i < nu; ++i) for (int j = 0; j < nv; ++j) { const uint32_t a = uint32_t(i * (nv + 1) + j), b = a + uint32_t(nv) + 1; if (um) M.quad(a, a + 1, b + 1, b); else M.quad(a, b, b + 1, a + 1); } M.smoothNormals(); return M;
}
void flossen(SkinMaker& K, int stufe) {
	const int f = stufe == 2 ? 2 : 1; for (int s : {-1, 1}) { Mesh M = blattNetz(kFlosseN / f, kFlosseRund / f, [&](int i, int j) { return walFlosse(s, flosseS(i * f), kTau * float(j * f) / float(kFlosseRund)); }, s < 0); for (Vertex& q : M.v) q.u = (std::fabs(q.p.y) - 7.4f) / 21.2f; K.add(Mat::Leather, kLookFlosse, M, kGew); }
	Mesh M = blattNetz(kFlukeN / f, kFlukeRund / f, [&](int i, int j) { return walFluke(-1 + 2 * float(i * f) / float(kFlukeN), kTau * float(j * f) / float(kFlukeRund)); }, false); for (Vertex& q : M.v) q.u = .15f + .85f * std::fabs(q.p.y) / 11.2f; K.add(Mat::Leather, kLookFlosse, M, kGew);
	if (stufe < 2) for (int s : {-1, 1}) { Mesh L = blattNetz(kLippeN, kLippeRund, [&](int i, int j) { return walLippe(s, float(i) / float(kLippeN), kTau * float(j) / float(kLippeRund)); }, s < 0); for (Vertex& q : L.v) { q.u = 0; q.v = q.p.x; q.c = {0, 0, .5f, 1}; } K.add(Mat::Leather, kLookHaut, L, kGew); }
	Mesh D; const uint32_t c = D.add({{kWalBlasloch.x, 0, walOben(kWalBlasloch.x, 0) + .03f}, {0, 0, 1}, 0, 0, {1, 1, 1, 1}}); for (int i = 0; i <= 20; ++i) { const float a = kTau * float(i) / 20, x = kWalBlasloch.x + 1.7f * std::cos(a), y = .58f * std::sin(a); D.add({{x, y, walOben(x, y) + .03f}, {0, 0, 1}, 1, 0, {1, 1, 1, 1}}); } for (uint32_t i = 1; i <= 20; ++i) D.tri(c, c + i, c + i + 1); K.add(Mat::Leather, kLookSchlund, D, kGew);
}
void augen(SkinMaker& K, int stufe) {
	for (int s = 0; s < 2; ++s) { const AugOrt& O = augOrt(s); const int nu = stufe ? 12 : 26, nv = stufe ? 8 : 16;
		{ Mesh M; for (int j = 0; j <= nv; ++j) for (int i = 0; i <= nu; ++i) { const float a = kPi * .72f * float(j) / float(nv), t = kTau * float(i) / float(nu); const V3 d{std::cos(a), std::sin(a) * std::cos(t), std::sin(a) * std::sin(t)}; const float r = a < 1.35f ? std::sin(a) / .80f : 1.6f; M.add({O.m + rot(O.q, d) * kAugR, rot(O.q, d), std::cos(t) * r, std::sin(t) * r, {.42f, .27f, .10f, 1}}); } for (int j = 0; j < nv; ++j) for (int i = 0; i < nu; ++i) { const uint32_t a = uint32_t(j * (nu + 1) + i), b = a + uint32_t(nu) + 1; M.quad(a, b, b + 1, a + 1); } K.add(Mat::Eye, kLookAuge, M, [&](size_t, const Vertex&) { return onBone(kAuge + s); }); }
		for (int u = 0; u < 2; ++u) { const int na = stufe ? 10 : 22, ne = stufe ? 4 : 8; Mesh M; const float R = kAugR * 1.07f; // Lider: Schalen ueber dem Apfel, mandelfoermiger Spalt
			for (int j = 0; j <= ne; ++j) for (int i = 0; i <= na; ++i) { const float az = kPi * .60f * (2 * float(i) / float(na) - 1), c = std::pow(std::max(0.f, std::cos(az * .90f)), .75f), spalt = (u ? -.50f : .52f) * c, e = mix(spalt, u ? -1.75f : 1.75f, float(j) / float(ne)), dick = j ? .03f + .05f * std::sin(float(j) * 1.7f) * (1 - float(j) / float(ne)) : 0.f; const V3 d{std::cos(e) * std::cos(az), std::cos(e) * std::sin(az), std::sin(e)}; M.add({O.m + rot(O.q, d) * (R + dick), rot(O.q, d), float(i) / float(na), float(j) / float(ne), {0, 0, .5f, .55f + .45f * float(j) / float(ne)}}); }
			for (int j = 0; j < ne; ++j) for (int i = 0; i < na; ++i) { const uint32_t a = uint32_t(j * (na + 1) + i), b = a + uint32_t(na) + 1; if (u) M.quad(a, b, b + 1, a + 1); else M.quad(a, a + 1, b + 1, b); } K.add(Mat::Leather, kLookLid, M, [&](size_t, const Vertex&) { return onBone((u ? kLidU : kLidO) + s); }); }
	}
}
// ------------------------------------------------------------------ Seepocken aus Kristall
struct Pocke { V3 p, n; float r; uint32_t s; };
const std::vector<Pocke>& pocken() {
	static const std::vector<Pocke> P = [] { std::vector<Pocke> v; Rng r(4711); const auto haut = [&](float x, float w, float g) { const V3 q = walHaut(x, w); const float a = std::fabs(wrapPi(w)); if (a < 1.0f && x < 24.5f && x > -24.f) return; if (dist(q, augOrt(0).e) < 1.7f || dist(q, augOrt(1).e) < 1.7f) return; const V3 n = aussen(x, w); v.push_back({q + n * ((a > 1.46f ? relief(x, a, q) : 0.f) - .03f), n, g, r.next()}); };
		const auto nest = [&](float x, float w, int n, float weit, float g) { for (int i = 0; i < n; ++i) { const float d = weit * std::sqrt(r.f()), a = r.range(0, kTau); haut(clampf(x + d * std::cos(a), -33.f, 33.2f), w + d * std::sin(a) / std::max(1.5f, walForm(x).b), g * r.range(.35f, 1.f) * (1.15f - .6f * d / weit)); } };
		for (int s : {-1, 1}) { const float f = float(s); nest(31.f, f * .95f, 20, 1.6f, .40f); nest(28.f, f * 1.25f, 18, 1.8f, .46f); nest(24.8f, f * 1.45f, 14, 1.4f, .34f); nest(29.5f, f * 1.95f, 16, 1.5f, .36f); nest(23.f, f * 2.25f, 12, 1.3f, .30f); nest(3.f, f * 1.7f, 12, 1.6f, .30f); nest(-9.f, f * 1.55f, 14, 1.8f, .34f); nest(-19.f, f * 1.35f, 14, 1.5f, .30f); nest(-28.f, f * 1.1f, 14, 1.5f, .28f); nest(-31.5f, f * 2.f, 8, 1.f, .22f); }
		for (int s : {-1, 1}) for (int i = 0; i < 44; ++i) { const float u = std::pow(r.f(), .8f) * .93f + .05f, w = r.range(-.75f, .75f) * r.f(); const V3 a = walFlosse(s, u, w < 0 ? w + kTau : w), m = walFlosse(s, u, kPi * .5f), n = norm(a - V3{m.x, a.y, walFlosse(s, u, 0).z}); v.push_back({a - n * .03f, n, r.range(.10f, .34f) * (1 - .4f * u), r.next()}); }
		return v; }(); return P;
}
void pockenNetz(SkinMaker& K, int stufe) {
	const int n = stufe ? 6 : 10; Mesh M; for (const Pocke& q : pocken()) { if (stufe == 1 && q.r < .16f) continue; V3 s, t; basis(q.n, s, t); Rng r(q.s); const float h = q.r * r.range(.60f, 1.05f), dreh = r.range(0, kTau); const V3 kipp = s * r.range(-.25f, .25f) + t * r.range(-.25f, .25f); const Col c{r.f(), r.f(), r.f(), 1}; const float ring[5][3] = {{1.32f, 0, 0}, {.96f, .42f, .45f}, {.60f, 1.f, 1.f}, {.47f, .84f, 1.25f}, {.0f, .50f, 1.6f}}; const uint32_t b = uint32_t(M.v.size());
		for (const auto& g : ring) for (int i = 0; i <= n; ++i) { const float a = dreh + kTau * float(i % n) / float(n), k = q.r * g[0] * (1 + .13f * (hash2(i % n, int(q.s & 1023), 3) - .5f) + .05f * ((i % n) & 1 ? 1.f : -1.f)); M.add({q.p + s * (std::cos(a) * k) + t * (std::sin(a) * k) + (q.n + kipp * g[1]) * (h * g[1]), {}, float(i), g[2], c}); }
		for (uint32_t j = 0; j < 4; ++j) for (uint32_t i = 0; i < uint32_t(n); ++i) { const uint32_t a = b + j * uint32_t(n + 1) + i, e = a + uint32_t(n) + 1; M.tri(a, a + 1, e + 1); if (j < 3) M.tri(a, e + 1, e); } }
	M.smoothNormals(false); // je Ecke eigene Punkte rundum: die Rippen bleiben scharf genug
	K.add(Mat::Crystal, kLookPocke, M, kGew);
}

// ------------------------------------------------------------------ Bewuchs
float ueber(float x, float y) { return walOben(x, y); }
bool frei(float x, float y, float r) { // Platz fuer Gras und Kissen: nicht im Haus, nicht auf dem Blasloch
	if (std::fabs(x - kWalHaus.x) < kWalHausHalb.x + .35f + r && y > kWalHaus.y - kWalHausHalb.y - .55f - r && y < kWalHaus.y + kWalHausHalb.y + .25f + r) return false; return len(V2{(x - kWalBlasloch.x) * .7f, y}) > 1.5f + r && len(V2{x - kWalMuschel.x, y - kWalMuschel.y}) > .75f + r;
}
void gras(SkinMaker& K, int stufe) {
	static const std::array<std::array<Mesh, 6>, 2> A = [] { // Bueschel aus gebogenen Halmen, jeder drei Dreiecke, in der Ferne eines
		std::array<std::array<Mesh, 6>, 2> a; const Col lo = hex(0x2c3a1e), hi[3] = {hex(0x7f8f48), hex(0xa29a58), hex(0x5f8350)}, bl[3] = {hex(0xe9e4f2), hex(0x9cc0e2), hex(0xf0d98a)};
		for (int fern = 0; fern < 2; ++fern) for (int i = 0; i < 6; ++i) { Mesh& M = a[size_t(fern)][size_t(i)]; Rng r(uint32_t(300 + i * 17)); const int n = fern ? 5 : i < 3 ? 13 : 9; const float hoch = i % 3 == 1 ? .42f : .28f;
			for (int k = 0; k < n; ++k) { const float w = r.range(0, kTau), d = .13f * std::sqrt(r.f()), h = hoch * r.range(.55f, 1.15f), b = r.range(.007f, .012f) * (fern ? 2.2f : 1.f), q = r.range(0, kTau); const V3 f{std::cos(w) * d, std::sin(w) * d, 0}, s{std::cos(q) * b, std::sin(q) * b, 0}, l = V3{std::cos(w) * .5f - .45f, std::sin(w) * .5f, 0} * (h * r.range(.4f, .9f)), nn = norm(V3{-s.y, s.x, 0} * (1 / b) * .35f + V3{0, 0, 1}); Col c0 = lo, c2 = hi[i % 3] * r.range(.8f, 1.15f), c1 = mix(lo, c2, .6f); c0.a = 0; c1.a = .4f; c2.a = 1;
				const uint32_t e = uint32_t(M.v.size()); M.add({f - s, nn, 0, 0, c0}); M.add({f + s, nn, 1, 0, c0}); if (!fern) { M.add({f - s * .75f + l * .3f + V3{0, 0, h * .58f}, nn, 0, .55f, c1}); M.add({f + s * .75f + l * .3f + V3{0, 0, h * .58f}, nn, 1, .55f, c1}); } const uint32_t t = M.add({f + l + V3{0, 0, h * .94f}, nn, .5f, 1, c2}); if (fern) M.tri(e, e + 1, t); else { M.quad(e, e + 1, e + 3, e + 2); M.tri(e + 2, e + 3, t); }
				if (!fern && i >= 3 && k < 3) { Col g = bl[i % 3]; g.a = 1; const V3 o = f + l + V3{0, 0, h * .96f}; for (int j = 0; j < 5; ++j) { const float u = kTau * float(j) / 5 + q; const V3 x{std::cos(u), std::sin(u), .25f}, y{-std::sin(u), std::cos(u), 0}; const uint32_t z = M.add({o, {0, 0, 1}, .5f, 1, g * .7f}); M.add({o + x * .020f + y * .010f, {0, 0, 1}, .5f, 1, g}); M.add({o + x * .020f - y * .010f, {0, 0, 1}, .5f, 1, g}); M.tri(z, z + 2, z + 1); } } } }
		return a; }(); const auto& T = A[stufe ? 1 : 0];
	Rng r(2024); Mesh M; const int N = stufe ? 1500 : 4300; for (int i = 0; i < N; ++i) { const float x = r.range(-31.f, 25.5f), y = r.range(-1.f, 1.f) * walForm(x).b * .93f, wahl = r.f(), dreh = r.range(0, kTau), g = r.range(.75f, 1.25f); const float m = bewuchs(x, y), u = pfad(x, y); if (!frei(x, y, .05f) || wahl > (m - .30f) * 1.5f * (1 - .93f * u) + (m > .5f ? .10f * (1 - u) : 0.f)) continue; const int art = r.f() < .16f + .3f * rausch({x * .4f, y * .4f}, 55) - .15f ? 3 + int(r.next() % 3) : int(r.next() % 3); M.append(T[size_t(art)], {{x, y, ueber(x, y) - .02f}, qYaw(dreh)}, g * (stufe ? 1.7f : 1.f) * (.55f + .6f * m) * (1 - .4f * u)); }
	K.add(Mat::Grass, 0, M, kGew);
}
void laub(Geo& g, int stufe) { // Kronen: vom Fahrtwind nach hinten gekaemmt, flach wie Schirme
	Kit k(g, {}, 5150); k.collide = false; int nr = 0; for (const WalBaum& t : walBaeume()) { Rng r(uint32_t(900 + nr * 31)); const Col blatt = hex(nr % 3 == 0 ? 0x6e8b48 : nr % 3 == 1 ? 0x889246 : 0x5b7f56); ++nr; const auto stamm = [&](float u) { return V3{t.x, t.y, ueber(t.x, t.y) - .25f} + V3{-t.h * .42f * u * u + .10f * std::sin(u * 5 + t.dreh), .16f * std::sin(u * 4 + t.dreh * 2) * u, t.h * u * (1 - .10f * u)}; };
		const int na = 9; for (int a = 0; a < na; ++a) { const float u = .50f + .50f * float(a) / float(na - 1), l = t.h * r.range(.20f, .34f) * (1.12f - .35f * u); const float w = t.dreh + 2.4f * float(a); const V3 o = stamm(u), d = norm(V3{std::cos(w) * .75f - .75f, std::sin(w), .18f + .25f * r.f()}), m = o + d * (l * .55f) + V3{0, 0, l * .10f}, e = o + d * l + V3{-.10f * l, 0, l * .06f}; if (stufe < 2) k.path(Mat::Bark, {o, m, e}, .018f + .011f * t.h * (1.3f - u), 6, hex(0x7c7062), .008f);
			const int nb = stufe == 0 ? 30 : stufe == 1 ? 15 : 7; const float gross = stufe == 0 ? 1.f : stufe == 1 ? 1.35f : 1.9f; for (int i = 0; i < nb; ++i) { const float q = r.f(); const V3 off{r.range(-1, 1), r.range(-1, 1), r.range(-1, 1)}; const V3 c = mix(m, e, .15f + 1.0f * q) + V3{off.x * .34f, off.y * .34f, off.z * .13f} * (t.h * .30f); const V3 n = norm(V3{off.x * .5f - .15f, off.y * .5f, 1.f + .4f * off.z}); const V3 ux = norm(cross(n, V3{r.range(-1, 1), r.range(-1, 1), .2f})), uy = norm(cross(n, ux) + V3{-.35f, 0, 0}); const float s = r.range(.10f, .17f) * gross * (.7f + .11f * t.h); Col f = mix(blatt * .55f, mix(blatt, hex(0xe8dc8c), .25f), sat(.5f + .5f * off.z)); f = f * r.range(.85f, 1.15f); f.a = .5f; card(k.g[Mat::Foliage], c - uy * s, ux * s, uy * (2 * s), n, f, f); } } }
}
void kleinzeug(Geo& g, Geo& laub, int stufe) { // Moospolster, Straeucher, Flechtwerk aus Ranken an den Flanken
	Kit k(g, {}, 7373); k.collide = false; Rng r(88); int n = 0; for (int i = 0; i < 400 && n < (stufe ? 14 : 34); ++i) { const float x = r.range(-24.f, 19.f), y = r.range(-.82f, .82f) * walForm(x).b, s = r.range(.22f, .62f); if (!frei(x, y, s) || pfad(x, y) > .05f || bewuchs(x, y) < .55f) continue; ++n; Kit q = k.sub({x, y, ueber(x, y) - s * .10f}, r.range(0, kTau)); rock(q, {}, {s * 1.15f, s, s * .42f}, uint32_t(i), Mat::Foliage); Mesh& M = g[Mat::Foliage]; for (size_t e = M.v.size() - 150; e < M.v.size(); ++e) M.v[e].c = hex(n % 3 ? 0x5e7034 : 0x7c8242); }
	if (stufe < 2) { static const Geo B[3] = {bush(61, hex(0x55703a), hex(0x7f8f4a), 1), bush(62, hex(0x6a7638), hex(0x96904a), 1), bush(63, hex(0x4a6a46), hex(0x6f8a58), 1)}; int m = 0; for (int i = 0; i < 300 && m < 13; ++i) { const float x = r.range(-20.f, 17.f), y = r.range(-.80f, .80f) * walForm(x).b, s = r.range(.40f, .85f); if (!frei(x, y, s * .8f) || pfad(x, y) > .02f || bewuchs(x, y) < .6f || std::fabs(y) < 1.8f) continue; laub[Mat::Foliage].append(B[size_t(m % 3)][Mat::Foliage], {{x, y, ueber(x, y) - .05f}, qYaw(r.range(0, kTau))}, s); ++m; } }
}
void ranken(SkinMaker& K, int stufe) { // haengendes Moos und Wurzeln ueber den Rand des Rueckens
	Mesh M; Rng r(1717); const int N = stufe ? 90 : 230; for (int i = 0; i < N; ++i) { const float x = r.range(-22.f, 17.f), s = r.f() < .5f ? -1.f : 1.f, a0 = r.range(.92f, 1.22f), L = r.range(.08f, .30f), b = r.range(.22f, .55f), schief = r.range(-.25f, .1f), saat = r.f(); if (bewuchs(x, .74f * walForm(x).b) < .25f) continue; const int n = 6; const uint32_t v0 = uint32_t(M.v.size());
		for (int j = 0; j <= n; ++j) { const float t = float(j) / float(n), w = s * (a0 + L * t); const V3 o = aussen(x + schief * t, w), p = walHaut(x + schief * t, w) + o * (.03f + .07f * std::sin(t * 2.6f)); const float h = b * (1 - .15f * t); for (float q : {-1.f, 1.f}) M.add({p + V3{q * h, 0, 0}, norm(o + V3{0, 0, .4f}), q, t, {saat, r.f(), .5f, t}}); } for (uint32_t j = 0; j < uint32_t(n); ++j) M.quad(v0 + j * 2, v0 + j * 2 + 1, v0 + j * 2 + 3, v0 + j * 2 + 2); }
	K.add(Mat::Foliage, kLookRanke, M, kGew);
}
void wimpel(SkinMaker& K, int stufe) { // der alte Wimpel am Mast, das einzige Rot
	const V3 f{kWalMast.x, kWalMast.y, walOben(kWalMast.x, kWalMast.y)}; Mesh M; const int n = stufe ? 8 : 22, m = stufe ? 1 : 4; for (int i = 0; i <= n; ++i) for (int j = 0; j <= m; ++j) { const float u = float(i) / float(n), v = float(j) / float(m), h = mix(.30f, .10f, u); M.add({f + V3{-.25f - .02f - 2.7f * u, 0, 4.30f - .22f * u + h * (1 - 2 * v)}, {0, 1, 0}, u, v, {.56f, .062f, .026f, u}}); } for (int i = 0; i < n; ++i) for (int j = 0; j < m; ++j) { const uint32_t a = uint32_t(i * (m + 1) + j), b = a + uint32_t(m) + 1; M.quad(a, b, b + 1, a + 1); } K.add(Mat::Cloth, kLookWimpel, M, kGew);
}
// Grosse Muschel: zwei gerippte Schalen am Schloss, gewellter Rand
constexpr float kMuschelMass = .82f; V3 schloss() { const float x = kWalMuschel.x - .50f; return {x, kWalMuschel.y, walOben(x, kWalMuschel.y) + .33f}; }
constexpr float kMuschelHang = .17f; // so steil steigt der Schwanzstiel dort an, die Schale liegt darauf
void muschel(SkinMaker& K, int stufe) {
	const V3 S = schloss(); const int nu = stufe ? 24 : 60, nv = stufe ? 5 : 12; for (int ob = 0; ob < 2; ++ob) for (int in = 0; in < 2; ++in) { Mesh M; for (int j = 0; j <= nv; ++j) for (int i = 0; i <= nu; ++i) { const float f = 2 * float(i) / float(nu) - 1, v = float(j) / float(nv), ph = f * 1.45f, r = kMuschelMass * v * (1.22f - .30f * f * f) * (1 + .03f * v * std::cos(ph * 8)), rip = .030f * v * std::cos(ph * 16.f), wel = .10f * std::pow(v, 3.f) * std::sin(ph * 8.f), wo = .33f * kMuschelMass * std::pow(std::max(0.f, std::sin(kPi * std::min(1.f, .003f + .997f * v))), .6f); const float z = (ob ? 1.f : -1.f) * (wo + rip - (in ? .035f * std::sin(kPi * v) : 0.f)) + wel; M.add({S + rot(qPitch(kMuschelHang), {r * std::cos(ph), r * std::sin(ph), z}), {}, ph, v, {.5f + .5f * std::cos(ph * 16), 0, 0, 1}}); }
		for (int j = 0; j < nv; ++j) for (int i = 0; i < nu; ++i) { const uint32_t a = uint32_t(j * (nu + 1) + i), b = a + uint32_t(nu) + 1; if (ob != in) M.quad(a, b, b + 1, a + 1); else M.quad(a, a + 1, b + 1, b); } M.smoothNormals(); K.add(Mat::Marble, in ? kLookPerlmutt : kLookSchale, M, [&](size_t, const Vertex&) { return ob ? onBone(kDeckel) : gew({kWalMuschel.x, 0, 0}); }); }
	Mesh H; const int hu = stufe ? 8 : 16, hv = stufe ? 4 : 8; for (int j = 0; j <= hv; ++j) for (int i = 0; i <= hu; ++i) { const float la = kPi * (float(j) / float(hv) - .5f), lo = kTau * float(i) / float(hu), c = std::cos(la); H.add({S + rot(qPitch(kMuschelHang), {-.03f + .085f * c * std::cos(lo), .27f * c * std::sin(lo), .075f * std::sin(la)}), {}, lo, .3f, {.5f, 0, 0, 1}}); } // das Schloss haelt beide Schalen
	for (int j = 0; j < hv; ++j) for (int i = 0; i < hu; ++i) { const uint32_t a = uint32_t(j * (hu + 1) + i), b = a + uint32_t(hu) + 1; H.quad(a, a + 1, b + 1, b); } H.smoothNormals(); K.add(Mat::Marble, kLookSchale, H, [&](size_t, const Vertex&) { return gew({kWalMuschel.x, 0, 0}); });
	Geo g; Kit k(g, {}, 3); k.collide = false; k.sphere(Mat::Glow, S + V3{.52f, 0, -.05f}, {.105f, .105f, .105f}, stufe ? 10 : 22, hex(0xf2ecff)); K.add(g, kLookPerle, [&](size_t, const Vertex&) { return onBone(kPerle); });
}
void fern(Geo& g) { Kit k = Kit(g, {}, 1).sub(kWalHaus); k.collide = false; k.box(Mat::Planks, {0, kWalHausHalb.y - .1f, 1.f}, {kWalHausHalb.x, .08f, 1.f}, hex(0x8b7f6e)); for (float s : {-1.f, 1.f}) k.box(Mat::Planks, {s * kWalHausHalb.x, 0, .8f}, {.08f, kWalHausHalb.y, .8f}, hex(0x7b7060)); }
} // namespace

const std::shared_ptr<const SkinMesh>& walLeib() {
	static const std::shared_ptr<const SkinMesh> M = [] { SkinMaker K("wal", "wal"); rumpfKnochen(K); for (int s = 0; s < 2; ++s) K.bone(s ? "auge.r" : "auge.l", 0, {augOrt(s).m, augOrt(s).q}); for (int u = 0; u < 2; ++u) for (int s = 0; s < 2; ++s) K.bone(std::string(u ? "lid.u" : "lid.o") + (s ? ".r" : ".l"), 0, {augOrt(s).m, augOrt(s).q});
		int st = 0; for (float bis : {62.f, 165.f, 1e9f}) { K.stage(bis); rumpf(K, st); flossen(K, st); augen(K, st); if (st < 2) pockenNetz(K, st); ++st; } return K.done(); }(); return M;
}
const std::shared_ptr<const SkinMesh>& walBewuchs() {
	static const std::shared_ptr<const SkinMesh> M = [] { SkinMaker K("walbau", "walbau"); rumpfKnochen(K); K.bone("deckel", 0, {schloss(), {}}); K.bone("perle", 0, {schloss() + V3{.52f, 0, -.05f}, {}}); const WalBau& B = walBau();
		int st = 0; for (float bis : {58.f, 160.f, 1e9f}) { K.stage(bis); Geo g; if (st < 2) K.add(B.fest, 0, kGew); else fern(g); K.add(B.moos, 0, kGew); Geo l; laub(l, st); kleinzeug(g, l, st); K.add(Mat::Bark, 0, l[Mat::Bark], kGew); K.add(Mat::Foliage, kLookLaub, l[Mat::Foliage], kGew); K.add(g, 0, kGew); if (st < 2) { gras(K, st); ranken(K, st); wimpel(K, st); muschel(K, st); } ++st; } return K.done(); }(); return M;
}
V3 walAuge(int s) { return augOrt(s).m; }

void walPose(const FahrtLage& l, const WalRegung& r, BodyCall& A, BodyCall& B) {
	const Xf& X = l.x; const auto fest = [&](const SkinMesh& m, std::vector<Xf>& p) { p.clear(); for (size_t k = 0; k < m.bones.size(); ++k) { const float h = k >= 1 && k <= 4 ? l.schwanz[k] : k >= 5 && k <= 8 ? l.flosse[k - 4] : 0.f; const Xf& q = m.bones[k].rest; p.push_back({X.at(q.p + V3{0, 0, h}), (X.q * q.q).normalized()}); } };
	A.mesh = walLeib(); fest(*A.mesh, A.pose); for (int s = 0; s < 2; ++s) { const AugOrt& O = augOrt(s); V3 d = len2(r.blick[s]) > .01f ? rot(O.q.inv(), norm(r.blick[s])) : V3{1, 0, 0}; const float a = clampf(std::atan2(d.y, d.x), -.42f, .42f), b = clampf(std::atan2(d.z, len(V2{d.x, d.y})), -.34f, .30f); A.pose[size_t(kAuge + s)].q = (X.q * O.q * qYaw(a) * qPitch(b)).normalized(); A.pose[size_t(kLidO + s)].q = (X.q * O.q * qPitch(clampf(b * .55f - r.lid[s] * .62f, -.75f, .3f))).normalized(); A.pose[size_t(kLidU + s)].q = (X.q * O.q * qPitch(clampf(b * .25f + r.lid[s] * .42f, -.2f, .55f))).normalized(); }
	A.f.arg[0] = r.nacht; A.f.arg[1] = r.atem; A.f.arg[2] = r.gesang; A.f.arg[3] = r.nass; A.key = 0x57414c01u;
	B.mesh = walBewuchs(); fest(*B.mesh, B.pose); const FahrtLage& L = l; const float h = Fahrt::hub(L, {kWalMuschel.x, 0, 0}); B.pose[kDeckel] = {X.at(schloss() + V3{0, 0, h}), (X.q * qPitch(1.02f * r.muschel)).normalized()}; B.pose[kPerle].p = X.at(schloss() + V3{.52f, 0, -.05f + h}); B.scale.assign(B.pose.size(), {1, 1, 1}); if (!r.perle) B.scale[kPerle] = V3{.001f, .001f, .001f};
	B.f.arg[0] = r.nacht; B.f.arg[1] = r.atem; B.f.arg[2] = r.gesang; B.f.arg[3] = r.nass; B.key = 0x57414c02u;
}
} // namespace aether
