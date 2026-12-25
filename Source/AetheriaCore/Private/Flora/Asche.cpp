// Aschelande: verbranntes Land ueber der Glut. Kohleschwarze Eichen, in deren Rissen es noch glimmt, Schwefel wie Kerzenwachs,
// Basalt in Orgelpfeifen; dazwischen das Erste, das wiederkommt: Federgras, Feuerkraut, Lilien in der Farbe der Glut.
#include "Grow.h"
#include "Sculpt.h"

namespace aether::sculpt::asche {
static Col basalt(V3 p, V3 n) { const float q = vnoise3(p * V3{1.3f, 1.3f, .45f}, 5), w = vnoise3(p * 4.3f, 9); Col c = mix(hex(0x19181b), hex(0x4d4846), sat(.55f * q + .45f * w)); c = mix(c, hex(0x8f867b), .65f * smooth(.5f, .95f, n.z) * smooth(.25f, .7f, w)); c.a = shade(p, n); return c; }
static Col scoria(V3 p, V3 n) { const float q = vnoise3(p * 2.6f, 7), w = vnoise3(p * 9.f, 3); Col c = mix(hex(0x1d1617), hex(0x5c382a), sat(.5f * q + .5f * w)); c = mix(c, hex(0x7d736b), .5f * smooth(.6f, .95f, n.z) * smooth(.4f, .7f, q)); c.a = shade(p, n, .3f); return c; } // Schlacke: rostbraun bis schwarz
static Col dust(V3 p, V3 n) { Col c = mix(hex(0x3f3b39), hex(0x7f7870), smooth(-.4f, .7f, n.z + .5f * (vnoise3(p * 1.9f, 31) - .5f))); c.a = clampf(.62f + .38f * n.z, .42f, 1); return c; } // Aschebelag
static Col sulfur(V3 p, V3 n) { const float q = vnoise3(p * 3.1f, 12), w = vnoise3(p * V3{9, 9, 2}, 5); Col c = mix(hex(0x4c4322), hex(0x7b7040), sat(.20f + .5f * q + .35f * n.z)); c = mix(c, hex(0x9c967a), .5f * smooth(.55f, .8f, w)); c = mix(c, hex(0x3a2f22), .75f * smooth(.45f, -.05f, p.z)); c.a = shade(p, n, .4f); return c; }
static Col glutLo() { return hex(0xb8480a, .62f); }
static Col glutHi() { return hex(0xffc04a, 1.f); }

// glimmender Riss auf einem Stamm: ein schmales Band, das der Linie folgt und sich um sie dreht
static void seam(Kit& k, uint32_t seed, const Pts& p, float t0, float t1, float ang, float rad0, float rad1, float w, int n) {
	Rng r(seed); Pts q; V3 out{1, 0, 0}; for (int i = 0; i <= n; ++i) { const float t = mix(t0, t1, float(i) / float(n)); V3 d; const V3 c = along(p, t, &d); const V3 s = across(d), u = cross(d, s); const float a = ang + 1.4f * t + r.range(-.10f, .10f); const V3 e = s * std::cos(a) + u * std::sin(a); if (i == n / 2) out = e; q.push_back(c + e * (mix(rad0, rad1, float(i) / float(n)) * 1.05f + .012f)); }
	const V3 d0 = norm(q.back() - q[0]); ribbon(k.g[Mat::Crystal], q, cross(d0, out), [&](float t) { return w * (.25f + .75f * std::sin(kPi * t)); }, glutLo(), glutHi(), .7f, 1.f, out);
}
// kahles Geaest, das sich gabelt; in der mittleren Stufe fehlen die duennsten Zweige
static void twig(Kit& k, Rng& r, V3 p, V3 d, float L, float R, int gen, int lod, const Tone& tone, float up = .55f) {
	const Pts q = wander(r, p, d, L, gen ? 4 : 6, gen ? .17f : .11f, {0, 0, up}); Limb o; o.r0 = R; o.r1 = gen >= 2 ? .010f : R * .34f; o.seg = lod ? (gen ? 3 : 4) : (gen == 0 ? 7 : gen == 1 ? 5 : 3); o.root = gen ? .4f : .7f; o.lump = .14f; o.seed = uint32_t(gen) * 7u + 3u;
	if (!(lod && gen >= 2)) limb(k, Mat::Bark, thin(q, lod ? 2 : 1), o, tone);
	if (gen >= 2) return; const int kids = gen == 0 ? 3 : 2;
	for (int i = 0; i < kids; ++i) { const float t = mix(gen ? .55f : .42f, 1.f, float(i) / float(kids - 1)); V3 dd; const V3 at = along(q, t, &dd); const float a = r.range(0, kTau), sp = r.range(.55f, 1.05f), l = L * r.range(.52f, .74f); const V3 s = across(dd), u = cross(dd, s); twig(k, r, at, norm(dd + (s * std::cos(a) + u * std::sin(a)) * sp + V3{0, 0, .25f}), l, R * (1 - t * .55f) * .60f, gen + 1, lod, tone, up); }
}

// ------------------------------------------------------------------ Baeume
static void kohleiche(int v, int lod, Geo& g) { // verkohlte Eiche: schwarz und kahl, in den Rissen glimmt es noch
	Kit k = bench(g, 5101u + uint32_t(v) * 17u); Rng& r = k.rng; const Col coal = hex(0x0f0e10), grey = hex(0x4c4845), white = hex(0x938d86);
	const Tone bark = [&](V3 q, V3 n) { const float c = vnoise3(q * V3{6, 6, 1.3f}, 4); const Col b = mix(coal, grey, sat(.08f + .45f * c + .25f * n.z)); return mix(b, white, .6f * smooth(.58f, .78f, vnoise3(q * 2.1f, 8)) * smooth(.0f, .7f, n.z)); }; // Asche liegt auf den Oberseiten
	struct Stem { V3 p, d; float H, R; int nb; bool snap; };
	const std::vector<Stem> st = v == 0 ? std::vector<Stem>{{{0, 0, -.4f}, {.05f, .03f, 1}, 6.0f, .40f, 5, false}} : v == 1 ? std::vector<Stem>{{{-.15f, 0, -.4f}, {-.30f, .10f, 1}, 5.0f, .32f, 4, false}, {{.25f, .1f, -.4f}, {.42f, -.12f, 1}, 4.0f, .27f, 3, false}} : std::vector<Stem>{{{0, 0, -.4f}, {.10f, -.04f, 1}, 3.4f, .50f, 2, true}};
	for (size_t s = 0; s < st.size(); ++s) {
		const Stem& S = st[s]; const Pts p = wander(r, S.p, S.d, S.H, 10, .07f, {0, 0, .35f}); const float R1 = S.snap ? S.R * .66f : S.R * .30f;
		Limb o; o.r0 = S.R; o.r1 = R1; o.slim = .8f; o.seg = lod ? 6 : 11; o.root = 1.0f; o.ribs = 5; o.flute = .16f; o.twist = 2.6f; o.lump = .20f; o.jag = S.snap ? .75f : 0; o.seed = uint32_t(v * 7) + uint32_t(s); limb(k, Mat::Bark, thin(p, lod ? 3 : 1), o, bark);
		for (int i = 0; i < (S.snap ? 5 : 4); ++i) { const float t0 = r.range(.04f, .5f), t1 = std::min(.96f, t0 + r.range(.16f, .34f)), a = 1.7f * float(i) + r.range(-.3f, .3f), w = r.range(.022f, .045f); seam(k, uint32_t(i) + uint32_t(s) * 9u + 5u, p, t0, t1, a, mix(S.R, R1, std::pow(t0, .8f)) * 1.12f, mix(S.R, R1, std::pow(t1, .8f)), w, lod ? 2 : 5); }
		for (int b = 0; b < S.nb; ++b) { const float t = mix(.42f, S.snap ? .82f : .97f, (float(b) + r.range(.2f, .8f)) / float(S.nb)), a = 2.4f * float(b) + float(s) * 1.3f + r.range(-.4f, .4f), L = S.H * mix(.54f, .32f, t) * r.range(.85f, 1.2f); twig(k, r, along(p, t), norm(V3{std::cos(a), std::sin(a), mix(.35f, 1.2f, t)}), L, mix(S.R, R1, t) * .52f, 0, lod, bark); }
		if (!S.snap) twig(k, r, p.back(), norm(p.back() - p[p.size() - 2]), S.H * .30f, R1 * .9f, 1, lod, bark);
		else if (!lod) disc(k.g[Mat::Crystal], p.back() - V3{0, 0, .06f}, {0, 0, 1}, R1 * .55f, 6, glutHi(), glutLo()); // im hohlen Stumpf glueht es
	}
	mound(k, Mat::Leather, {.30f, -.2f, -.06f}, {.85f, .65f, .17f}, lod ? 6 : 10, lod ? 1 : 2, dust, 7u + uint32_t(v));
}
static void brandstamm(int v, int lod, Geo& g) { // was vom Wald blieb: kahle, abgebrochene Staemme, einzeln auf den Haengen
	Kit k = bench(g, 5151u + uint32_t(v) * 19u); Rng& r = k.rng; const Col coal = hex(0x100f11), grey = hex(0x55504c), white = hex(0x9a948c);
	const Tone bark = [&](V3 q, V3 n) { const float c = vnoise3(q * V3{6, 6, 1.1f}, 4); const Col b = mix(coal, grey, sat(.10f + .5f * c + .2f * n.z)); return mix(b, white, .7f * smooth(.52f, .74f, vnoise3(q * V3{2.1f, 2.1f, .5f}, 8))); }; // die Rinde ist ab, darunter graues Holz
	const float H = v == 0 ? 7.6f : v == 1 ? 5.4f : 8.6f, R = v == 1 ? .34f : .27f; const Pts p = wander(r, {0, 0, -.4f}, {v == 2 ? .26f : .05f, .03f, 1}, H, 10, .05f, {0, 0, .4f}); Limb o; o.r0 = R; o.r1 = R * .50f; o.slim = .9f; o.seg = lod ? 5 : 9; o.root = .9f; o.ribs = 4; o.flute = .14f; o.twist = 3.4f; o.lump = .16f; o.jag = .9f; o.seed = uint32_t(v) + 11u; limb(k, Mat::Bark, thin(p, lod ? 3 : 1), o, bark);
	for (int i = 0; i < 3; ++i) { const float t0 = r.range(.05f, .6f), t1 = std::min(.95f, t0 + r.range(.15f, .3f)), a = 2.1f * float(i) + r.range(-.3f, .3f), w = r.range(.02f, .04f); seam(k, uint32_t(i) + 21u, p, t0, t1, a, mix(R, R * .5f, t0) * 1.1f, mix(R, R * .5f, t1), w, lod ? 2 : 4); }
	const int nb = v == 1 ? 3 : 2; for (int b = 0; b < nb; ++b) { const float t = mix(.45f, .9f, (float(b) + r.range(.2f, .8f)) / float(nb)), a = 2.4f * float(b) + r.range(-.5f, .5f), L = H * r.range(.14f, .26f); twig(k, r, along(p, t), norm(V3{std::cos(a), std::sin(a), .5f}), L, mix(R, R * .5f, t) * .5f, 1, lod, bark, .2f); }
	if (v == 1) { const Pts f = wander(r, {.7f, .5f, .16f}, {.9f, .4f, .02f}, 3.2f, 5, .03f, {0, 0, -.05f}); Limb q; q.r0 = .20f; q.r1 = .13f; q.seg = lod ? 5 : 8; q.ribs = 4; q.flute = .12f; q.lump = .15f; q.jag = .5f; q.seed = 3; limb(k, Mat::Bark, thin(f, lod ? 2 : 1), q, bark); } // das abgebrochene Stueck liegt daneben
}
static void schwefelkerze(int v, int lod, Geo& g) { // Schlot, an dem der Schwefel wie Wachs herablief; zuoberst brennt er blau
	Kit k = bench(g, 5201u + uint32_t(v) * 13u); Rng& r = k.rng; struct C { V3 p, d; float H, R; int tiers; };
	const std::vector<C> cs = v == 0 ? std::vector<C>{{{0, 0, -.4f}, {.03f, .02f, 1}, 5.6f, .46f, 5}} : v == 1 ? std::vector<C>{{{-.38f, .1f, -.4f}, {-.07f, .04f, 1}, 4.3f, .36f, 4}, {{.52f, -.15f, -.4f}, {.10f, -.05f, 1}, 3.0f, .30f, 3}, {{.05f, .66f, -.4f}, {0, .12f, 1}, 1.9f, .26f, 2}} : std::vector<C>{{{0, 0, -.4f}, {.30f, .05f, 1}, 4.5f, .42f, 4}};
	const Col lo = hex(0x4c4322, .62f), hi = hex(0x857a46, 1.f);
	for (size_t s = 0; s < cs.size(); ++s) {
		const C& c = cs[s]; const Pts p = wander(r, c.p, c.d, c.H, 8, .035f, {0, 0, .3f}); Limb o; o.r0 = c.R; o.r1 = c.R * .52f; o.slim = .8f; o.seg = lod ? 6 : 10; o.root = .9f; o.ribs = 6; o.flute = .07f; o.lump = .20f; o.seed = uint32_t(v * 5) + uint32_t(s); limb(k, Mat::Leather, thin(p, lod ? 2 : 1), o, sulfur);
		for (int i = 0; i < c.tiers; ++i) { const float t = mix(.30f, .97f, float(i) / float(std::max(1, c.tiers - 1))), R = mix(c.R, c.R * .52f, std::pow(t, .8f)) + .05f; Veil q; q.L = c.H * mix(.30f, .15f, t) * r.range(.9f, 1.12f); q.w = .085f; q.flare = mix(.30f, .10f, t); q.pitch = mix(.30f, .20f, t); q.ragged = .62f; q.rows = lod ? 1 : 3; q.sub = lod ? 2 : 3; q.closed = true; veil(k, Mat::Leather, ring(along(p, t), R, lod ? 6 : 10, 1, r.range(0, 1)), q, lo, hi, uint32_t(v * 31 + i) + uint32_t(s) * 7u + 3u); }
		const V3 top = p.back(), d = norm(top - p[p.size() - 2]); shard(k, Mat::Crystal, top - d * .08f, d, .46f, .085f, lod ? 4 : 6, hex(0x3466d8, .7f), hex(0xcfe0ff, 1.f), .36f, .5f); if (!lod) shard(k, Mat::Crystal, top - d * .04f, norm(d + V3{.3f, .12f, 0}), .26f, .06f, 5, hex(0x3a7ae0, .65f), hex(0xdcecff, 1.f), .40f, 1.3f);
	}
	const float R = v == 1 ? 1.25f : .95f; Mesh m = dome(lod ? 9 : 22, lod ? 2 : 4, [&](float a, float t) { const float q = std::pow(1 - t, 1.5f), e = 1 + .22f * std::fabs(std::sin(a * 3.5f + 1)) + .15f * std::sin(a * 2 + float(v)); return V3{std::cos(a) * R * q * e, std::sin(a) * R * q * e, -.05f + .42f * std::pow(t, 1.6f)}; }); m.smoothNormals(); for (Vertex& q : m.v) { q.u = q.p.x * .35f; q.v = q.p.y * .35f; q.c = sulfur(q.p + V3{0, 0, .5f}, q.n); } k.g[Mat::Leather].append(m); // erstarrte Schwefellache
}
static void obsidiandorn(int v, int lod, Geo& g) { // Dornen aus schwarzem Glas: was unter der Erde geschmolzen war und beim Erkalten aufbrach
	Kit k = bench(g, 5301u + uint32_t(v) * 11u); Rng& r = k.rng; const Col lo = hex(0x08070c), hi = hex(0x6a6690);
	auto cut = [&](V3 p, V3 d, float L, float R, int seg) { const float sh = r.range(.30f, .55f), tw = r.range(0, kTau), q = r.range(.8f, 1.25f); shard(k, Mat::Glaze, p, d, L, R, lod ? std::max(3, seg - 2) : seg, lo, al(hi * q, 1), sh, tw); };
	struct Sp { V3 p, d; float H, R; }; const std::vector<Sp> sp = v == 0 ? std::vector<Sp>{{{0, 0, -.5f}, {.14f, .04f, 1}, 6.6f, .50f}} : v == 1 ? std::vector<Sp>{{{-.3f, 0, -.5f}, {-.16f, .08f, 1}, 4.8f, .40f}, {{.5f, .3f, -.5f}, {.36f, .20f, 1}, 3.6f, .34f}, {{.15f, -.55f, -.5f}, {.12f, -.42f, 1}, 2.6f, .28f}} : std::vector<Sp>{{{0, 0, -.5f}, {.62f, .06f, 1}, 5.4f, .52f}};
	for (const Sp& S : sp) { const V3 z = norm(S.d); cut(S.p, z, S.H, S.R, 6); cut(S.p + V3{S.R * .8f, S.R * .3f, 0}, norm(z + V3{.16f, .08f, 0}), S.H * .66f, S.R * .74f, 5); cut(S.p + V3{-S.R * .6f, S.R * .7f, 0}, norm(z + V3{-.14f, .16f, 0}), S.H * .48f, S.R * .68f, 5);
		for (int i = 0; i < 6; ++i) { const float a = kTau * float(i) / 6 + r.range(-.3f, .3f), L = S.H * r.range(.16f, .36f), up = r.range(.5f, 1.3f); if (lod && i % 2) { r.f(); r.f(); r.f(); continue; } cut(S.p + V3{std::cos(a), std::sin(a), 0} * (S.R * .9f), {std::cos(a), std::sin(a), up}, L, L * .12f + .03f, 4); } }
	for (int i = 0; i < 7; ++i) { const float a = 2.4f * float(i) + r.range(-.3f, .3f), d = r.range(.7f, 1.5f), L = r.range(.25f, .7f); if (lod && i % 2) { r.f(); r.f(); r.f(); continue; } cut({std::cos(a) * d, std::sin(a) * d, -.10f}, {std::cos(a) * .8f, std::sin(a) * .8f, 1}, L, L * .16f, 4); } // Splitter am Fuss
}

// ------------------------------------------------------------------ Stauden
static void feuerlilie(int v, int lod, Geo& g) { // Feuerlilie: riemenschmale Blaetter, nickende Kelche in der Farbe der Glut
	Kit k = bench(g, 5401u + uint32_t(v)); Rng& r = k.rng; Mesh& M = g[Mat::Foliage]; const Col lo = hex(0x1c2c16), hi = hex(0x5a7632), deep = hex(0xb4420a), rim = v == 1 ? hex(0xffbe45) : hex(0xff962a);
	for (int i = 0; i < 14; ++i) { const float a = 2.4f * float(i) + r.range(-.3f, .3f), L = r.range(.45f, .82f), up = r.range(.7f, 1.7f); if (lod && i % 2) continue; leaf(M, {{std::cos(a) * .04f, std::sin(a) * .04f, 0}, norm(V3{std::cos(a), std::sin(a), up}), {0, 0, 1}, L, L * (lod ? .17f : .10f), lo, hi, lod ? 3 : 5, -1.0f, .3f, .35f, 0, .5f}); }
	const int ns = 3 + v; for (int i = 0; i < ns; ++i) {
		const float a = kTau * float(i) / float(ns) + r.range(-.4f, .4f), H = r.range(.75f, 1.15f), ln = r.range(.06f, .28f), R = r.range(.15f, .19f); const V3 b{std::cos(a) * .05f, std::sin(a) * .05f, 0}, t = b + V3{std::cos(a) * ln, std::sin(a) * ln, H}; const Pts q{b, mix(b, t, .5f) + V3{0, 0, .05f}, t}; strand(M, q, .010f, .006f, mix(lo, hi, .5f), .05f, .6f);
		if (!lod) for (int j = 0; j < 4; ++j) { const float w = 2.4f * float(j) + a; leaf(M, {along(q, .25f + .16f * float(j)), norm(V3{std::cos(w), std::sin(w), .9f}), {0, 0, 1}, .16f, .035f, lo, hi, 2, -.6f, .2f, .4f, .1f + .1f * float(j), .3f + .1f * float(j)}); }
		const V3 ax = norm(V3{std::cos(a) * .55f, std::sin(a) * .55f, .75f}), s = across(ax), u = cross(ax, s); const int np = lod ? 4 : 6; for (int j = 0; j < np; ++j) { const float w = kTau * float(j) / float(np) + a; const V3 e = s * std::cos(w) + u * std::sin(w); leaf(M, {t, norm(ax + e * .50f), e, lod ? R * 1.2f : R, R * (lod ? .62f : .40f), deep, rim, lod ? 2 : 4, 1.5f, .2f, .5f, .6f, .75f, 1.4f}); }
		if (!lod) for (int j = 0; j < 3; ++j) { const float w = 2.1f * float(j) + a; const V3 e = s * std::cos(w) + u * std::sin(w), c = t + ax * (R * .95f) + e * (R * .22f); strand(M, {t, c}, .003f, .002f, hex(0xe8a23a), .6f, .75f); disc(M, c, ax, .012f, 4, hex(0x4a2410, .75f), hex(0x6a3414, .75f)); }
	}
}
static void kohlebusch(int v, int lod, Geo& g) { // verkohlter Strauch: schwarze Ruten, an den Spitzen glimmt es, unten treibt er schon wieder gruen
	Kit k = bench(g, 5451u + uint32_t(v)); Rng& r = k.rng; Mesh& M = g[Mat::Foliage]; const Col coal = hex(0x121012), tip = hex(0x5a514c), lo = hex(0x283f1e), hi = hex(0x6c8a38); const int n = 7 + v;
	for (int i = 0; i < n; ++i) {
		const float a = kTau * float(i) / float(n) + r.range(-.3f, .3f), L = r.range(.85f, 1.35f) * (v == 1 ? 1.2f : 1.f); const Pts p = wander(r, {std::cos(a) * .06f, std::sin(a) * .06f, -.04f}, {std::cos(a) * .6f, std::sin(a) * .6f, 1.1f}, L, 4, .12f, {0, 0, .25f}); Limb o; o.r0 = .030f; o.r1 = .009f; o.seg = 3; limb(k, Mat::Bark, thin(p, lod ? 2 : 1), o, [&](V3 q, V3) { return mix(coal, tip, sat(q.z * .5f)); });
		for (int j = 0; j < 3; ++j) { const float t = .40f + .22f * float(j); V3 d; const V3 b = along(p, t, &d); const float w = a + (j % 2 ? 1.f : -1.f) * r.range(.7f, 1.3f), l = L * r.range(.22f, .38f); const V3 e = b + norm(V3{std::cos(w), std::sin(w), .9f} + d * .5f) * l; if (!(lod && j % 2)) strand(M, {b, mix(b, e, .5f) + V3{0, 0, .02f}, e}, .008f, .004f, coal * 1.6f, .1f + .2f * t, .35f); if (j == 2 || !lod) disc(k.g[Mat::Crystal], e, norm(e - b), lod ? .030f : .018f, 4, glutHi(), glutLo()); }
		disc(k.g[Mat::Crystal], p.back(), norm(p.back() - p[p.size() - 2]), lod ? .034f : .022f, 4, glutHi(), glutLo());
		Rng e(uint32_t(i) + 77u); const int nl = lod ? 2 : 4; for (int j = 0; j < nl; ++j) { const float t = .06f + .30f * (float(j) + e.f()) / float(nl), w = e.range(0, kTau), l = e.range(.09f, .15f) * (lod ? 1.7f : 1.f); leaf(M, {along(p, t), norm(V3{std::cos(w), std::sin(w), .7f}), {0, 0, 1}, l, l * .52f, lo, mix(hi, lo, e.range(0, .4f)), lod ? 2 : 3, -.5f, .25f, .5f, .05f, .2f, 1.5f}); } // neuer Austrieb
	}
}
static void federgras(int v, int lod, Geo& g) { // Federgras: fahle Horste mit langen Federn, die nach Lee wehen
	Kit k = bench(g, 5501u + uint32_t(v)); Rng& r = k.rng; Mesh& G = g[Mat::Grass]; Mesh& M = g[Mat::Foliage]; const Col lo = hex(0x35322a), hi = v == 2 ? hex(0xb08a5c) : hex(0xa39a74), plume = v == 1 ? hex(0xd9c8b4) : hex(0xcfc6a8);
	for (int i = 0; i < 36; ++i) { const float a = r.range(0, kTau), d = .24f * r.f(), h = r.range(.45f, .95f), dy = r.range(-.7f, .7f), le = h * r.range(.25f, .7f), w = r.range(.009f, .015f), hu = r.range(0, .5f); if (lod && i % 3) continue; blade(G, {{std::cos(a) * d, std::sin(a) * d, -.02f}, norm(V3{1, dy, 0}), h, le, lod ? w * 2.6f : w, lo, mix(hi, lo, hu), lod ? 2 : 3, .3f, .8f}); }
	const int n = 7 + 2 * v; for (int i = 0; i < n; ++i) { const float a = 2.4f * float(i), d = .16f * std::sqrt(r.f()), h = r.range(.95f, 1.45f), le = r.range(.20f, .55f), dy = r.range(-.14f, .14f), S = r.range(.055f, .075f); if (lod && i % 2) continue; const V3 b{std::cos(a) * d, std::sin(a) * d, 0}, t = b + V3{le, dy, h}; strand(M, {b, mix(b, t, .55f) + V3{-.06f, 0, .05f}, t}, .006f, .004f, mix(lo, hi, .7f), .02f, .6f);
		const V3 ax = norm(V3{.95f, dy * 2, -.12f}); for (int e = 0; e < (lod ? 1 : 3); ++e) { const V3 dd = norm(ax + V3{0, .28f * float(e - 1), e == 1 ? .12f : -.06f}); leaf(M, {t - ax * (S * .4f), dd, {0, 0, 1}, S * (lod ? 7.5f : e == 1 ? 6.8f : 5.2f), S * (lod ? 2.4f : 1.5f), plume * .62f, plume, lod ? 2 : 4, -.45f, .2f, .38f, .6f, .95f}); } }
}

static void heide(int v, int lod, Geo& g) { // Glutheide: niedrige Matten, die als Erste die Asche zudecken; im Austrieb rostrot, in der Bluete purpurn
	Kit k = bench(g, 5551u + uint32_t(v)); Rng& r = k.rng; Mesh& M = g[Mat::Foliage]; const Col lo = hex(0x1d1b15), mid = hex(0x3b4424), rust = hex(0x4c2f20), bloom = v == 1 ? hex(0x66345a) : v == 2 ? hex(0x66543a) : hex(0x5c2c48); const float R = 1.5f + .3f * float(v), ph = r.range(0, 9), H = .21f;
	auto rim = [&](float w) { return R * (1 + .22f * std::sin(w * 2 + ph) + .16f * std::sin(w * 3 - ph * 2) + .10f * std::sin(w * 5 + ph)); }; auto top = [&](float x, float y, float t) { return H * std::pow(std::sin(t * kPi * .5f), .6f) * (.55f + .9f * vnoise(x * 1.3f + ph, y * 1.3f, 5)); };
	Mesh m = dome(lod ? 9 : 18, lod ? 2 : 4, [&](float w, float t) { const float a = rim(w) * (1 - t), x = std::cos(w) * a, y = std::sin(w) * a; return V3{x, y, t <= 0 ? -.07f : top(x, y, t)}; }); m.smoothNormals();
	auto tint = [&](V3 p) { const float n1 = vnoise3(p * 2.1f, 3), n2 = vnoise3(p * .9f + V3{ph, 0, 0}, 8); Col c = mix(lo, mid, sat(.15f + p.z / H * .7f + .3f * (n1 - .5f))); c = mix(c, rust, .45f * smooth(.5f, .7f, n2)); return mix(c, bloom, .30f * smooth(.56f, .74f, n1) * sat(p.z / H)); };
	for (Vertex& q : m.v) q.c = al(tint(q.p), .03f); M.append(m);
	const int n = 46; for (int i = 0; i < n; ++i) { const float a = 2.4f * float(i) + r.range(-.4f, .4f), d = .88f * std::sqrt((float(i) + .5f) / float(n)), w = r.range(0, kTau), L = r.range(.20f, .36f), x = std::cos(a) * rim(a) * d, y = std::sin(a) * rim(a) * d; if (lod && i % 5) continue; const V3 b{x, y, top(x, y, 1 - d) - .04f}; const Col c = tint(b + V3{0, 0, .2f}); leaf(M, {b, norm(V3{std::cos(w) * .5f, std::sin(w) * .5f, 1}), {std::cos(w), std::sin(w), 0}, lod ? L * 1.6f : L, L * (lod ? .7f : .36f), c * .8f, mix(c, bloom, .5f) * 1.25f, 2, -.4f, .2f, .5f, .02f, .25f, 1.3f}); } // Triebe, die aus der Matte stehen
}
// ------------------------------------------------------------------ Bodendecker
static void aschegras(int v, int lod, Geo& g) { // kurze, harte Bueschel, grau wie der Boden, an den Spitzen Stroh oder Rost
	Kit k = bench(g, 5601u + uint32_t(v)); Rng& r = k.rng; Mesh& M = g[Mat::Grass]; const Col lo = hex(0x2f2c27), hi = v == 1 ? hex(0xa8683a) : v == 2 ? hex(0x8f9468) : hex(0xa89c78);
	for (int i = 0; i < 28; ++i) { const float a = r.range(0, kTau), d = .20f * r.f(), h = r.range(.16f, .42f) * (1.15f - d * 1.6f), lean = h * r.range(.15f, .65f), w = r.range(.007f, .012f), hu = r.range(0, .55f); if (lod && i % 3) continue; blade(M, {{std::cos(a) * d, std::sin(a) * d, -.02f}, norm(V3{std::cos(a) * .7f + .6f, std::sin(a) * .7f, 0}), h, lean, lod ? w * 2.5f : w, lo, mix(hi, lo, hu), 2, .22f, .6f}); }
}
static void schlackenkissen(int v, int lod, Geo& g) { // Schlackenkissen: blasige Brocken, auf den aeltesten sitzt schon gelbes Moos
	Kit k = bench(g, 5651u + uint32_t(v)); Rng& r = k.rng; const Col m0 = hex(0x34361a), m1 = hex(0x62642e);
	for (int i = 0; i < 5; ++i) { const float a = 1.5f * float(i) + float(v) + r.range(-.3f, .3f), R = i ? r.range(.10f, .19f) : r.range(.24f, .30f), d = i ? .24f + R * .5f : 0.f, h = R * r.range(.55f, .85f), sq = r.range(.75f, 1.f); const V3 c{std::cos(a) * d, std::sin(a) * d, -.02f}; if (lod && i > 2) continue; mound(k, Mat::Leather, c, {R, R * sq, h}, lod ? 6 : i ? 8 : 11, lod ? 2 : 3, scoria, uint32_t(i * 3 + v) + 5u, .34f, .3f);
		if ((i + v) % 2 == 0) { Mesh m = dome(lod ? 5 : 8, 2, [&](float w, float t) { const float q = std::cos(t * kPi * .5f) * (1 + .18f * std::sin(w * 3 + float(i))); return c + V3{std::cos(w) * R * .62f * q, std::sin(w) * R * .55f * q, h * (.78f + .30f * std::sin(t * kPi * .5f))}; }); m.smoothNormals(); for (Vertex& q : m.v) q.c = al(mix(m0, m1, sat(.3f + .6f * vnoise3(q.p * 19.f, 3))), .02f); g[Mat::Foliage].append(m); } }
}
static void aschenstern(int v, int lod, Geo& g) { // Aschenstern: graue Rosetten, bleiche Sterne mit einem Herz aus Glut
	Kit k = bench(g, 5701u + uint32_t(v)); Rng& r = k.rng; Mesh& M = g[Mat::Foliage]; const Col lo = hex(0x2f3a2c), hi = hex(0x8a9a7c), pet = v == 1 ? hex(0xf2d9a8) : hex(0xeeeade);
	for (int i = 0; i < 4; ++i) { const float a = 2.1f * float(i) + float(v), d = i ? r.range(.15f, .26f) : 0.f, R = i ? r.range(.06f, .09f) : .12f; const V3 c{std::cos(a) * d, std::sin(a) * d, .012f}; const int n = lod ? 5 : 9; for (int j = 0; j < n; ++j) { const float w = kTau * float(j) / float(n) + a; leaf(M, {c, V3{std::cos(w), std::sin(w), .5f}, {0, 0, 1}, R, R * .40f, lo, hi, 2, -.5f, 0, .6f, 0, .02f}); }
		if (i == 3 && v == 0) continue; const float H = r.range(.10f, .20f); const V3 t = c + V3{.04f, r.range(-.03f, .03f), H}; strand(M, {c, t}, .003f, .002f, hex(0x5a4a3c), 0, .4f); star(M, t, norm(V3{.3f, .2f * std::sin(a), 1}), lod ? .060f : .042f, lod ? 5 : 8, .20f, hex(0xf08a1c), pet, .4f, a); }
}
static void schwefelkruste(int v, int lod, Geo& g) { // Schwefelkruste um eine Dampfritze: gelber Rand, in der Mitte ein dunkles Loch
	Kit k = bench(g, 5751u + uint32_t(v)); Rng& r = k.rng; const float R = .85f + .22f * float(v), ph = r.range(0, 9); const int seg = lod ? 10 : 22; auto rim = [&](float w) { return R * (1 + .18f * std::sin(w * 2 + ph) + .12f * std::sin(w * 3 - ph * 2) + .08f * std::sin(w * 7 + ph)); };
	Mesh m = dome(seg, lod ? 3 : 6, [&](float w, float t) { const float q = 1 - t, a = rim(w) * q, x = std::cos(w) * a, y = std::sin(w) * a; return V3{x, y, t <= 0 ? -.05f : .03f + .10f * smooth(.10f, .34f, q) * smooth(1.f, .55f, q) + .03f * fbm(x * 4, y * 4, 2, 7) - .07f * smooth(.14f, .0f, q)}; });
	const Col dark = hex(0x1c1814), y0 = hex(0x55491f), y1 = hex(0x7d7038), pale = hex(0x9a9474); dress(k, Mat::Leather, m, [&](V3 p, V3 n) { const float q = len(p.xy()) / rim(std::atan2(p.y, p.x)); Col c = mix(dark, mix(y0, y1, sat(.3f + .7f * vnoise3(p * 7.f, 4))), smooth(.05f, .26f, q)); c = mix(c, pale, .6f * smooth(.6f, .95f, q) * smooth(.35f, .65f, vnoise3(p * 11.f, 8))); c.a = clampf(.6f + .4f * n.z, .4f, 1) * smooth(-.1f, .2f, q); return c; }, .3f);
	for (int i = 0; i < (lod ? 2 : 6); ++i) { const float a = r.range(0, kTau), d = R * r.range(.3f, .9f), L = r.range(.06f, .14f); shard(k, Mat::Leather, {std::cos(a) * d, std::sin(a) * d, .03f}, {std::cos(a) * .3f, std::sin(a) * .3f, 1}, L, L * .34f, 4, hex(0x62571f), hex(0x90854c), .55f, a); } // Schwefelnadeln
}
static void geroell(int v, int lod, Geo& g) { // Schlackenbrocken, wie sie der Berg ausgeworfen hat
	Kit k = bench(g, 5801u + uint32_t(v)); Rng& r = k.rng; const int n = 7;
	for (int i = 0; i < n; ++i) { const float a = 2.4f * float(i) + r.range(-.5f, .5f), d = 1.0f * std::sqrt((float(i) + .3f) / float(n)), R = r.range(.07f, .20f) * (i == 0 ? 1.7f : 1.f), yw = r.range(0, kTau), tl = r.range(-.5f, .5f); if (lod && i % 3) continue; Poly q = Poly::box({-R, -R * .8f, -R * .5f}, {R, R * .8f, R * .5f}); Rng e(uint32_t(i + v * 11) + 3u); q.chip(e, 8, R * .9f); q.move({{std::cos(a) * d, std::sin(a) * d, R * .10f}, qYaw(yw) * Quat::axis({1, 0, 0}, tl)}); put(k, Mat::Leather, q, (i + v) % 3 ? scoria : basalt); }
}
static void feuerkraut(int v, int lod, Geo& g) { // Feuerkraut: das Erste nach dem Brand, hohe Kerzen in Rosa und Purpur
	Kit k = bench(g, 5851u + uint32_t(v)); Rng& r = k.rng; Mesh& M = g[Mat::Foliage]; const Col lo = hex(0x243a1c), hi = hex(0x6f9340), f0 = v == 1 ? hex(0x9a3f8a) : hex(0xb04a86), f1 = v == 1 ? hex(0xe29ad6) : hex(0xf0a2c4); const int n = 3 + v;
	for (int i = 0; i < n; ++i) { const float a = kTau * float(i) / float(n) + r.range(-.4f, .4f), d = i ? r.range(.08f, .24f) : 0.f, H = r.range(.7f, 1.15f), lx = r.range(-.08f, .14f), ly = r.range(-.08f, .08f); const V3 b{std::cos(a) * d, std::sin(a) * d, 0}, t = b + V3{lx + .05f, ly, H}; const Pts q{b, mix(b, t, .5f) + V3{-.02f, 0, .03f}, t}; if (lod && i > 2) continue; strand(M, q, .008f, .004f, mix(lo, hi, .4f), .03f, .7f); Rng e(uint32_t(i) + 31u);
		const int nl = lod ? 3 : 6; for (int j = 0; j < nl; ++j) { const float u = .08f + .50f * float(j) / float(nl), w = 2.4f * float(j) + a, l = e.range(.11f, .17f) * (lod ? 1.5f : 1.f); leaf(M, {along(q, u), norm(V3{std::cos(w), std::sin(w), .25f}), {0, 0, 1}, l, l * (lod ? .34f : .20f), lo, hi, 2, -.5f, .2f, .45f, u * .5f, u * .7f}); }
		const int nf = lod ? 4 : 9; for (int j = 0; j < nf; ++j) { const float u = .58f + .42f * float(j) / float(nf), w = 2.4f * float(j) + a * 2; const V3 o{std::cos(w), std::sin(w), .35f}; star(M, along(q, u) + o * (.035f * (1.3f - u)), o, (lod ? .066f : .044f) * (1.45f - u), 3, .25f, f0, f1, .5f + .3f * u, w); } }
}

// ------------------------------------------------------------------ Felsen
static Poly pipe(Rng& e, float R, float z0, float z1, float turn, float tilt) { // Basaltsaeule mit schraeg gebrochenem Kopf
	Poly q = Poly::prism(6, R, z0, z1, turn, e.range(.86f, 1.f)); const float a = e.range(0, kTau); const V3 d = norm(V3{std::cos(a) * tilt, std::sin(a) * tilt, 1}); q.cut(d, q.reach(d) - e.range(.15f, .9f) * 1.8f * R * tilt); return q;
}
static void basaltsaeulen(int v, int lod, Geo& g) { // Basaltsaeulen: sechseckige Pfeiler, dicht an dicht, oben in Stufen gebrochen
	Kit k = bench(g, 5901u + uint32_t(v)); Rng& r = k.rng; const float R = v == 1 ? .46f : .40f, dx = R * 1.74f, dy = R * 1.52f, keep = (v == 1 ? 2.3f : 2.0f) * R * 2.4f; int c = 0;
	for (int j = -2; j <= 2; ++j) for (int i = -2; i <= 2; ++i) {
		const float x = (float(i) + (j & 1 ? .5f : 0.f)) * dx, y = float(j) * dy, q = hash2(i + 7, j + 9, uint32_t(v) + 31u), dd = std::sqrt(x * x + y * y * 1.3f); float h; if (dd > keep * (.75f + .35f * q)) continue;
		if (v == 0) h = 3.6f * std::pow(sat(1 - dd / (keep * 1.05f)), .7f) + 1.0f * q + .25f; else if (v == 1) h = .35f + 1.5f * sat(.5f + x / (keep * 1.6f)) * (.6f + .7f * q); else h = 2.2f * sat(1 - dd / (keep * 1.1f)) + 1.4f * q * q + .3f;
		h = std::floor(h / .3f + .5f) * .3f + .06f * q; Rng e(uint32_t(c++) * 13u + uint32_t(v) + 3u); const Xf at{{x, y, 0}, v == 2 ? Quat::axis({.3f, 1, 0}, .16f) : Quat{}}; Poly p = pipe(e, R * (.96f + .10f * q), -1.1f, h, .5236f, .5f); p.move(at); solid(k, Mat::Rock, Poly::prism(4, R * .95f, -1.1f, h - .05f, .785f).move(at)); if (!lod && h > 1.2f) { Rng ch(uint32_t(c) + 5u); p.chamfer(ch, .035f, .7f); } put(k, Mat::Leather, p, basalt, {0, 0, 1}, 0); }
	for (int i = 0; i < (lod ? 2 : 5); ++i) { const float a = 2.4f * float(i) + float(v), d = r.range(1.9f, 2.7f), L = r.range(.35f, .9f), yw = a + r.range(-.6f, .6f), tl = 1.5f + r.range(-.2f, .2f); Rng e(uint32_t(i) + 77u); Poly p = pipe(e, R * .9f, -L, L, .3f, .4f); p.move({{std::cos(a) * d, std::sin(a) * d, R * .62f}, qYaw(yw) * Quat::axis({0, 1, 0}, tl)}); put(k, Mat::Leather, p, basalt); } // abgebrochene Stuecke liegen davor
}
static void lavablock(int v, int lod, Geo& g) { // ausgeworfener Block: schwarz, kantig, Asche liegt darauf
	Kit k = bench(g, 5951u + uint32_t(v)); Rng& r = k.rng; struct B { V3 c, h; float yaw, tilt; };
	const std::vector<B> bl = v == 0 ? std::vector<B>{{{0, 0, .62f}, {1.25f, .95f, .95f}, .3f, .14f}, {{1.2f, -.7f, .25f}, {.62f, .55f, .50f}, 1.1f, -.2f}, {{-1.05f, .75f, .18f}, {.5f, .45f, .40f}, .2f, .25f}} : v == 1 ? std::vector<B>{{{0, 0, 1.15f}, {.80f, .74f, 1.55f}, .6f, .16f}, {{.85f, .6f, .40f}, {.6f, .52f, .72f}, .1f, .3f}} : std::vector<B>{{{0, 0, .26f}, {1.6f, 1.1f, .55f}, .1f, .08f}, {{.4f, .25f, .88f}, {.85f, .65f, .42f}, .5f, -.08f}, {{-1.5f, -.6f, .15f}, {.45f, .40f, .32f}, .9f, .3f}};
	for (size_t i = 0; i < bl.size(); ++i) { const B& b = bl[i]; Poly q = Poly::box(b.h * -1.f, b.h); Rng e(uint32_t(v * 7) + uint32_t(i) + 51u); q.chip(e, 17, b.h.x * .72f, -.35f); q.move({b.c, Quat::axis({.3f, 1, 0}, b.tilt) * qYaw(b.yaw)}); solid(k, Mat::Rock, q); if (!lod) { Rng c(7u + uint32_t(i)); q.chamfer(c, .05f, .9f); q.chip(c, 4, .10f); } put(k, Mat::Leather, q, i ? scoria : basalt, {.2f, .1f, 1}, lod ? 0 : .8f); if (i < 2) cover(k, Mat::Leather, q, .10f, .80f, lod ? 7 : 13, lod ? 2 : 3, dust, uint32_t(i) + 3u, .30f); }
	for (int i = 0; i < (lod ? 2 : 5); ++i) { const float a = r.range(0, kTau), d = r.range(1.2f, 1.9f), L = r.range(.10f, .26f); shard(k, Mat::Crystal, {std::cos(a) * d, std::sin(a) * d, -.03f}, {std::cos(a) * .5f, std::sin(a) * .5f, 1}, L, L * .30f, 4, glutLo(), glutHi(), .5f, a); } // Glutsplitter
}
static void schlot(int v, int lod, Geo& g) { // Dampfschlot: ein Kegel aus Spritzern, innen glueht es
	Kit k = bench(g, 6001u + uint32_t(v)); Rng& r = k.rng; const float H = v == 0 ? 1.7f : v == 1 ? 2.6f : 1.1f, S = v == 0 ? 1.0f : v == 1 ? .85f : 1.25f; const float rr[7] = {1.30f, 1.0f, .78f, .60f, .47f, .40f, .37f}; Limb o; o.seg = lod ? 7 : 13; o.lump = .34f; o.flute = .10f; o.ribs = 5; o.twist = 1.5f; o.seed = 5u + uint32_t(v); Pts p; const V3 top{.10f * H, .04f, H};
	for (int i = 0; i < 7; ++i) { const float t = float(i) / 6; p.push_back(mix(V3{0, 0, -.35f}, top, t)); o.rad.push_back(rr[i] * S); } if (lod) { p = {p[0], p[2], p[4], p[6]}; o.rad = {o.rad[0], o.rad[2], o.rad[4], o.rad[6]}; }
	limb(k, Mat::Leather, p, o, [&](V3 q, V3 n) { const Col c = scoria(q, n); return mix(c, al(hex(0xb89a30), c.a), .55f * smooth(H * .55f, H, q.z) * smooth(.3f, .6f, vnoise3(q * 5.f, 2))); }); solid(k, Mat::Rock, Poly::prism(6, S * .75f, -.3f, H * .9f));
	disc(k.g[Mat::Crystal], top + V3{0, 0, .10f * S}, {0, 0, 1}, S * .30f, lod ? 5 : 8, glutHi(), glutLo(), .3f);
	for (int i = 0; i < (lod ? 3 : 7); ++i) { const float a = 2.4f * float(i), d = S * r.range(1.2f, 1.8f), R = r.range(.08f, .2f); mound(k, Mat::Leather, {std::cos(a) * d, std::sin(a) * d, -.02f}, {R, R * .8f, R * .6f}, 6, 2, scoria, uint32_t(i) + 9u, .3f, .3f); }
}

// ------------------------------------------------------------------ Wahrzeichen
static void basaltorgel(int v, int lod, Geo& g) { // Basaltorgel: Pfeiler wie Orgelpfeifen, hinten in der Mitte am hoechsten, davor eine Treppe aus abgebrochenen Stuempfen
	Kit k = bench(g, 6101u + uint32_t(v)); Rng& r = k.rng; const float R = 1.02f, dx = R * 1.74f, dy = R * 1.52f, A = v ? 8.6f : 10.2f, B = v ? 6.2f : 5.0f, top = v ? 11.5f : 14.5f; int c = 0;
	for (int j = -5; j <= 5; ++j) for (int i = -7; i <= 7; ++i) {
		const float x = (float(i) + (j & 1 ? .5f : 0.f)) * dx, y = float(j) * dy, q = hash2(i + 17, j + 19, uint32_t(v) + 61u), e2 = sqr(x / A) + sqr(y / B); if (e2 > .9f + .25f * q) continue;
		const float t = sat((y + B) / (2 * B)), side = std::pow(sat(1 - sqr(x / A)), .8f); float h = .5f + top * std::pow(t, 1.7f) * side * (v ? .75f + .25f * std::cos(x * .9f) : 1.f) + 1.3f * q; h = std::floor(h / .45f + .5f) * .45f + .08f * q;
		Rng e(uint32_t(c++) * 13u + uint32_t(v) + 3u); const Xf at{{x, y + B * .1f, 0}, Quat{}}; Poly p = pipe(e, R * (.97f + .08f * q), -2.2f, h, .5236f, .45f); p.move(at); solid(k, Mat::Rock, Poly::prism(4, R * .95f, -2.2f, h - .1f, .785f).move(at)); if (!lod && h > 6) { Rng ch(uint32_t(c) + 5u); p.chamfer(ch, .07f, .7f); } put(k, Mat::Leather, p, basalt, {0, 0, 1}, 0); if (!lod && c % 4 == 0) cover(k, Mat::Leather, p, .09f, .8f, 6, 2, dust, uint32_t(c), .5f); }
	for (int i = 0; i < 11; ++i) { const float a = r.range(-2.6f, -.5f), d = r.range(.9f, 1.25f), L = r.range(.7f, 2.0f), yw = r.range(0, kTau), tl = 1.5f + r.range(-.25f, .25f); Rng e(uint32_t(i) + 77u); Poly p = pipe(e, R * .92f, -L, L, .3f, .4f); p.move({{std::cos(a) * A * d, std::sin(a) * B * d * 1.3f, R * .66f}, qYaw(yw) * Quat::axis({0, 1, 0}, tl)}); if (L > 1.2f) solid(k, Mat::Rock, p); if (lod && i % 2) continue; put(k, Mat::Leather, p, basalt); } // was herunterbrach
	for (int i = 0; i < 8; ++i) { const float a = r.range(0, kTau), d = r.range(.5f, 1.f), L = r.range(.2f, .5f); if (lod && i % 2) continue; shard(k, Mat::Crystal, {std::cos(a) * A * d * .8f, -B * .6f + std::sin(a) * 2, -.04f}, {std::cos(a) * .4f, std::sin(a) * .4f, 1}, L, L * .28f, 4, glutLo(), glutHi(), .5f, a); }
}
// ------------------------------------------------------------------ Grosse Formen, die den Hang von weitem gliedern
static void blockfeld(int v, int lod, Geo& g) { // Blockfeld: was der Berg ausgeworfen hat, liegt in Haufen; von weitem ein dunkler Fleck am Hang
	Kit k = bench(g, 5951u + uint32_t(v) * 7u); Rng& r = k.rng; const int n = 11 + 2 * v; const float A = v == 1 ? 7.f : 5.f, B = v == 1 ? 3.6f : 4.4f;
	for (int i = 0; i < n; ++i) { const float a = 2.4f * float(i) + r.range(-.4f, .4f), d = std::sqrt((float(i) + .4f) / float(n)), R = r.range(.55f, 1.3f) * (i < 3 ? 1.8f : 1.f), sq = r.range(.6f, 1.f), hh = r.range(.5f, 1.f), yw = r.range(0, kTau), tl = r.range(-.3f, .3f); Poly q = Poly::box({-R, -R * sq, -R * hh}, {R, R * sq, R * hh}); Rng e(uint32_t(i * 7 + v) + 3u); q.chip(e, 9, R * .7f, -.3f); q.move({{std::cos(a) * A * d, std::sin(a) * B * d, R * hh * .45f}, qYaw(yw) * Quat::axis({1, 0, 0}, tl)}); if (R > 1.1f) solid(k, Mat::Rock, q); if (lod && R < .8f) continue; put(k, Mat::Leather, q, (i + v) % 3 ? basalt : scoria); if (!lod && i % 3 == 0) cover(k, Mat::Leather, q, .08f, .8f, 6, 2, dust, uint32_t(i), .4f); }
}
static void felsband(int v, int lod, Geo& g) { // Felsband: eine Stufe aus Basalt quer im Hang; oben liegt Asche, am Fuss Schutt, und in der Fuge glueht es
	Kit k = bench(g, 5961u + uint32_t(v) * 7u); Rng& r = k.rng; const int n = 5 + v; const float L = 3.f, X = float(n) * L * .46f;
	for (int i = 0; i < n; ++i) { const float x = (float(i) - float(n - 1) * .5f) * L * .92f + r.range(-.3f, .3f), y = r.range(-.5f, .5f), H = r.range(1.6f, 3.4f) * (v == 2 ? 1.3f : 1.f), W = r.range(1.4f, 2.2f), D = r.range(1.1f, 1.8f), yw = r.range(-.25f, .25f); Poly q = Poly::box({-W, -D, -1.2f}, {W, D, H}); Rng e(uint32_t(i * 5 + v) + 3u); q.chip(e, 8, W * .5f, -.1f); q.move({{x, y, 0}, qYaw(yw)}); solid(k, Mat::Rock, q); put(k, Mat::Leather, q, basalt, {0, 0, 1}, lod ? 0.f : 1.4f); if (!lod || i % 2 == 0) cover(k, Mat::Leather, q, .10f, .85f, lod ? 5 : 8, lod ? 1 : 2, dust, uint32_t(i) + 5u, .4f); }
	for (int i = 0; i < 9; ++i) { const float x = r.range(-X, X), y = -r.range(1.7f, 3.2f), R = r.range(.25f, .7f), yw = r.range(0, kTau); if (lod && i % 3) continue; Poly q = Poly::box({-R, -R * .8f, -R * .5f}, {R, R * .8f, R * .5f}); Rng e(uint32_t(i) + 41u); q.chip(e, 7, R * .8f); q.move({{x, y, R * .15f}, qYaw(yw)}); put(k, Mat::Leather, q, i % 2 ? scoria : basalt); } // Schutt am Fuss
	Pts c; const int m = lod ? 4 : 10; const float ph = r.range(0, kTau); for (int j = 0; j <= m; ++j) { const float t = float(j) / float(m); c.push_back({mix(-X, X, t) * .8f, -1.9f + .35f * std::sin(t * 7 + ph), .06f}); } ribbon(k.g[Mat::Crystal], c, {0, 1, 0}, [&](float t) { return (lod ? .16f : .09f) * (.3f + .7f * std::sin(kPi * t)); }, glutLo(), glutHi(), .7f, 1.f, {0, 0, 1});
}
static void lavazunge(int v, int lod, Geo& g) { // Lavazunge: erstarrter Strom, schwarz und gewulstet; in den Rissen glueht es noch
	Kit k = bench(g, 5971u + uint32_t(v) * 7u); Rng& r = k.rng; const float A = v == 1 ? 8.5f : 6.5f, B = v == 2 ? 3.6f : 2.6f, H = .55f, ph = r.range(0, 9);
	auto rim = [&](float w) { return 1 + .16f * std::sin(w * 3 + ph) + .10f * std::sin(w * 5 - ph) + .07f * std::sin(w * 9 + ph * 2); };
	auto top = [&](float x, float y) { const float w = std::atan2(y / B, x / A), q = std::sqrt(x * x / (A * A) + y * y / (B * B)) / rim(w), t = sat(1 - q); return H * std::pow(std::sin(std::min(1.f, t * 2.4f) * kPi * .5f), .6f) * (.6f + .5f * vnoise(x * .9f + ph, y * 1.6f, 4)) + .10f * std::sin(x * 2.6f + y * .8f) * smooth(0.f, .2f, t); };
	Mesh m = dome(lod ? 12 : 26, lod ? 3 : 6, [&](float w, float t) { const float q = (1 - t) * rim(w), x = std::cos(w) * A * q, y = std::sin(w) * B * q; return V3{x, y, t <= 0 ? -.35f : top(x, y)}; });
	dress(k, Mat::Leather, m, [&](V3 p, V3 n) { const float rope = .5f + .5f * std::sin(p.x * 5.f + 2.f * vnoise(p.x, p.y * 2, 3)); Col c = mix(hex(0x0e0d0f), hex(0x39312f), sat(.3f * rope + .5f * vnoise3(p * 1.3f, 6))); c = mix(c, hex(0x56342a), .4f * smooth(.6f, .8f, vnoise3(p * .6f, 9))); c.a = clampf(.55f + .45f * n.z, .4f, 1); return c; }, .3f);
	const int nc = 4 + v; for (int i = 0; i < nc; ++i) { const float y0 = B * r.range(-.5f, .5f), x0 = A * r.range(-.7f, .1f), L = A * r.range(.35f, .7f), wig = r.range(.2f, .5f), w = r.range(.05f, .11f), p2 = r.range(0, kTau); if (lod && i % 2) continue; Pts q; const int nn = lod ? 4 : 9; for (int j = 0; j <= nn; ++j) { const float t = float(j) / float(nn), x = x0 + L * t, y = y0 + wig * std::sin(t * 6 + p2); q.push_back({x, y, top(x, y) + .04f}); } ribbon(k.g[Mat::Crystal], q, {0, 1, 0}, [&](float t) { return (lod ? w * 2 : w) * (.25f + .75f * std::sin(kPi * t)); }, glutLo(), glutHi(), .7f, 1.f, {0, 0, 1}); } // Glutrisse
}
static void flechte(int v, int lod, Geo& g) { // Flechten und Moos: das Erste, was die Asche faerbt; von weitem Flecken in Schwefelgruen, Moos und Rost
	Kit k = bench(g, 5981u + uint32_t(v)); Rng& r = k.rng; Mesh& M = g[Mat::Foliage]; const float R = 2.4f + .5f * float(v), ph = r.range(0, 9); const Col c0 = v == 0 ? hex(0x45472b) : v == 1 ? hex(0x26361e) : hex(0x55322a), c1 = v == 0 ? hex(0x73734a) : v == 1 ? hex(0x45592a) : hex(0x74482e);
	auto rim = [&](float w) { return R * (1 + .24f * std::sin(w * 2 + ph) + .16f * std::sin(w * 3 - ph * 2) + .10f * std::sin(w * 5 + ph)); };
	Mesh m = dome(lod ? 10 : 18, lod ? 2 : 3, [&](float w, float t) { const float a = rim(w) * (1 - t); return V3{std::cos(w) * a, std::sin(w) * a, t <= 0 ? -.14f : .04f + .08f * t}; }); m.smoothNormals(); for (Vertex& q : m.v) q.c = al(mix(c0, c1, sat(.15f + .85f * vnoise3(q.p * 1.1f + V3{ph, 0, 0}, 5))), 0); M.append(m);
	for (int i = 0; i < 16; ++i) { const float a = 2.4f * float(i) + r.range(-.4f, .4f), d = .8f * std::sqrt((float(i) + .5f) / 16), S = r.range(.14f, .24f), tn = r.f(); if (lod && i % 4) continue; star(M, {std::cos(a) * rim(a) * d, std::sin(a) * rim(a) * d, .15f}, {0, 0, 1}, lod ? S * 2.4f : S, 6, .25f, mix(c0, c1, tn) * .8f, mix(c0, c1, tn) * 1.3f, 0, a); } // Polster
}
static void schotter(int v, int lod, Geo& g) { // Schotterfeld: dunkler Schutt, der den Hang herunterkam
	Kit k = bench(g, 5991u + uint32_t(v)); Rng& r = k.rng; const float R = 3.2f + .6f * float(v), ph = r.range(0, 9); auto rim = [&](float w) { return R * (1 + .2f * std::sin(w * 2 + ph) + .14f * std::sin(w * 3 - ph) + .1f * std::sin(w * 6 + ph)); };
	Mesh m = dome(lod ? 10 : 16, lod ? 2 : 3, [&](float w, float t) { const float a = rim(w) * (1 - t); return V3{std::cos(w) * a, std::sin(w) * a, t <= 0 ? -.16f : .05f + .09f * t}; }); dress(k, Mat::Leather, m, [&](V3 p, V3) { Col c = mix(hex(0x161517), hex(0x47413f), sat(.2f + .8f * vnoise3(p * 1.6f + V3{ph, 0, 0}, 6))); c.a = .9f; return c; }, .2f);
	for (int i = 0; i < 12; ++i) { const float a = 2.4f * float(i) + r.range(-.4f, .4f), d = .85f * std::sqrt((float(i) + .4f) / 12), S = r.range(.14f, .42f), yw = r.range(0, kTau), tl = r.range(-.4f, .4f); if (lod && i % 4) continue; Poly q = Poly::box({-S, -S * .8f, -S * .5f}, {S, S * .8f, S * .5f}); Rng e(uint32_t(i + v * 11) + 3u); q.chip(e, 7, S * .9f); q.move({{std::cos(a) * rim(a) * d, std::sin(a) * rim(a) * d, S * .2f}, qYaw(yw) * Quat::axis({1, 0, 0}, tl)}); put(k, Mat::Leather, q, i % 3 ? basalt : scoria); }
}
} // namespace aether::sculpt::asche

