// Die Vorlagen des Tals, von Elysara und Sturmreich: Laerche, Ahorn, Strauch, Grasbueschel. Standorte und Nummern stehen in World.cpp, Isles.cpp, Sturm.cpp und bleiben, wie sie sind;
// hier waechst nur die Gestalt. Hoehe und Reichweite halten sich an die fruehere, damit Gondel, Himmelsband und Staemme zum Anfassen weiter passen. lod 1: mittlere Fassung mit demselben Umriss
#include "../Arch.h"
#include "Grow.h"
#include <cmath>
#include <functional>

namespace aether {
using namespace flora;
static const V3 kAuf{0, 0, 1};
// Wurzelanlauf: Straenge laufen vom Stammfuss flach aus und tauchen in den Boden
static void wurzeln(Grow& w, float r0, int n, float weit, const Hide& h) {
	Hide q = h; q.flare = 0; q.ribs = 2; q.rib = .10f; q.mossTop = std::max(h.mossTop, .55f); q.mossLow = 0; const float turn = w.r.range(0, kTau);
	for (int i = 0; i < n; ++i) { const float a = turn + kTau * float(i) / float(n) + w.r.range(-.35f, .35f), l = weit * w.r.range(.7f, 1.2f), kn = w.r.range(-.45f, .45f), s = w.r.range(.75f, 1.2f); if (w.lod && i % 2) continue;
		limb(w, bend({yawDir(a) * (r0 * .55f) + kAuf * (r0 * 1.7f), yawDir(a) * (r0 * 1.35f) + kAuf * (r0 * .45f), yawDir(a + kn * .5f) * (r0 + l * .55f) + kAuf * (r0 * .05f), yawDir(a + kn) * (r0 + l) - kAuf * (r0 * .6f + l * .12f)}, w.n(5, 3)), r0 * .52f * s, r0 * .12f, w.n(6, 4), q, .8f); }
}

Geo larch(uint32_t seed, float H, Col leaf, bool dense, int lod) {
	Geo g; g.id = lod ? "laerche~mittel" : "laerche"; Kit k(g, {}, seed); k.collide = false; V3 p; const int S = 7; std::vector<V3> tr{{0, 0, -.4f}}; for (int i = 1; i <= S; ++i) { p = {k.rng.range(-.12f, .12f) * float(i) * .4f, k.rng.range(-.12f, .12f) * float(i) * .4f, H * float(i) / float(S)}; tr.push_back(p); } const float r0 = H * .017f + .06f; for (int i = 0; i < S; ++i) k.vary(hex(0x7d5f4c), .05f); /* der Wuerfel rollt wie frueher, die Krone bleibt */
	Grow w(g, lod, seed * 733u + 5u); Hide b; b.lo = hex(0x46342b); b.hi = hex(0xa07c62); b.ribs = 7; b.rib = .15f; b.bump = .10f; b.flare = 1.15f; b.flareL = 1.f; b.moss = hex(0x6d8a38); b.mossLow = .9f; b.twist = .12f; { std::vector<V3> T = lod ? tr : bend(tr, 13); limb(w, T, r0, .02f, lod ? 6 : 11, b, .92f); } wurzeln(w, r0, 6, r0 * 2.6f, b);
	auto axisAt = [&](float z) { const float t = clampf(z / H * float(S), 0, float(S) - .001f); const size_t i = size_t(t); return mix(tr[i], tr[i + 1], t - float(i)); }; Mesh& M = g[Mat::Foliage]; const float z0 = H * .17f;
	Hide q = b; q.flare = 0; q.mossLow = 0; q.ribs = 2; q.lo = hex(0x3e312a); q.hi = hex(0x86705d);
	if (!lod) for (int i = 0; i < 9; ++i) { const float z = z0 * w.r.range(.42f, 1.15f), a = w.r.range(0, kTau), l = w.r.range(.35f, 1.1f); const std::vector<V3> D = arc(axisAt(z), norm(yawDir(a) + kAuf * w.r.range(-.25f, .1f)), l, .10f, .12f, w.r, 3); limb(w, D, .022f + .008f * l, .006f, 4, q); if (i % 3 == 0) beard(M, D.back(), .32f, .05f, w.r, hex(0x7d8a68), hex(0xb9c4a0), 3); } // duerre Aeste unter der Krone, an manchen haengt Bartflechte
	int wi = 0; for (float z = z0; z < H * .985f; z += H * (dense ? .042f : .052f) * (1.1f - .45f * z / H), ++wi) {
		const float t = (z - z0) / (H - z0), L = (H * .235f) * std::pow(1 - t, .8f) * (1.f - .3f * smooth(.14f, 0, t)) + .22f; const int nb = t > .85f ? 4 : 6; for (int i = 0; i < nb; ++i) {
			const float a = kTau * (float(i) + k.rng.range(-.22f, .22f)) / float(nb) + float(wi) * 1.1f; const float l = L * k.rng.range(.78f, 1.15f); const V3 o = axisAt(z), d = norm(V3{std::cos(a), std::sin(a), mix(-.12f, .5f, t) + k.rng.range(-.08f, .08f)}), sd = norm(V3{-d.y, d.x, 0}); const V3 mid = o + d * (l * .55f) - V3{0, 0, l * .07f}, tip = o + d * l - V3{0, 0, l * .11f * (1 - t)};
			if (l > .7f && (!lod || l > 1.5f)) limb(w, lod ? std::vector<V3>{o, mid, tip} : bend({o, mid, tip}, 4), .018f + .014f * l, .007f, lod ? 3 : 5, q); // haengt erst durch und hebt die Spitze
			const V3 out = norm(flat(d)), up{0, 0, 1}; const Col base = k.vary(leaf, .12f); Col in = base * .5f, tp = mix(base * 1.12f, hex(0xe8dc8c), .16f + .12f * t); in.a = .15f; tp.a = .8f; const V3 nn = norm(out * .55f + up * .8f);
			card(M, o + d * (l * .08f), sd * (l * .36f + .12f), (tip - o) * 1.02f, nn, in, tp);
			const int nh = 1 + int(l * 1.15f); for (int h = 0; h < nh; ++h) { const float e = (float(h) + .7f) / (float(nh) + .5f); const V3 c = mix(o, tip, e); const float hs = (.34f + .2f * l) * k.rng.range(.8f, 1.15f); const V3 ax = norm(d + sd * k.rng.range(-.5f, .5f)) * (hs * .75f); if (lod && (h + i) % 2) continue; const float gr = lod ? 1.32f : 1.f; card(M, c + up * (hs * .35f), ax * gr, (V3{0, 0, -hs * 1.35f} + out * (hs * .25f)) * gr, norm(out * .8f + up * .5f), mix(in, tp, .35f + .4f * e), mix(in, tp, .3f + .7f * e)); }
			if (!lod && l > 1.1f && (wi * 5 + i) % 7 == 0) for (int c = 0; c < 3; ++c) { const V3 e = mix(o, tip, .38f + .16f * float(c)) + kAuf * .05f; berry(g[Mat::Bark], e, .030f, hex(0x4a3526), hex(0x9a7450), .4f); } // Zapfen stehen aufrecht auf den Zweigen
		}
	}
	for (int i = 0; i < 2; ++i) card(M, {tr.back().x, tr.back().y, H * .93f}, i ? V3{0, .22f, 0} : V3{.22f, 0, 0}, {0, 0, H * .1f}, {0, 0, 1}, leaf * .8f, mix(leaf, hex(0xe8dc8c), .3f)); return g;
}

// Laubbaum: der Stamm teilt sich in Aeste, jeder Ast in Zweige, und jeder Zweig traegt sein eigenes Laubpolster. Zwischen den Polstern bleibt Luft, durch die man das Geaest sieht
Geo maple(uint32_t seed, float H, Col leaf, Col bark, int lod) {
	Geo g; g.id = lod ? "ahorn~mittel" : "ahorn"; Grow w(g, lod, seed * 977u + 13u); Rng& r = w.r; const float r0 = .17f + H * .011f, hell = (bark.r + bark.g + bark.b) / 3;
	Hide b; b.lo = bark * (hell > .5f ? .42f : .46f); b.hi = mix(bark, hex(0xf0e8da), .16f); b.lo.a = b.hi.a = 1; b.ribs = 6; b.rib = .11f; b.bump = .10f; b.flare = 1.35f; b.flareL = 1.f; b.twist = r.range(-.35f, .35f); b.moss = hex(0x6f8f3a); b.mossLow = .8f; Hide q = b; q.flare = 0; q.mossLow = 0; q.mossTop = .25f; q.ribs = 3; q.rib = .07f; const V3 fork{.1f, .05f, H * .37f};
	limb(w, bend({{0, 0, -.35f}, {r.range(-.07f, .07f), r.range(-.07f, .07f), H * .15f}, {r.range(-.02f, .16f), r.range(-.06f, .12f), H * .27f}, fork}, w.n(9, 4)), r0, r0 * .72f, w.n(12, 6), b, .9f); wurzeln(w, r0, 6, r0 * 3.f, b);
	std::vector<Ball> B; const int N = 7; const float turn = r.range(0, kTau); for (int i = 0; i < N; ++i) {
		const float a = turn + kTau * float(i) * 1.f / float(N) + r.range(-.25f, .25f), e = i % 3 == 2 ? r.range(1.05f, 1.3f) : r.range(.42f, .78f), l = H * r.range(.30f, .41f), R = H * r.range(.105f, .135f); const V3 d{std::cos(a) * std::cos(e), std::sin(a) * std::cos(e), std::sin(e)};
		const std::vector<V3> L = arc(fork - kAuf * (H * .035f * float(i % 3)), norm(d + kAuf * .25f), l, .10f, .13f, r, w.n(6, 3)); limb(w, L, r0 * .46f, r0 * .13f, w.n(7, 4), q); B.push_back({L.back(), V3{R, R, R * .74f}});
		for (int j = 0; j < 3; ++j) { const float t = .42f + .19f * float(j), s = j & 1 ? -1.f : 1.f, l2 = l * r.range(.30f, .46f), z = r.range(.0f, .55f), R2 = R * r.range(.62f, .82f); const V3 p = along(L, t), f = norm(norm(L.back() - fork) + sideOf(d) * (s * r.range(.7f, 1.2f)) + kAuf * z); const std::vector<V3> Z = arc(p, f, l2, .12f, .14f, r, w.n(4, 2)); if (w.fine() || j < 2) limb(w, Z, r0 * .20f, r0 * .06f, w.n(5, 3), q); B.push_back({Z.back(), V3{R2, R2, R2 * .70f}}); }
	}
	B.push_back({fork + V3{r.range(-.2f, .2f), r.range(-.2f, .2f), H * .44f}, V3{H * .15f, H * .15f, H * .115f}}); limb(w, arc(fork, norm(kAuf + V3{r.range(-.1f, .1f), r.range(-.1f, .1f), 0}), H * .42f, 0, .10f, r, w.n(6, 3)), r0 * .55f, r0 * .10f, w.n(7, 4), q);
	Leafage L; L.core = leaf * .30f; L.lo = leaf * .52f; L.hi = mix(leaf, hex(0xf4e08a), .20f) * 1.04f; L.core.a = L.lo.a = L.hi.a = 1; L.card = .115f * H; L.slim = .82f; L.leafL = .042f * H; L.leafSlim = .62f; L.leaves = 4; L.body = lod ? .60f : .42f; L.seg = 6; L.rows = 4; L.flat = .35f; L.sway = .55f; L.hang = .12f; foliage(w, B, L, w.n(420, 190), w.n(150, 0)); return g;
}

// Strauch: Ruten steigen aus einem Fuss, das Laub sitzt aussen in Polstern, die Blueten in Buescheln obenauf
Geo bush(uint32_t seed, Col leaf, Col flower, int lod) {
	Geo g; g.id = lod ? "busch~mittel" : "busch"; Grow w(g, lod, seed * 389u + 3u); Rng& r = w.r; Hide b; b.lo = hex(0x4a3b2e); b.hi = hex(0x8f7a62); b.ribs = 2; b.rib = .06f; std::vector<Ball> B; const int N = 6; const float turn = r.range(0, kTau);
	for (int i = 0; i < N; ++i) { const float a = turn + kTau * float(i) / float(N) + r.range(-.3f, .3f), l = r.range(.42f, .62f), z = r.range(.22f, .46f), R = r.range(.21f, .29f); const V3 e = yawDir(a) * l + kAuf * z; if (w.fine()) { limb(w, bend({yawDir(a) * .05f - kAuf * .08f, yawDir(a) * (l * .42f) + kAuf * (z * .75f), e}, 4), .017f, .006f, 4, b); } B.push_back({e, {R, R, R * .80f}}); }
	B.push_back({V3{r.range(-.08f, .08f), r.range(-.08f, .08f), .50f}, {.32f, .32f, .24f}}); Leafage L; L.core = leaf * .30f; L.lo = leaf * .50f; L.hi = mix(leaf, hex(0xf4e08a), .15f) * 1.05f; L.core.a = L.lo.a = L.hi.a = 1; L.card = .34f; L.slim = .9f; L.leafL = .115f; L.leafSlim = .58f; L.leaves = 4; L.body = lod ? .66f : .50f; L.seg = 6; L.rows = 4; L.flat = .5f; L.sway = .40f; foliage(w, B, L, w.n(105, 52), w.n(46, 0));
	Mesh& M = g[Mat::Foliage]; Rng d = w.split(); const int nf = w.n(11, 7); for (int i = 0; i < nf; ++i) { const Ball& q = B[size_t(i) % B.size()]; const float a = d.range(0, kTau), u = d.range(.15f, .95f), s = std::sqrt(1 - u * u); const V3 n{std::cos(a) * s, std::sin(a) * s, u}, c = q.c + n * q.r * 1.02f; const Col f = vary(d, flower, .10f); if (lod) { card(M, c - V3{0, 0, .06f}, sideOf(n) * .085f, norm(cross(n, sideOf(n))) * .17f, n, f, f); continue; } for (int j = 0; j < 4; ++j) { const V3 o = norm(n + V3{d.range(-.6f, .6f), d.range(-.6f, .6f), d.range(-.3f, .5f)}); bloom(M, c + (o - n) * .065f + n * .02f, o, d.range(.034f, .050f), 5, .22f, mix(f, hex(0xf2c84a), .55f), f, .45f, 1.05f); } } return g;
}

// Bueschel: hohe schmale Halme neigen sich, kurze fuellen den Fuss, einzelne sind schon trocken; rispen: so viele Aehren stehen darueber
Geo tuft(uint32_t seed, int blades, float h, Col lo, Col hi, Col flower, int nf, int rispen) {
	Geo g; g.id = "gras"; Rng r(seed); Mesh& M = g[Mat::Grass]; const bool gruen = hi.g > hi.b && hi.g > hi.r * .92f; const int N = blades * 4 / 3;
	for (int i = 0; i < N; ++i) { const bool lang = i * 9 < N * 5; const float a = r.range(0, kTau), d = .31f * std::sqrt(r.f()), H = h * (lang ? r.range(.78f, 1.18f) : r.range(.38f, .80f)), lean = r.range(.12f, .62f) * H, w = r.range(.0085f, .0150f) * (lang ? 1.f : .85f), a2 = a + r.range(-1.3f, 1.3f), fall = r.range(.08f, .34f), duerr = r.f() < .16f && gruen ? r.range(.45f, .85f) : 0.f, k = r.range(.86f, 1.12f); const int S = lang ? 3 : 2;
		const V3 b{std::cos(a) * d, std::sin(a) * d, -.03f}, l{std::cos(a2), std::sin(a2), 0}, s{-std::sin(a2), std::cos(a2), 0}; const Col sp = mix(hi, hex(0xcdb274), duerr) * k, fu = mix(lo, hex(0x7d6a3c), duerr * .6f) * k; const uint32_t base = uint32_t(M.v.size());
		for (int j = 0; j <= S; ++j) { const float t = float(j) / float(S); const V3 c = b + l * (lean * std::pow(t, 1.8f)) + V3{0, 0, H * t * (1 - fall * t * t)}; Col q = mix(fu, sp, t); q.a = t; const float ww = w * (t < .3f ? .82f : 1 - t * t * .92f); const V3 n = norm(V3{l.x * -.3f, l.y * -.3f, 1.f}); M.add({c - s * ww, n, 0, t, q}); M.add({c + s * ww, n, 1, t, q}); } for (uint32_t j = 0; j < uint32_t(S); ++j) M.quad(base + j * 2, base + j * 2 + 1, base + j * 2 + 3, base + j * 2 + 2); }
	auto stiel = [&](V3 b, V3 t, Col q0, Col q1) { q0.a = 0; q1.a = 1; const uint32_t s = M.add({b - V3{.004f, 0, 0}, kAuf, 0, 0, q0}); M.add({b + V3{.004f, 0, 0}, kAuf, 1, 0, q0}); M.add({t, kAuf, 0, 1, q1}); M.tri(s, s + 1, s + 2); };
	for (int i = 0; i < rispen; ++i) { const float a = r.range(0, kTau), d = r.range(.02f, .24f), H = h * r.range(1.25f, 1.65f), n = r.range(.10f, .22f) * H; const V3 b{std::cos(a) * d, std::sin(a) * d, 0}, t = b + V3{std::cos(a) * n, std::sin(a) * n, H}; const Col q = mix(hi, gruen ? hex(0xd9c088) : hi * 1.2f, .72f) * r.range(.88f, 1.1f); stiel(b, t, lo, q);
		for (int j = 0; j < 5; ++j) { const float u = 2.39996f * float(j) + a, z = -.052f * float(j) * h * 1.6f, L = h * (.12f + .035f * float(j)); const V3 o{std::cos(u), std::sin(u), .9f}, c = t + V3{std::cos(a) * n / H * z, std::sin(a) * n / H * z, z}, s{-std::sin(u) * L * .17f, std::cos(u) * L * .17f, 0}; Col e = q * (1.06f - .05f * float(j)); e.a = 1; const uint32_t k = M.add({t, kAuf, 0, 1, e}); /* haengt am Stiel */ const V3 f = c + norm(o) * L; Col m = e * .82f; m.a = 1; M.add({mix(c, f, .45f) - s, kAuf, 0, 1, m}); M.add({mix(c, f, .45f) + s, kAuf, 0, 1, m}); M.add({f, kAuf, 0, 1, e}); M.tri(k, k + 1, k + 2); M.tri(k + 1, k + 3, k + 2); } }
	for (int i = 0; i < nf; ++i) { const float a = r.range(0, kTau), d = r.range(.02f, .26f), H = h * r.range(.9f, 1.45f); const V3 b{std::cos(a) * d, std::sin(a) * d, 0}, t = b + V3{r.range(-.05f, .05f), r.range(-.05f, .05f), H}; stiel(b, t, lo, hi); const float k = r.range(.88f, 1.08f), R = .042f * r.range(.85f, 1.2f), cup = r.range(.10f, .42f), pt = r.range(0, kTau); const V3 kipp{r.range(-.35f, .35f), r.range(-.35f, .35f), 0};
		for (int p = 0; p < 6; ++p) { const float pa = pt + kTau * float(p) / 6; V3 u{std::cos(pa), std::sin(pa), cup}, v{-std::sin(pa), std::cos(pa), 0}; u.z -= dot(kipp, u); v.z -= dot(kipp, v); Col f = flower * k; f.a = 1; Col rim = mix(f, hex(0xffffff), .16f); rim.a = 1; const uint32_t c = M.add({t, kAuf, 0, 1, mix(f, hex(0xf2c84a), .7f)}); M.v[c].c.a = 1; M.add({t + u * (R * .74f) + v * (R * .46f), kAuf, 0, 1, f}); M.add({t + u * R * 1.12f, kAuf, 0, 1, rim}); M.add({t + u * (R * .74f) - v * (R * .46f), kAuf, 0, 1, f}); M.quad(c, c + 3, c + 2, c + 1); } }
	return g;
}
} // namespace aether
