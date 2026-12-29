#include "WalBau.h"
#include "Aether/Collision.h"
#include "Arch.h"

namespace aether {
// ------------------------------------------------------------------ Teilung der Haut
const std::vector<float>& walSpanten() { static const std::vector<float> x = [] { std::vector<float> v; for (float q : {34.f, 33.9f, 33.6f, 33.1f, 32.4f, 31.5f, 30.5f}) v.push_back(q); for (int i = 0; i <= 63; ++i) v.push_back(29.f - float(i)); return v; }(); return x; }
float flosseS(int i) { static const float y[kFlosseN + 1] = {7.4f, 8.6f, 9.7f, 10.8f, 11.9f, 13.f, 14.2f, 15.5f, 16.8f, 18.f, 19.2f, 20.5f, 21.8f, 23.f, 24.3f, 25.6f, 26.8f, 27.9f, 28.55f}; return (y[i] - 7.4f) / 21.2f; }
V3 walLippe(int seite, float s, float w) { const float b = std::sin(s * kPi), r = .10f + .30f * std::sqrt(std::max(0.f, b)), x = kWalBlasloch.x + 1.75f * std::cos(s * kPi) * 1.f, y = float(seite) * (.10f + .52f * b); const float c = std::cos(w), t = std::sin(w); return {x, y + float(seite) * r * .85f * c, walOben(x, y) - .06f + r * .95f * t}; }

const std::vector<WalBaum>& walBaeume() { static const std::vector<WalBaum> b = {{9.6f, 4.3f, 3.6f, .4f}, {12.f, 1.9f, 2.5f, 2.1f}, {5.2f, -4.5f, 4.1f, 1.3f}, {-7.6f, -4.1f, 3.4f, 3.2f}, {-10.4f, 2.7f, 2.9f, 5.f}, {8.2f, -3.2f, 2.1f, 4.1f}, {-13.8f, -1.5f, 2.2f, .9f}}; return b; }

// ------------------------------------------------------------------ Aufbauten
static float auf(float x, float y) { return walOben(x, y); }
static void haus(Kit k0, Kit gruen) { // Holz ist grau vom Wind, die Pfosten sind krumm gewachsen, auf dem Dach steht Moos
	Kit k = k0.sub(kWalHaus), m = gruen.sub(kWalHaus); const float X = kWalHausHalb.x, Y = kWalHausHalb.y; const Col grau = hex(0x8b7f6e), dunkel = hex(0x5f5346), hell = hex(0xa29079); const auto still = [&](auto&& f) { const bool c = k.collide; k.collide = false; f(); k.collide = c; };
	for (int i = 0; i < 9; ++i) { const float y = -Y + .211f * (2 * float(i) + 1); k.box(Mat::Planks, {k.rng.range(-.03f, .03f), y, -.035f}, {X + .06f, .203f, .035f}, k.vary(grau, .12f), .010f); }
	for (float x : {-X + .15f, 0.f, X - .15f}) { k.beam(Mat::Timber, {x, -Y, -.14f}, {x, Y, -.14f}, .13f, .14f, k.vary(dunkel, .08f)); still([&] { for (float y : {-Y + .1f, Y - .1f}) { const float z = auf(kWalHaus.x + x, kWalHaus.y + y) - kWalHaus.z - .5f; k.tube(Mat::Log, {x, y, z}, {x, y, -.08f}, .10f, .09f, 8, k.vary(dunkel, .1f)); } }); } // Stuempfe bis in die Haut
	k.box(Mat::Planks, {0, -Y - .30f, -.20f}, {.95f, .25f, .05f}, k.vary(hell, .08f), .015f); still([&] { for (float x : {-.7f, .7f}) k.box(Mat::Timber, {x, -Y - .30f, -.36f}, {.06f, .2f, .14f}, k.vary(dunkel, .1f), .01f); });
	const float hv = 2.18f, hh = 2.18f, first = 3.05f; // Traufe vorn und hinten, First
	const auto pfosten = [&](float x, float y, float h) { const float bx = k.rng.range(-.05f, .05f), by = k.rng.range(-.04f, .04f); std::vector<V3> p{{x, y, -.3f}, {x + bx, y + by, h * .35f}, {x - bx * .6f, y + by, h * .7f}, {x, y, h}}; still([&] { k.path(Mat::Log, p, .085f, 9, k.vary(dunkel, .12f), .072f); }); k.colBox({x, y, h * .5f}, {.075f, .075f, h * .5f}, Mat::Timber); };
	for (float x : {-X + .08f, X - .08f}) { pfosten(x, -Y + .08f, hv); pfosten(x, Y - .08f, hh); pfosten(x, 0, first - .08f); } for (float x : {-1.12f, 1.12f}) pfosten(x, -Y + .08f, hv); 
	for (float y : {-Y + .08f, Y - .08f}) k.beam(Mat::Timber, {-X - .35f, y, hv + .05f}, {X + .35f, y, hv + .05f}, .13f, .13f, k.vary(dunkel, .08f), .02f); k.beam(Mat::Timber, {-X - .35f, 0, first}, {X + .35f, 0, first}, .13f, .15f, k.vary(dunkel, .08f), .02f);
	// Waende: hinten Bretter mit einem breiten Fenster, seitlich halbhoch, vorn Flechtwerk neben dem Eingang
	const auto wand = [&](V3 a, V3 b, float z0, float z1) { const V3 d = norm(b - a); const float L = len(b - a); const int n = std::max(1, int(L / .19f)); still([&] { for (int i = 0; i < n; ++i) { const float t = (float(i) + .5f) / float(n); k.box(Mat::Planks, mix(a, b, t) + V3{0, 0, (z0 + z1) * .5f + k.rng.range(-.02f, .02f)}, {L / float(n) * .5f - .006f, .018f, (z1 - z0) * .5f}, k.vary(grau, .16f), .006f, lookQuat(d)); } }); k.colBox((a + b) * .5f + V3{0, 0, (z0 + z1) * .5f}, {L * .5f, .03f, (z1 - z0) * .5f}, Mat::Planks, lookQuat(d)); };
	const float yb = Y - .04f; wand({-X, yb, 0}, {X, yb, 0}, 0, .92f); wand({-X, yb, 0}, {-1.55f, yb, 0}, .92f, hh); wand({1.25f, yb, 0}, {X, yb, 0}, .92f, hh); wand({-1.55f, yb, 0}, {1.25f, yb, 0}, 1.92f, hh); // Fenster 2,8 m breit
	still([&] { k.box(Mat::Timber, {-.15f, yb - .05f, .95f}, {1.46f, .10f, .025f}, k.vary(hell, .05f), .01f); for (float x : {-1.55f, -.15f, 1.25f}) k.box(Mat::Timber, {x, yb, 1.43f}, {.03f, .035f, .5f}, k.vary(dunkel, .08f), .008f); });
	for (float s : {-1.f, 1.f}) { const float x = s * (X - .04f); wand({x, -Y, 0}, {x, Y, 0}, 0, s < 0 ? 1.95f : 1.02f); k.beam(Mat::Timber, {x, -Y, s < 0 ? 1.98f : 1.05f}, {x, Y, s < 0 ? 1.98f : 1.05f}, .09f, .06f, k.vary(hell, .06f), .012f); }
	for (float s : {-1.f, 1.f}) { const float a = s * 1.16f, b = s * (X - .1f), y = -Y + .08f; still([&] { for (int i = 0; i < 6; ++i) { const float x = mix(a, b, (float(i) + .5f) / 6.f); k.tube(Mat::Log, {x, y, -.05f}, {x + k.rng.range(-.02f, .02f), y, .98f}, .016f, .013f, 6, k.vary(dunkel, .15f)); } for (int r = 0; r < 13; ++r) { std::vector<V3> p; for (int i = 0; i <= 12; ++i) p.push_back({mix(a, b, float(i) / 12.f), y + ((i + r) & 1 ? .022f : -.022f), .06f + .07f * float(r) + k.rng.range(-.008f, .008f)}); k.path(Mat::Log, p, .017f, 5, k.vary(hex(0x9a8462), .2f)); } }); k.colBox({(a + b) * .5f, y, .48f}, {std::fabs(b - a) * .5f, .035f, .48f}, Mat::Planks); }
	// Dach: Bretter unten, darauf dicke Moospolster
	for (float s : {-1.f, 1.f}) { const V3 o{0, 0, first + .10f}, u{0, s * (Y + .55f), hv - .16f}, d = norm(u - o), n = norm(V3{0, s * -d.z, std::fabs(d.y)}); const float L = len(u - o); const Quat q = lookQuat({1, 0, 0}, n); 
		still([&] { for (int i = 0; i < 8; ++i) k.box(Mat::Planks, mix(o, u, (float(i) + .5f) / 8.f), {X + .5f, L / 16.f + .012f, .022f}, k.vary(grau, .14f), .006f, q); for (float x : {-2.45f, -.8f, .8f, 2.45f}) k.beam(Mat::Timber, o - n * .07f + V3{x, 0, 0}, u - n * .07f + V3{x, 0, 0}, .08f, .10f, k.vary(dunkel, .08f), .012f, n); });
		k.colBox((o + u) * .5f + n * .05f, {X + .5f, L * .5f, .08f}, Mat::Planks, q); const bool c = m.collide; m.collide = false;
		const int nx = 26, ny = 11; Mesh& M = m.g[Mat::Foliage]; const uint32_t b0 = uint32_t(M.v.size()); for (int j = 0; j <= ny; ++j) for (int i = 0; i <= nx; ++i) { const float a = float(i) / float(nx), b = float(j) / float(ny), rand = std::min(1.f, 5 * std::min({a, 1 - a, 1 - b + .02f})), x = mix(-X - .56f, X + .56f, a); const float h = (.05f + .11f * std::sqrt(std::max(0.f, rand)) + .035f * std::sin(x * 3.1f + b * 5 * s) * std::sin(b * 9 + x)); V3 p = mix(o + V3{0, 0, .03f}, u + d * .06f, b) + V3{x, 0, 0} + n * (rand > .15f ? h : -.03f); M.add({m.xf.at(p), m.xf.dir(n), x, b * L, m.vary(hex(0x6d8a3e), .10f)}); }
		for (uint32_t j = 0; j < uint32_t(ny); ++j) for (uint32_t i = 0; i < uint32_t(nx); ++i) { const uint32_t e = b0 + j * uint32_t(nx + 1) + i; if (s > 0) M.quad(e, e + 1, e + uint32_t(nx) + 2, e + uint32_t(nx) + 1); else M.quad(e, e + uint32_t(nx) + 1, e + uint32_t(nx) + 2, e + 1); } m.collide = c; }
	// Einrichtung: Bank unter dem Fenster, Tisch mit Laterne, Regal, Matte, Kraeuter
	const V3 bank = kWalBank - kWalHaus, lampe = kWalLampe - kWalHaus; Arch::bench(k, {bank.x, bank.y + .16f, 0}, 1.05f, .20f, hell); Arch::table(k, {lampe.x, lampe.y, 0}, .46f, .34f, lampe.z, hell);
	Arch::shelf(k, {-X + .30f, .55f, 0}, kPi * .5f, .72f, 1.7f, 4, grau); still([&] { const uint32_t f[] = {0x8a5a3c, 0x6b7f86, 0xb59468, 0x54664a}; for (int r = 0; r < 3; ++r) for (int i = 0; i < 3; ++i) if ((r + i) % 4 != 3) Arch::pot(k, {-X + .30f, .15f + .38f * float(i) + k.rng.range(-.04f, .04f), .48f + .49f * float(r) - .20f}, k.rng.range(.07f, .11f), k.rng.range(.14f, .22f), k.vary(hex(f[(r * 2 + i) % 4]), .1f)); });
	Arch::rug(k, {-.1f, -.25f, 0}, 1.0f, .62f, hex(0x6f7f74), hex(0xc9b98f)); still([&] { for (int i = 0; i < 6; ++i) { const float x = .9f + .24f * float(i); k.tube(Mat::Rope, {x, -.02f, first - .1f}, {x, -.02f, first - .36f}, .006f, .006f, 5, hex(0xa8946c)); for (int j = 0; j < 9; ++j) { const float a = float(j) * 2.4f; k.tube(Mat::Log, {x, -.02f, first - .34f}, {x + std::cos(a) * .055f, -.02f + std::sin(a) * .055f, first - .62f + .02f * float(j % 3)}, .005f, .011f, 5, k.vary(hex(i & 1 ? 0x8f8a5a : 0x9c7f94), .15f)); } } });
	still([&] { // Laterne: vier Staebe, ein Licht, ein Dach
		const V3 p = lampe; const Col e = hex(0x3a3532); k.box(Mat::Iron, p + V3{0, 0, .015f}, {.10f, .10f, .015f}, e, .005f); for (float x : {-1.f, 1.f}) for (float y : {-1.f, 1.f}) k.box(Mat::Iron, p + V3{x * .082f, y * .082f, .17f}, {.008f, .008f, .15f}, e); k.lathe(Mat::Iron, p + V3{0, 0, .31f}, {{.135f, 0}, {.125f, .018f}, {.05f, .085f}, {.02f, .11f}, {0, .112f}}, 14, e); k.lathe(Mat::Glow, p + V3{0, 0, .03f}, {{0, 0}, {.045f, .01f}, {.052f, .09f}, {.035f, .17f}, {0, .21f}}, 12, hex(0xffc06a)); k.path(Mat::Iron, {p + V3{-.05f, 0, .40f}, p + V3{-.03f, 0, .46f}, p + V3{.03f, 0, .46f}, p + V3{.05f, 0, .40f}}, .006f, 5, e); });
}
const WalBau& walBau() {
	static const WalBau B = [] {
		WalBau b; Kit k(b.fest, {}, 9091), m(b.moos, {}, 9092), l(b.blatt, {}, 9093), s(b.muschel, {}, 9094); for (Kit* q : {&k, &m, &l, &s}) q->flags = kTriMoving | kTriFahrt; haus(k, m);
		for (const WalBaum& t : walBaeume()) { const float z = auf(t.x, t.y); const V3 fuss{t.x, t.y, z - .25f}; std::vector<V3> p; const int n = 7; for (int i = 0; i <= n; ++i) { const float u = float(i) / float(n); p.push_back(fuss + V3{-t.h * .42f * u * u + .10f * std::sin(u * 5 + t.dreh), .16f * std::sin(u * 4 + t.dreh * 2) * u, t.h * u * (1 - .10f * u)}); } // der Fahrtwind hat sie gebogen
			const bool c = k.collide; k.collide = false; k.path(Mat::Bark, p, .05f + .032f * t.h, 9, k.vary(hex(0x8a7c6c), .10f), .03f); k.collide = c; for (int i = 0; i < 4; ++i) { const V3 a = p[size_t(i)], e = p[size_t(i + 1)]; k.colBox((a + e) * .5f, {len(e - a) * .5f, .045f + .022f * t.h, .045f + .022f * t.h}, Mat::Bark, lookQuat(norm(e - a))); } }
		{ const V3 f{kWalTafel.x, kWalTafel.y, auf(kWalTafel.x, kWalTafel.y)}; Kit t = k.sub(f, -.5f); for (float x : {-.38f, .38f}) t.box(Mat::Timber, {x, 0, .42f}, {.045f, .045f, .62f}, t.vary(hex(0x5f5346), .1f), .012f); t.box(Mat::Planks, {0, 0, .86f}, {.50f, .03f, .24f}, t.vary(hex(0xa29079), .06f), .012f); } // Tafel der Gaertner
		{ const V3 f{kWalMast.x, kWalMast.y, auf(kWalMast.x, kWalMast.y)}; k.tube(Mat::Log, f - V3{0, 0, .5f}, f + V3{-.25f, 0, 4.6f}, .075f, .04f, 9, hex(0x7a6c5a)); }
		return b;
	}(); return B;
}

// ------------------------------------------------------------------ Das feste Netz
const Fahrt& walGrund() {
	static const Fahrt F = [] {
		std::vector<Tri> t; const uint8_t mat = uint8_t(Mat::Leather), fl = kTriMoving | kTriFahrt; const auto netz = [&](int nu, int nv, auto&& at, bool um) { for (int i = 0; i < nu; ++i) for (int j = 0; j < nv; ++j) { V3 a = at(i, j), b = at(i + 1, j), c = at(i + 1, j + 1), d = at(i, j + 1); if (um) std::swap(b, d); for (const auto& q : {Tri{a, b, c, mat, fl}, Tri{a, c, d, mat, fl}}) if (len2(cross(q.b - q.a, q.c - q.a)) > 1e-10f) t.push_back(q); } };
		const auto& X = walSpanten(); netz(int(X.size()) - 1, kWalRund, [&](int i, int j) { return walHaut(X[size_t(i)], kTau * float(j % kWalRund) / float(kWalRund)); }, false);
		for (int s : {-1, 1}) { netz(kFlosseN, kFlosseRund, [&](int i, int j) { return walFlosse(s, flosseS(i), kTau * float(j % kFlosseRund) / float(kFlosseRund)); }, s < 0); netz(kLippeN, kLippeRund, [&](int i, int j) { return walLippe(s, float(i) / float(kLippeN), kTau * float(j % kLippeRund) / float(kLippeRund)); }, s < 0); }
		netz(kFlukeN, kFlukeRund, [&](int i, int j) { return walFluke(-1 + 2 * float(i) / float(kFlukeN), kTau * float(j % kFlukeRund) / float(kFlukeRund)); }, false);
		const WalBau& B = walBau(); for (const Geo* g : {&B.fest, &B.moos, &B.blatt, &B.muschel}) t.insert(t.end(), g->col.begin(), g->col.end());
		Fahrt f; f.lo = f.hi = t[0].a; for (const Tri& q : t) for (V3 p : {q.a, q.b, q.c}) { f.lo = vmin(f.lo, p); f.hi = vmax(f.hi, p); } auto c = std::make_shared<Collision>(); c->build(nullptr, std::move(t)); f.c = std::move(c); return f;
	}(); return F;
}
} // namespace aether