namespace aether::flora {
void addAsche(std::vector<PlantKind>& l) {
	using namespace sculpt::asche; const auto T = PlantLayer::Tree, S = PlantLayer::Shrub, R = PlantLayer::Rock, K = PlantLayer::Mark, H = PlantLayer::Herb;
	{ Habit h; h.per = 120; h.size = {.72f, 1.35f}; h.wood = {.3f, 1}; h.slope = {0, 1.1f}; h.patch = .25f; h.grain = 50; h.lean = .06f; h.way = 2; h.hue = .05f; put(l, {"asche.kohleiche", kAsche, 3, 3.3f, 8.4f, true, false, 900, .40f, T, hex(0xff8a2a, .35f)}, kohleiche, h); }
	{ Habit h; h.per = 330; h.size = {.7f, 1.4f}; h.wood = {.18f, 1}; h.slope = {0, 1.8f}; h.patch = .2f; h.grain = 60; h.lean = .1f; h.way = 2; h.hue = .05f; put(l, {"asche.brandstamm", kAsche, 3, 1.6f, 9.2f, true, false, 900, .28f, T, hex(0xff8a2a, .2f)}, brandstamm, h); }
	{ Habit h; h.per = 6; h.size = {.7f, 1.25f}; h.wood = {0, .75f}; h.slope = {0, .8f}; h.patch = .7f; h.grain = 44; h.group = 2; h.lean = .05f; h.way = 2; h.hue = .04f; put(l, {"asche.schwefelkerze", kAsche, 3, 1.5f, 6.2f, true, false, 800, .44f, T, hex(0x7fb0ff, .45f)}, schwefelkerze, h); }
	{ Habit h; h.per = 14; h.size = {.55f, 1.5f}; h.slope = {.10f, 2.2f}; h.patch = .5f; h.grain = 60; h.lean = .3f; h.group = 3; h.sink = .2f; h.way = 2; h.hue = 0; put(l, {"asche.obsidiandorn", kAsche, 3, 1.9f, 6.4f, true, false, 900, .42f, T}, obsidiandorn, h); }
	{ Habit h; h.per = 20; h.size = {.75f, 1.25f}; h.slope = {0, 1.1f}; h.patch = .65f; h.grain = 20; h.group = 3; h.lean = .2f; put(l, {"asche.feuerlilie", kAsche, 3, .7f, 1.2f, false, true, 170, 0, S}, feuerlilie, h); }
	{ Habit h; h.per = 45; h.size = {.7f, 1.3f}; h.slope = {0, 1.5f}; h.wood = {.1f, 1}; h.group = 2; h.lean = .2f; h.hue = .05f; put(l, {"asche.kohlebusch", kAsche, 3, .9f, 1.5f, false, true, 320, 0, S, hex(0xff8a2a, .2f)}, kohlebusch, h); }
	{ Habit h; h.per = 75; h.size = {.75f, 1.45f}; h.slope = {0, 1.7f}; h.patch = .45f; h.grain = 28; h.band = 3; h.wave = .22f; h.wind = .75f; h.lean = .35f; h.group = 2; put(l, {"asche.federgras", kAsche, 3, .7f, 1.5f, false, true, 360, 0, S}, federgras, h); }
	{ Habit h; h.per = 520; h.size = {.7f, 2.2f}; h.slope = {0, 2.0f}; h.patch = .45f; h.grain = 48; h.lean = 1; h.sink = .03f; h.hue = .06f; put(l, {"asche.heide", kAsche, 3, 2.3f, .6f, false, false, 440, 0, H}, heide, h); }
	{ Habit h; h.per = 420; h.size = {.7f, 1.8f}; h.slope = {0, 2.4f}; h.patch = .4f; h.grain = 30; h.lean = 1; h.hue = .05f; put(l, {"asche.flechte", kAsche, 3, 3.2f, .3f, false, false, 440, 0, H}, flechte, h); }
	{ Habit h; h.per = 110; h.size = {.7f, 1.7f}; h.slope = {.12f, 3.f}; h.patch = .45f; h.grain = 40; h.lean = 1; h.hue = 0; put(l, {"asche.schotter", kAsche, 3, 4.f, .5f, false, false, 440, 0, H}, schotter, h); }
	{ Habit h; h.per = 1300; h.size = {.7f, 1.5f}; h.slope = {0, 2.0f}; h.patch = .3f; h.grain = 16; h.lean = .6f; h.wind = .5f; put(l, {"asche.aschegras", kAsche, 3, .35f, .42f, false, true, 85, 0, H}, aschegras, h); }
	{ Habit h; h.per = 150; h.size = {.7f, 1.7f}; h.slope = {0, 2.4f}; h.patch = .5f; h.grain = 12; h.lean = .8f; h.hue = .05f; put(l, {"asche.schlackenkissen", kAsche, 3, .5f, .3f, false, false, 90, 0, H}, schlackenkissen, h); }
	{ Habit h; h.per = 200; h.size = {.8f, 1.4f}; h.slope = {0, 1.4f}; h.patch = .75f; h.grain = 11; h.lean = .8f; put(l, {"asche.aschenstern", kAsche, 2, .36f, .22f, false, true, 55, 0, H}, aschenstern, h); }
	{ Habit h; h.per = 30; h.size = {.7f, 1.4f}; h.slope = {0, .5f}; h.wood = {0, .7f}; h.patch = .85f; h.grain = 44; h.lean = 1; h.hue = .04f; put(l, {"asche.schwefelkruste", kAsche, 3, 1.3f, .2f, false, false, 120, 0, H}, schwefelkruste, h); }
	{ Habit h; h.per = 320; h.size = {.6f, 1.8f}; h.slope = {.08f, 3.f}; h.patch = .4f; h.grain = 22; h.lean = .9f; h.hue = 0; put(l, {"asche.geroell", kAsche, 3, 1.2f, .35f, false, false, 130, 0, H}, geroell, h); }
	{ Habit h; h.per = 70; h.size = {.75f, 1.3f}; h.slope = {0, 1.3f}; h.patch = .8f; h.grain = 15; h.group = 3; h.lean = .15f; put(l, {"asche.feuerkraut", kAsche, 3, .4f, 1.2f, false, true, 110, 0, H}, feuerkraut, h); }
	{ Habit h; h.per = 14; h.size = {.7f, 2.4f}; h.slope = {0, 2.2f}; h.patch = .55f; h.grain = 64; h.lean = .08f; h.sink = .35f; h.group = 3; h.hue = 0; put(l, {"asche.basaltsaeulen", kAsche, 3, 2.9f, 4.8f, true, false, 900, 0, R}, basaltsaeulen, h); }
	{ Habit h; h.per = 18; h.size = {.55f, 2.3f}; h.slope = {0, 3.f}; h.lean = .6f; h.sink = .14f; h.group = 3; h.hue = 0; put(l, {"asche.lavablock", kAsche, 3, 2.0f, 2.7f, true, false, 800, 0, R}, lavablock, h); }
	{ Habit h; h.per = 5; h.size = {.75f, 1.3f}; h.slope = {0, .55f}; h.wood = {0, .7f}; h.patch = .6f; h.grain = 44; h.lean = .1f; h.sink = .1f; h.hue = 0; put(l, {"asche.schlot", kAsche, 3, 1.9f, 2.7f, true, false, 700, 0, R, hex(0xff8a2a, .5f)}, schlot, h); }
	{ Habit h; h.per = 7; h.size = {.7f, 1.5f}; h.slope = {.08f, 3.f}; h.patch = .35f; h.grain = 80; h.lean = .7f; h.sink = .15f; h.hue = 0; put(l, {"asche.blockfeld", kAsche, 3, 6.5f, 3.f, true, false, 1000, 0, R}, blockfeld, h); }
	{ Habit h; h.per = 7; h.size = {.75f, 1.4f}; h.slope = {.18f, 3.f}; h.patch = .5f; h.grain = 60; h.wall = 1; h.lean = .15f; h.sink = .3f; h.hue = 0; put(l, {"asche.felsband", kAsche, 3, 8.5f, 4.6f, true, false, 1000, 0, R, hex(0xff8a2a, .3f)}, felsband, h); }
	{ Habit h; h.per = 5; h.size = {.8f, 1.5f}; h.slope = {.06f, 1.3f}; h.lean = 1; h.sink = .05f; h.hue = 0; put(l, {"asche.lavazunge", kAsche, 3, 8.5f, .9f, false, false, 1000, 0, R, hex(0xff8a2a, .5f)}, lavazunge, h); }
	{ Habit h; h.per = .30f; h.size = {.9f, 1.1f}; h.slope = {0, .16f}; h.lean = 0; h.way = 1; h.hue = 0; put(l, {"asche.basaltorgel", kAsche, 2, 12.5f, 16.5f, true, false, 1600, 0, K, hex(0xff9a3a, .6f)}, basaltorgel, h); }
}
} // namespace aether::flora
