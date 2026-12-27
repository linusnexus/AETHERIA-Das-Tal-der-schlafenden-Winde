// Wueste der Uhren: Sand, in dem ein Uhrwerk begraben liegt. Kakteen mit Taille wie Sanduhren, Palmen, deren Wedel Zeiger sind,
// Baeume, an denen Pendel haengen; dazwischen Zahnraeder, halb versunken, Salzkrusten und die Rippel, die der Wind zieht.
// Farben: Sand, Stroh, Messing, Rost mit Gruenspan, staubiges Gruen.
#include "Grow.h"
#include "Sculpt.h"

namespace aether::sculpt::uhr {
static Col sandc(V3 p, V3 n) { Col c = mix(hex(0x967c46), hex(0xae9556), sat(.3f + .5f * n.z + .3f * (vnoise3(p * 2.3f, 5) - .5f))); c.a = clampf(.8f + .2f * n.z, .7f, 1); return c; } // Flugsand in der Farbe des Bodens
static Col salt(V3 p, V3 n) { Col c = mix(hex(0x77715f), hex(0xb0aa98), sat(.2f + .8f * vnoise3(p * 6.f, 3))); c.a = clampf(.6f + .4f * n.z, .5f, 1); return c; }
static Col sandstone(V3 p, V3 n) { const float band = vnoise3(V3{p.z * 3.1f, 0, 0} + p * .12f, 7), w = vnoise3(p * 4.f, 2); Col c = mix(hex(0x5c3a24), hex(0x9a6e42), sat(.65f * band + .35f * w)); c = mix(c, hex(0xa88c5c), .5f * smooth(.5f, .9f, n.z)); c.a = shade(p, n); return c; } // Sandstein in Baendern
static Col rust(V3 p, V3) { const float q = vnoise3(p * 3.f, 5), w = vnoise3(p * 11.f, 9); Col c = mix(hex(0x2c1810), hex(0x7a3e1c), sat(.55f * q + .45f * w)); return mix(c, hex(0x2f5a4c), .6f * smooth(.62f, .8f, vnoise3(p * 1.7f, 3))); } // Rost mit Gruenspan
static Col brass(V3 p, V3 n) { const float q = vnoise3(p * 2.2f, 4); Col c = mix(hex(0x4a3414), hex(0x9a7630), sat(.35f + .5f * q + .2f * n.z)); return mix(c, hex(0x2f5a4c), .5f * smooth(.66f, .82f, vnoise3(p * 1.3f, 8))); }
static Col drywood(V3 q, V3 n) { const float c = vnoise3(q * V3{5, 5, 1.2f}, 4); return mix(hex(0x2a2018), hex(0x80705a), sat(.15f + .5f * c + .25f * n.z)); }

// Zahnrad in der Ebene quer zur z-Achse von at: Kranz, Zaehne, Speichen, Nabe
static void gear(Kit& k, Mat m, const Xf& at, float R, float T, int teeth, const Tone& tone, int lod, uint32_t seed) {
	const int n = lod ? 10 : 20; Pts c; for (int i = 0; i <= n; ++i) { const float a = kTau * float(i) / float(n); c.push_back(at.at({std::cos(a) * R * .84f, std::sin(a) * R * .84f, 0})); }
	Limb o; o.r0 = o.r1 = T; o.seg = 4; o.seed = seed; limb(k, m, c, o, tone);
	for (int i = 0; i < teeth; ++i) { if (lod && i % 2) continue; Poly t = Poly::box({R * .86f, -R * .075f, -T * .8f}, {R * 1.05f, R * .075f, T * .8f}); t.move({{0, 0, 0}, qYaw(kTau * (float(i) + .5f) / float(teeth))}); t.move(at); put(k, m, t, tone); }
	const int ns = 4 + int(seed % 2u); for (int i = 0; i < ns; ++i) { Poly s = Poly::box({R * .12f, -R * .05f, -T * .5f}, {R * .82f, R * .05f, T * .5f}); s.move({{0, 0, 0}, qYaw(kTau * float(i) / float(ns) + .3f)}); s.move(at); put(k, m, s, tone); }
	put(k, m, Poly::prism(lod ? 6 : 8, R * .2f, -T * 1.6f, T * 1.6f).move(at), tone);
}
// Zeiger einer Uhr: Schaft, der sich verjuengt, Raute oder Herz vor der Spitze, Auge am Fuss; liegt in der Ebene x-z von at und zeigt nach +z
static void hand(Kit& k, Mat m, const Xf& at, float L, float W, float T, const Tone& tone, bool spade, int lod) {
	Poly s = Poly::box({-W, -T, 0}, {W, T, L}); s.bend([&](V3 p) { return V3{p.x * mix(1.f, .22f, p.z / L), p.y, p.z}; }); s.move(at); solid(k, Mat::Rock, s); put(k, m, s, tone, {0, 0, 1}, lod ? 5.f : 1.6f);
	Poly rib = Poly::box({-W * .22f, -T * 1.5f, L * .08f}, {W * .22f, T * 1.5f, L * .66f}); rib.move(at); put(k, Mat::Iron, rib, rust, {0, 0, 1}, lod ? 5.f : 2.f);
	const float zc = L * (spade ? .70f : .80f), dw = W * (spade ? 3.f : 2.1f); Poly d = Poly::prism(4, dw, -T * .8f, T * .8f); d.move({{0, 0, 0}, Quat::axis({1, 0, 0}, kPi * .5f)}); d.bend([&](V3 p) { return V3{p.x, p.y, zc + p.z * (p.z > 0 ? 2.1f : spade ? .7f : 1.3f)}; }); d.move(at); put(k, m, d, tone);
	Pts c; const int n = lod ? 8 : 14; for (int i = 0; i <= n; ++i) { const float a = kTau * float(i) / float(n); c.push_back(at.at({std::cos(a) * W * 2.2f, 0, L * .07f + std::sin(a) * W * 2.2f})); } Limb o; o.r0 = o.r1 = T * 1.2f; o.seg = 4; o.seed = 5; limb(k, m, c, o, tone);
}
// Zeigerblatt: schmaler Schaft, vor der Spitze eine Raute; so sehen hier die Palmwedel aus
static void zeiger(Mesh& M, V3 p, V3 d, float L, float W, float droop, Col lo, Col hi, int lod, float mob) {
	d = norm(d); const V3 s = across(d), nn = norm(cross(s, d) + V3{0, 0, .3f}); static const float T[7] = {0, .22f, .44f, .62f, .74f, .84f, 1}, Wd[7] = {.42f, .36f, .32f, .28f, .28f, 1.f, 0}; const uint32_t o = uint32_t(M.v.size()); uint32_t c = 0;
	for (int i = 0; i < 7; ++i) { if (lod && (i == 1 || i == 3)) continue; const float t = T[i]; const V3 q = p + d * (L * t) - V3{0, 0, droop * L * t * t}; const Col col = al(mix(lo, hi, t), mob * t); M.add({q - s * (W * Wd[i]), nn, 0, t, col}); M.add({q + s * (W * Wd[i]), nn, 1, t, col}); ++c; }
	for (uint32_t i = 0; i + 1 < c; ++i) { const uint32_t a = o + i * 2; M.quad(a, a + 1, a + 3, a + 2); }
}

// ------------------------------------------------------------------ Baeume
static void sanduhrkaktus(int v, int lod, Geo& g) { // Sanduhrkaktus: zwei Baeuche und eine Taille; wer lange hinsieht, meint, im oberen werde es weniger
	Kit k = bench(g, 6101u + uint32_t(v) * 17u); Rng& r = k.rng; Mesh& M = g[Mat::Foliage];
	const Tone skin = [&](V3 p, V3 n) { const float q = vnoise3(p * V3{3, 3, .8f}, 4); Col c = mix(hex(0x35523a), hex(0x6f8c58), sat(.25f + .45f * q + .3f * n.z)); c = mix(c, hex(0x86865a), .35f * smooth(.6f, .85f, vnoise3(p * 1.1f, 7))); c.a = shade(p, n, .6f); return c; };
	struct Body { V3 p, d; float H, R; int waists; };
	const std::vector<Body> bs = v == 0 ? std::vector<Body>{{{0, 0, -.3f}, {.04f, .02f, 1}, 3.6f, .62f, 1}} : v == 1 ? std::vector<Body>{{{-.2f, 0, -.3f}, {-.05f, .03f, 1}, 4.6f, .56f, 1}, {{.85f, .3f, -.3f}, {.22f, .08f, 1}, 2.3f, .40f, 1}} : std::vector<Body>{{{0, 0, -.3f}, {.02f, -.04f, 1}, 5.6f, .52f, 2}};
	for (size_t b = 0; b < bs.size(); ++b) {
		const Body& B = bs[b]; const V3 d = norm(B.d), s = across(d), u = cross(d, s); const int n = lod ? 9 : 17; Pts p; std::vector<float> rad; const float ph = r.range(0, kTau);
		for (int i = 0; i < n; ++i) { const float t = float(i) / float(n - 1), w = std::fabs(std::cos(kPi * t * float(B.waists))); p.push_back(B.p + d * (B.H * t) + V3{.06f * std::sin(t * 5 + ph), .06f * std::cos(t * 4 + ph), 0}); rad.push_back(B.R * (.30f + .70f * std::pow(w, .7f)) * (1 - .85f * smooth(.93f, 1.f, t)) * (.8f + .2f * smooth(0.f, .08f, t))); }
		Limb o; o.rad = rad; o.r0 = rad[0]; o.r1 = rad.back(); o.seg = lod ? 8 : 14; o.ribs = 7; o.flute = .2f; o.lump = .06f; o.seed = uint32_t(v * 3) + uint32_t(b); limb(k, Mat::Leather, p, o, skin);
		Rng e(uint32_t(b) * 7u + uint32_t(v) + 3u); const int ns = lod ? 0 : 30; for (int i = 0; i < ns; ++i) { const float t = e.range(.05f, .9f), a = kTau * float(i % 7) / 7 + e.range(-.1f, .1f); const size_t j = size_t(t * float(n - 1)); const V3 out = s * std::cos(a) + u * std::sin(a); shard(k, Mat::Leather, p[j] + out * (rad[j] * .96f), norm(out + d * .2f), .15f, .013f, 3, hex(0x6a5a3a), hex(0xc8bc98), .5f, a); } // Stacheln
		const V3 top = p.back(); const int nf = lod ? 3 : 6; for (int i = 0; i < nf; ++i) { const float a = kTau * float(i) / float(nf) + ph; const V3 out = s * std::cos(a) + u * std::sin(a); star(M, top + out * (B.R * .22f) - d * .10f, norm(d + out * .7f), lod ? .2f : .13f, 8, .45f, hex(0xd8a23a), hex(0xf0e2c0), .2f, a); } // Bluetenkranz auf dem Scheitel
	}
	mound(k, Mat::Leather, {.2f, -.1f, -.06f}, {1.1f, .85f, .15f}, lod ? 6 : 9, lod ? 1 : 2, sandc, 7u + uint32_t(v));
}
static void zeigerpalme(int v, int lod, Geo& g) { // Zeigerpalme: jeder Wedel ein Zeiger; zwei junge stehen steil und zeigen eine Stunde, die es nie gab
	Kit k = bench(g, 6151u + uint32_t(v) * 19u); Rng& r = k.rng; Mesh& M = g[Mat::Foliage]; const float H = v == 0 ? 6.4f : v == 1 ? 8.2f : 4.8f, ln = r.range(.12f, .32f) * (v == 2 ? 1.8f : 1.f), ly = r.range(-.15f, .15f);
	const Pts p = wander(r, {0, 0, -.4f}, {ln, ly, 1}, H, 10, .03f, {-ln * .4f, 0, .5f}); const Tone bark = [&](V3 q, V3) { const float rg = .5f + .5f * std::sin(q.z * 14.f); return mix(hex(0x3a2a1a), hex(0x86683f), sat(.2f + .5f * rg + .2f * vnoise3(q * 3.f, 4))); };
	Limb o; o.r0 = .25f; o.r1 = .15f; o.seg = lod ? 5 : 8; o.root = .6f; o.hoop = true; o.lump = .1f; o.seed = uint32_t(v); limb(k, Mat::Bark, thin(p, lod ? 2 : 1), o, bark);
	const V3 top = p.back(); const Col lo = hex(0x243622), hi = hex(0x8a9a54); const int nf = 20;
	for (int i = 0; i < nf; ++i) { const float a = kTau * float(i) / float(nf) + r.range(-.12f, .12f), L = r.range(2.3f, 3.2f), up = i % 2 ? r.range(.7f, 1.3f) : r.range(-.05f, .5f), dr = r.range(.35f, .6f); if (lod && i % 2) continue; zeiger(M, top, {std::cos(a), std::sin(a), up}, L, lod ? .40f : .30f, dr, lo, hi, lod, .6f); }
	zeiger(M, top, {.25f, .1f, 1}, 2.7f, .2f, 0, hex(0x56662a), hex(0xb0a85c), lod, .4f); zeiger(M, top, {-.55f, -.3f, 1}, 1.8f, .22f, 0, hex(0x56662a), hex(0xb0a85c), lod, .4f);
	{ const float R = 3.f, ph = float(v) * 2.1f; Mesh m = dome(lod ? 9 : 16, lod ? 2 : 3, [&](float w, float t) { const float a = .45f * R * (1 + .2f * std::sin(w * 3 + ph) + .12f * std::sin(w * 5 - ph)) * (1 - t); return V3{std::cos(w) * a, std::sin(w) * a, t <= 0 ? -.14f : .04f + .10f * t}; }); m.smoothNormals(); for (Vertex& q : m.v) q.c = al(mix(hex(0x263a1e), hex(0x55733a), sat(.2f + .8f * vnoise3(q.p * 1.3f, 5))), 0); M.append(m); } // im Schatten der Palme haelt sich Gruen
	{ Rng e(uint32_t(v) + 71u); Mesh& G = g[Mat::Grass]; for (int i = 0; i < 40; ++i) { const float a = e.range(0, kTau), d = 2.6f * std::sqrt(e.f()), h = e.range(.25f, .6f), w = e.range(.01f, .016f), tn = e.f(); if (lod && i % 4) continue; blade(G, {{std::cos(a) * d, std::sin(a) * d, .02f}, norm(V3{std::cos(a), std::sin(a), 0}), lod ? h * 1.3f : h, h * .3f, lod ? w * 4 : w, hex(0x24361c), mix(hex(0x5a7a38), hex(0x8a9a4a), tn), 2, .25f, .7f}); } }
	if (lod) return;
	for (int i = 0; i < 8; ++i) { const float a = kTau * float(i) / 8 + .2f; const V3 out{std::cos(a), std::sin(a), 0}; shard(k, Mat::Bark, top - V3{0, 0, .28f} + out * .12f, norm(out + V3{0, 0, .6f}), .45f, .05f, 3, hex(0x3a2a1a), hex(0x86683f), .4f, a); } // alte Blattstiele
	for (int c = 0; c < 2; ++c) { const float a = 1.3f + 3.f * float(c); const V3 b = top + V3{std::cos(a) * .32f, std::sin(a) * .32f, -.38f}; strand(M, {top, b}, .01f, .006f, hex(0x8a6a2a), .1f, .3f); for (int j = 0; j < 6; ++j) shard(k, Mat::Glaze, b + V3{.07f * std::cos(float(j) * 2.4f), .07f * std::sin(float(j) * 2.4f), -.04f * float(j)}, {0, 0, -1}, .08f, .035f, 5, hex(0x5a2a12), hex(0xc8782a), .45f); } // Datteln
}
// Fiederwedel: Rippe im Bogen, zu beiden Seiten schmale Fiedern; mittel ein Dach aus zwei Streifen
static void wedel(Mesh& M, V3 p, V3 d, float L, float W, float droop, Col lo, Col hi, int n, int lod) {
	d = norm(d); const V3 s = norm(cross(d, std::fabs(d.z) > .97f ? V3{1, 0, 0} : V3{0, 0, 1})); auto at = [&](float t) { return p + d * (L * t) - V3{0, 0, droop * L * t * t}; }; auto tip = [&](float t) { return norm(d - V3{0, 0, 2 * droop * t}); }; const V3 up = norm(cross(s, tip(.5f)));
	if (lod) { for (float sd : {-1.f, 1.f}) { const uint32_t o = uint32_t(M.v.size()); for (int i = 0; i <= 3; ++i) { const float t = float(i) / 3, w = W * (i == 0 ? .25f : i == 1 ? 1.f : i == 2 ? .85f : .06f); M.add({at(t), up, .5f, t, al(mix(lo, hi, t), .6f * t)}); M.add({at(t) + s * (sd * w) - up * (w * .35f), up, 1, t, al(mix(lo, hi, t) * .85f, .6f * t)}); } for (uint32_t i = 0; i < 3; ++i) M.quad(o + i * 2, o + i * 2 + 1, o + i * 2 + 3, o + i * 2 + 2); } return; }
	for (int i = 0; i < n; ++i) { const float t = mix(.14f, .97f, float(i) / float(n - 1)), l = W * 1.25f * std::sin(kPi * mix(.22f, .93f, t)); const V3 b = at(t), f = tip(t), e = f * (L * .55f / float(n)); const Col c0 = al(mix(lo, hi, t * .5f), .5f * t), c1 = al(mix(lo, hi, .35f + .65f * t), .35f + .55f * t);
		for (float sd : {-1.f, 1.f}) { const V3 q = b + (s * sd + f * .75f) * l - up * (l * .38f); const V3 nn = norm(up + s * (sd * .35f)); const uint32_t o = uint32_t(M.v.size()); M.add({b - e, nn, 0, 0, c0}); M.add({b + e, nn, 1, 0, c0}); M.add({q, nn, .5f, 1, c1}); M.tri(o, o + 1, o + 2); } }
}
static void dattelpalme(int v, int lod, Geo& g) { // Dattelpalme: dichte Krone aus Fiederwedeln, darunter der duerre Rock der alten; steht in Hainen, wo das Grundwasser hoch liegt
	Kit k = bench(g, 6171u + uint32_t(v) * 19u); Rng& r = k.rng; Mesh& M = g[Mat::Foliage]; const float H = v == 0 ? 7.6f : v == 1 ? 9.8f : 5.4f, ln = r.range(-.22f, .22f) * (v == 2 ? 2.f : 1.f), ly = r.range(-.18f, .18f);
	const Pts p = wander(r, {0, 0, -.4f}, {ln, ly, 1}, H, 10, .03f, {-ln * .4f, 0, .5f}); const Tone bark = [&](V3 q, V3) { const float rg = .5f + .5f * std::sin(q.z * 17.f); return mix(hex(0x3f2f20), hex(0x8a7050), sat(.2f + .5f * rg + .25f * vnoise3(q * 3.f, 4))); };
	Limb o; o.r0 = .27f; o.r1 = .19f; o.seg = lod ? 5 : 8; o.root = .7f; o.hoop = true; o.lump = .12f; o.seed = uint32_t(v) + 9u; limb(k, Mat::Bark, thin(p, lod ? 2 : 1), o, bark);
	const V3 top = p.back(); const Col lo = hex(0x36522c), hi = v == 1 ? hex(0x9aa85a) : hex(0x86a052); const int nf = 24;
	for (int i = 0; i < nf; ++i) { const float u = float(i) / float(nf), a = 2.4f * float(i) + r.range(-.15f, .15f), L = r.range(2.7f, 3.5f) * mix(.75f, 1.f, sat(u * 2.5f)), up = mix(1.7f, -.18f, std::pow(u, .8f)), dr = r.range(.28f, .42f); if (lod && i % 2) continue; wedel(M, top + V3{0, 0, .12f - .3f * u}, {std::cos(a), std::sin(a), up}, L, lod ? .72f : .50f, dr, lo * mix(1.05f, .75f, u), mix(hi, hex(0xb29a5a), .5f * smooth(.75f, 1.f, u)), 8, lod); }
	for (int i = 0; i < 9; ++i) { const float a = kTau * float(i) / 9 + .2f, L = r.range(1.3f, 1.9f); if (lod && i % 3) continue; wedel(M, top - V3{0, 0, .35f}, {std::cos(a) * .55f, std::sin(a) * .55f, -1}, L, .42f, .05f, hex(0x5a4526), hex(0xa38a58), 5, lod); } // der Rock der alten Wedel
	if (!lod) for (int c = 0; c < 4; ++c) { const float a = 1.3f + 1.6f * float(c); const V3 b = top + V3{std::cos(a) * .55f, std::sin(a) * .55f, -.75f}; strand(M, {top, mix(top, b, .6f) + V3{0, 0, .18f}, b}, .014f, .008f, hex(0xb08a3a), .1f, .3f); for (int j = 0; j < 5; ++j) shard(k, Mat::Glaze, b + V3{.10f * std::cos(float(j) * 2.4f), .10f * std::sin(float(j) * 2.4f), -.07f * float(j)}, {0, 0, -1}, .14f, .05f, 4, hex(0x5a3212), hex(0xc8862a), .45f); } // Datteln
}
static void jungpalme(int v, int lod, Geo& g) { // junge Palme: Wedel gleich aus dem Sand, mannshoch; schliesst den Hain am Boden
	Kit k = bench(g, 6191u + uint32_t(v) * 19u); Rng& r = k.rng; Mesh& M = g[Mat::Foliage]; const int nf = 16 + 2 * v; const float S = v == 0 ? 1.f : v == 1 ? 1.25f : .8f;
	for (int i = 0; i < nf; ++i) { const float u = float(i) / float(nf), a = 2.4f * float(i) + r.range(-.2f, .2f), L = r.range(1.5f, 2.1f) * S, up = mix(2.2f, .35f, u), dr = r.range(.30f, .5f), tn = r.f(); if (lod && i % 2) continue; wedel(M, {std::cos(a) * .10f, std::sin(a) * .10f, -.05f}, {std::cos(a), std::sin(a), up}, L, lod ? .50f : .34f, dr, hex(0x30492a), mix(hex(0x7f9a4e), hex(0xa8a860), tn * .5f), 7, lod); }
}
static void oasenschilf(int v, int lod, Geo& g) { // Schilf: dichter Horst mit fahlen Fahnen, hoeher als ein Mensch
	Kit k = bench(g, 6211u + uint32_t(v) * 13u); Rng& r = k.rng; Mesh& G = g[Mat::Grass]; Mesh& M = g[Mat::Foliage]; const Col lo = hex(0x3a4a26), hi = v == 1 ? hex(0x9aa65a) : hex(0x84994e);
	for (int i = 0; i < 46; ++i) { const float a = r.range(0, kTau), d = .75f * std::sqrt(r.f()), h = r.range(1.0f, 1.9f), le = h * r.range(.1f, .4f), w = r.range(.014f, .024f), b = a + r.range(-.8f, .8f), hu = r.range(0, .4f); if (lod && i % 3) continue; blade(G, {{std::cos(a) * d, std::sin(a) * d, -.02f}, {std::cos(b), std::sin(b), 0}, h, le, lod ? w * 2.6f : w, lo, mix(hi, hex(0xb8a870), hu), lod ? 2 : 3, .3f, .8f}); }
	for (int i = 0; i < 8 + v; ++i) { const float a = 2.4f * float(i), d = .6f * std::sqrt(r.f()), h = r.range(1.7f, 2.3f), le = r.range(.1f, .35f), L = r.range(.30f, .45f); if (lod && i % 2) continue; const V3 b{std::cos(a) * d, std::sin(a) * d, 0}, t = b + V3{le, 0, h}; strand(M, {b, t}, .007f, .005f, hex(0x9a8a5a), .02f, .6f); leaf(M, {t, {.6f, 0, .7f}, {0, 0, 1}, lod ? L * 1.3f : L, L * (lod ? .38f : .26f), hex(0x9a8462), hex(0xd6c49a), lod ? 2 : 3, -.8f, .3f, .4f, .6f, 1.f}); }
}
static Col kaktushaut(V3 p, V3 n) { const float q = vnoise3(p * V3{4, 4, 1.4f}, 4); Col c = mix(hex(0x4a6a44), hex(0x98b074), sat(.25f + .45f * q + .3f * n.z)); c.a = shade(p, n, .6f); return c; }
static void feigenkaktus(int v, int lod, Geo& g) { // Feigenkaktus: Scheibe auf Scheibe, am Rand gelbe Blueten und dunkle Feigen
	Kit k = bench(g, 6231u + uint32_t(v) * 17u); Rng& r = k.rng; Mesh& M = g[Mat::Foliage]; struct Pad { V3 p, d; float R; int tief; }; std::vector<Pad> P; const int fuss = 3 + v % 2; for (int i = 0; i < fuss; ++i) { const float a = kTau * float(i) / float(fuss) + r.range(-.4f, .4f), R = r.range(.24f, .32f); P.push_back({{std::cos(a) * .22f, std::sin(a) * .22f, -.08f}, norm(V3{std::cos(a) * .45f, std::sin(a) * .45f, 1}), R, 0}); }
	for (size_t i = 0; i < P.size() && P.size() < 13; ++i) { const Pad q = P[i]; if (q.tief > 2) continue; const int n = q.tief == 0 ? 2 : 1 + int(r.f() * 1.6f); for (int j = 0; j < n; ++j) { const float a = r.range(0, kTau), t = r.range(.5f, .9f) * (j ? -1.f : 1.f), R = q.R * r.range(.78f, .95f); const V3 s = across(q.d); P.push_back({q.p + q.d * (q.R * 1.85f) + s * (t * q.R * .5f), norm(q.d + s * t + V3{std::cos(a) * .3f, std::sin(a) * .3f, .1f}), R, q.tief + 1}); } }
	for (size_t i = 0; i < P.size(); ++i) { const Pad& q = P[i]; const float a = r.range(0, kPi), dreh = r.range(-.2f, .2f); const V3 nq = norm(across(q.d) * std::cos(a) + cross(q.d, across(q.d)) * std::sin(a)), u = norm(cross(nq, q.d)); if (lod && i % 4 == 3) continue;
		Mesh& L = g[Mat::Leather]; const int sg = lod ? 5 : 9; const float T = q.R * .20f; const V3 c = q.p + q.d * q.R; for (float sd : {-1.f, 1.f}) { const uint32_t o = uint32_t(L.v.size()); L.add({c + nq * (sd * T), nq * sd, .5f, .5f, kaktushaut(c, nq * sd)}); for (int j = 0; j <= sg; ++j) { const float w = kTau * float(j) / float(sg); const V3 e = q.d * (std::cos(w) * q.R * 1.12f) + u * (std::sin(w) * q.R * .82f); const V3 nn = norm(nq * (sd * .6f) + e * (.8f / q.R)); L.add({c + e, nn, .5f + .5f * std::cos(w), .5f + .5f * std::sin(w), mix(kaktushaut(c + e, nn), hex(0xb8b47c), .25f)}); } for (uint32_t j = 0; j < uint32_t(sg); ++j) { if (sd > 0) L.tri(o, o + 2 + j, o + 1 + j); else L.tri(o, o + 1 + j, o + 2 + j); } }
		if (q.tief >= 1) for (int j = 0; j < (lod ? 1 : 3); ++j) { const float w = -.7f + .7f * float(j) + dreh; const V3 dir = norm(q.d * std::cos(w) + u * std::sin(w)), e = c + q.d * (std::cos(w) * q.R * 1.10f) + u * (std::sin(w) * q.R * .82f); if ((i + size_t(j)) % 3 == 0) star(M, e, dir, lod ? .12f : .075f, 5, .5f, hex(0xd8902a), hex(0xf0d27a), .1f, float(j)); else if (!lod) shard(k, Mat::Glaze, e - dir * .02f, dir, .09f, .03f, 4, hex(0x4a2236), hex(0x9a4a62), .6f); } }
}
static void orgelkaktus(int v, int lod, Geo& g) { // Orgelkaktus: ein Buendel gerippter Saeulen, jede so hoch wie die Stunde, in der sie zu wachsen aufhoerte
	Kit k = bench(g, 6251u + uint32_t(v) * 17u); Rng& r = k.rng; Mesh& M = g[Mat::Foliage]; const int n = v == 0 ? 7 : v == 1 ? 9 : 5;
	for (int i = 0; i < n; ++i) { const float a = 2.4f * float(i), d = .16f + .15f * std::sqrt(float(i)), H = (i == 0 ? 4.6f : r.range(1.4f, 4.0f)) * (v == 2 ? .75f : 1.f), R = r.range(.15f, .21f), bow = r.range(.25f, .5f); if (lod && i >= 5) continue; Pts p; std::vector<float> rad; const int m = lod ? 4 : 8; for (int j = 0; j <= m; ++j) { const float t = float(j) / float(m), e = d + bow * (1 - std::exp(-3 * t)); p.push_back({std::cos(a) * e, std::sin(a) * e, -.25f + (H + .25f) * t}); rad.push_back(R * (.85f + .15f * std::sin(t * 9 + a)) * (t > .99f ? .25f : 1.f)); }
		Limb o; o.rad = rad; o.r0 = R; o.r1 = R * .25f; o.seg = lod ? 5 : 8; o.ribs = 8; o.flute = .22f; o.seed = uint32_t(i + v * 11); limb(k, Mat::Leather, p, o, kaktushaut); if (i % 2 == 0) star(M, p.back() + V3{0, 0, .02f}, {0, 0, 1}, lod ? .18f : .13f, 7, .5f, hex(0xd8a23a), hex(0xf4e6c8), .1f, a); }
}
static void oasengras(int v, int lod, Geo& g) { // Oasengras: saftige Bueschel im Schatten der Palmen
	Kit k = bench(g, 6271u + uint32_t(v)); Rng& r = k.rng; Mesh& G = g[Mat::Grass]; for (int i = 0; i < 18; ++i) { const float a = r.range(0, kTau), d = .30f * std::sqrt(r.f()), h = r.range(.28f, .62f), w = r.range(.012f, .020f), tn = r.f(); if (lod && i % 3) continue; blade(G, {{std::cos(a) * d, std::sin(a) * d, -.02f}, {std::cos(a), std::sin(a), 0}, h, h * .45f, lod ? w * 2.4f : w, hex(0x33491f), mix(hex(0x6f9340), hex(0xa0a850), tn), 2, .3f, .8f}); }
}
static void pendelbaum(int v, int lod, Geo& g) { // Pendelbaum: duerre Schirmkrone, an den Aesten haengen Samen wie Pendel und schwingen im Wind, keines im Takt des andern
	Kit k = bench(g, 6201u + uint32_t(v) * 23u); Rng& r = k.rng; Mesh& M = g[Mat::Foliage]; const float H = v == 0 ? 3.4f : v == 1 ? 4.4f : 2.8f, ln = r.range(-.4f, .4f), ly = r.range(-.2f, .2f);
	const Pts p = wander(r, {0, 0, -.4f}, {ln, ly, 1}, H * .62f, 7, .12f, {0, 0, .2f}); Limb o; o.r0 = .24f; o.r1 = .15f; o.seg = lod ? 5 : 8; o.root = .9f; o.ribs = 4; o.flute = .2f; o.twist = 2; o.lump = .2f; o.seed = uint32_t(v); limb(k, Mat::Bark, thin(p, lod ? 2 : 1), o, drywood);
	std::vector<flora::Ball> B; const int nb = v == 1 ? 5 : 4; for (int b = 0; b < nb; ++b) { const float a = 2.4f * float(b) + r.range(-.4f, .4f), L = r.range(1.8f, 2.8f), S = r.range(1.2f, 1.7f), tn = r.range(.3f, 1.f); const Pts q = wander(r, p.back(), {std::cos(a), std::sin(a), .5f}, L, 5, .12f, {0, 0, -.05f}); Limb e; e.r0 = .11f; e.r1 = .03f; e.seg = lod ? 3 : 5; e.lump = .15f; e.seed = uint32_t(b); limb(k, Mat::Bark, thin(q, lod ? 2 : 1), e, drywood);
		B.push_back({q.back() + V3{0, 0, .15f}, {S, S, S * .30f}}); (void)tn;
		Rng e2(uint32_t(b * 13 + v) + 5u); for (int j = 0; j < 3; ++j) { const float t = e2.range(.35f, 1.f), Lp = e2.range(.7f, 1.6f), R = e2.range(.09f, .15f), ox = e2.range(-.1f, .1f), oy = e2.range(-.1f, .1f); if (lod && j) continue; const V3 a0 = along(q, t), b0 = a0 - V3{ox, oy, Lp}; strand(M, {a0, b0}, .006f, .006f, hex(0x4a3a22), .2f, 1.f); disc(M, b0, {std::cos(a + 1.57f), std::sin(a + 1.57f), 0}, lod ? R * 1.4f : R, lod ? 6 : 9, al(hex(0x7a5a20), 1), al(hex(0xc8a040), 1)); } }
	{ flora::Grow w(g, lod, 6240u + uint32_t(v) * 7u); flora::Leafage L; L.core = hex(0x46532c); L.lo = hex(0x47582e); L.hi = v == 1 ? hex(0x9aa25c) : hex(0x86964e); L.card = .62f; L.slim = .5f; L.leafL = .22f; L.leaves = 4; L.body = lod ? .5f : .22f; L.seg = 6; L.rows = 4; L.flat = .5f; flora::foliage(w, B, L, lod ? 60 : 210, lod ? 0 : 26); } // feines Fiederlaub, das Licht faellt durch
}

// ------------------------------------------------------------------ Straeucher
static void zahnradrose(int v, int lod, Geo& g) { // Zahnradrose: dicke Blaetter im Kranz, stumpf wie Zaehne, rostrot ueberlaufen; die Bluete hat ihre Zacken auch
	Kit k = bench(g, 6301u + uint32_t(v) * 13u); Rng& r = k.rng; Mesh& M = g[Mat::Foliage]; const float S = v == 1 ? 1.25f : 1.f; const Col lo = hex(0x33241a), hi = hex(0x8a4e26), in = hex(0x46563a);
	for (int g2 = 0; g2 < 3; ++g2) { const int n = g2 == 0 ? 10 : g2 == 1 ? 8 : 5; const float up = g2 == 0 ? .16f : g2 == 1 ? .6f : 1.5f, L = S * (g2 == 0 ? .62f : g2 == 1 ? .50f : .32f); for (int i = 0; i < n; ++i) { const float a = kTau * (float(i) + .5f * float(g2)) / float(n) + r.range(-.06f, .06f), l = L * r.range(.9f, 1.1f); if (lod && (g2 == 2 || i % 2)) continue; leaf(M, {{std::cos(a) * .04f, std::sin(a) * .04f, .02f}, {std::cos(a), std::sin(a), up}, {0, 0, 1}, lod ? l * 1.15f : l, l * (lod ? .62f : .36f), mix(in, lo, g2 == 2 ? 0.f : .8f), mix(in, hi, g2 == 2 ? .2f : 1.f), lod ? 2 : 3, .25f, .3f, .7f, 0, .12f, 3.f}); } }
	const int nfl = v == 2 ? 2 : 1; for (int f = 0; f < nfl; ++f) { const float H = S * r.range(.8f, 1.25f), lx = r.range(-.2f, .2f), ly = r.range(-.2f, .2f); const V3 t{lx, ly, H}; strand(M, {{0, 0, .1f}, {lx * .3f, ly * .3f, H * .55f}, t}, .012f, .007f, hex(0x5a3a24), .05f, .5f); star(M, t, {lx, ly, 1}, lod ? .24f : .17f, lod ? 6 : 10, .15f, hex(0x9a7426), hex(0xc8742a), .5f, float(f)); if (!lod) disc(M, t + V3{0, 0, .012f}, {lx, ly, 1}, .05f, 8, al(hex(0x4a3414), .5f), al(hex(0xb08a34), .5f)); }
}
static void stundengras(int v, int lod, Geo& g) { // Stundengras: mannshohe Halme, strohgelb, mit schweren Rispen; es neigt sich und laesst den Wind durch
	Kit k = bench(g, 6351u + uint32_t(v) * 13u); Rng& r = k.rng; Mesh& G = g[Mat::Grass]; Mesh& M = g[Mat::Foliage]; const Col lo = hex(0x3c301c), hi = v == 2 ? hex(0x9a7c40) : hex(0x8a7a48), ear = v == 1 ? hex(0xb09a6a) : hex(0xa08450);
	for (int i = 0; i < 34; ++i) { const float a = r.range(0, kTau), d = .28f * r.f(), h = r.range(.6f, 1.25f), dy = r.range(-.6f, .6f), le = h * r.range(.2f, .55f), w = r.range(.009f, .015f), hu = r.range(0, .5f); if (lod && i % 3) continue; blade(G, {{std::cos(a) * d, std::sin(a) * d, -.02f}, norm(V3{1, dy, 0}), h, le, lod ? w * 2.6f : w, lo, mix(hi, lo, hu), lod ? 2 : 3, .3f, .8f}); }
	const int n = 7 + v; for (int i = 0; i < n; ++i) { const float a = 2.4f * float(i), d = .2f * std::sqrt(r.f()), h = r.range(1.2f, 1.75f), le = r.range(.15f, .5f), dy = r.range(-.14f, .14f), L = r.range(.28f, .42f); if (lod && i % 2) continue; const V3 b{std::cos(a) * d, std::sin(a) * d, 0}, t = b + V3{le, dy, h}; strand(M, {b, mix(b, t, .55f) + V3{-.05f, 0, .04f}, t}, .006f, .004f, mix(lo, hi, .7f), .02f, .6f); leaf(M, {t, {.8f, dy * 2, .35f}, {0, 0, 1}, lod ? L * 1.3f : L, L * (lod ? .34f : .22f), ear * .7f, ear, lod ? 2 : 3, -.9f, .3f, .4f, .6f, 1.f}); }
}
static void unruhbusch(int v, int lod, Geo& g) { // Unruhbusch: Zweige, die sich zu Federn einrollen wie die Unruh in der Uhr; im Sturm reisst er los und rollt
	Kit k = bench(g, 6401u + uint32_t(v) * 13u); Rng& r = k.rng; Mesh& M = g[Mat::Foliage]; const float S = v == 1 ? 1.3f : v == 2 ? .8f : 1.f; const Col c0 = hex(0x3a2c1a), c1 = hex(0x8a6c3a); const V3 mid{0, 0, .5f * S};
	const int n = 7 + v; for (int i = 0; i < n; ++i) { const float R = S * r.range(.30f, .55f), turns = r.range(1.4f, 2.4f), tn = r.f(); const V3 ax = onBall(r), s = across(ax), u = cross(ax, s); const V3 off = onBall(r) * (S * .12f); if (lod && i % 2) continue; Pts p; const int m = lod ? 8 : 16; for (int j = 0; j <= m; ++j) { const float t = float(j) / float(m), a = kTau * turns * t, rr = R * (1 - .65f * t); p.push_back(mid + off + (s * std::cos(a) + u * std::sin(a)) * rr + ax * (R * .5f * (t - .5f))); } strand(M, p, lod ? .02f : .011f, .005f, mix(c0, c1, tn), .3f, .6f); }
	for (int i = 0; i < 4; ++i) { const float a = kTau * float(i) / 4 + r.range(-.3f, .3f), R = S * .32f; strand(M, {{std::cos(a) * .05f, std::sin(a) * .05f, -.03f}, {std::cos(a) * R, std::sin(a) * R, S * .22f}, mid + V3{std::cos(a) * R * .6f, std::sin(a) * R * .6f, 0}}, .014f, .008f, c0, .05f, .4f); }
	if (!lod) for (int i = 0; i < 10; ++i) { const V3 o = onBall(r) * (S * .45f); leaf(M, {mid + o, o + V3{0, 0, .1f}, {0, 0, 1}, .07f, .03f, hex(0x4a4a26), hex(0x8a8a4a), 1, 0, .2f, .4f, .4f, .6f}); }
}

// ------------------------------------------------------------------ Bodendecker
static void duerrgras(int v, int lod, Geo& g) { // duerre Bueschel, hart wie Draht
	Kit k = bench(g, 6501u + uint32_t(v)); Rng& r = k.rng; Mesh& M = g[Mat::Grass]; const Col lo = hex(0x3a2e1c), hi = v == 1 ? hex(0x9a7a44) : v == 2 ? hex(0x7a7a4a) : hex(0x8f7f50);
	for (int i = 0; i < 24; ++i) { const float a = r.range(0, kTau), d = .18f * r.f(), h = r.range(.14f, .40f) * (1.15f - d * 1.6f), lean = h * r.range(.15f, .6f), w = r.range(.007f, .012f), hu = r.range(0, .5f); if (lod && i % 3) continue; blade(M, {{std::cos(a) * d, std::sin(a) * d, -.02f}, norm(V3{std::cos(a) * .7f + .6f, std::sin(a) * .7f, 0}), h, lean, lod ? w * 2.5f : w, lo, mix(hi, lo, hu), 2, .22f, .6f}); }
}
static void salzkruste(int v, int lod, Geo& g) { // Salzkruste: wo einmal Wasser stand, ist der Boden in Vielecke gesprungen, die Raender hochgebogen
	Kit k = bench(g, 6551u + uint32_t(v)); Rng& r = k.rng; const int n = 6 + v;
	for (int i = 0; i < n; ++i) { const float a = 2.4f * float(i) + r.range(-.3f, .3f), d = i ? .62f * std::sqrt(float(i) / float(n)) + .1f : 0.f, R = r.range(.20f, .34f), tl = r.range(-.12f, .12f), yw = r.range(0, kTau); const int sides = 5 + int(r.next() % 2u); if (lod && i % 2) continue; Poly q = Poly::prism(sides, R, -.03f, .03f, yw); q.move({{std::cos(a) * d, std::sin(a) * d, .0f}, Quat::axis({std::cos(a), std::sin(a), 0}, tl)}); put(k, Mat::Leather, q, salt); }
	if (!lod) for (int i = 0; i < 5; ++i) { const float a = r.range(0, kTau), d = r.range(.1f, .7f), L = r.range(.04f, .09f); shard(k, Mat::Leather, {std::cos(a) * d, std::sin(a) * d, .02f}, {std::cos(a) * .3f, std::sin(a) * .3f, 1}, L, L * .4f, 4, hex(0x8a8474), hex(0xd0cab8), .5f, a); }
}
static void windrippel(int v, int lod, Geo& g) { // Windrippel: flache Kaemme quer zum Wind, wie die Riffel einer Feile
	Kit k = bench(g, 6601u + uint32_t(v)); Rng& r = k.rng; const int n = 3 + v;
	for (int i = 0; i < n; ++i) { const float x = (float(i) - float(n - 1) * .5f) * .7f + r.range(-.08f, .08f), y = r.range(-.3f, .3f), L = r.range(1.2f, 2.f), w = r.range(.24f, .34f), h = r.range(.07f, .11f); if (lod && i % 2) continue; mound(k, Mat::Leather, {x, y, -.03f}, {w, L, h}, lod ? 6 : 10, lod ? 1 : 2, sandc, uint32_t(i) + 3u, .1f); }
}
static void zifferblume(int v, int lod, Geo& g) { // Zifferblume: zwoelf Blaetter im Kreis, zwei dunkle Staubfaeden wie Zeiger
	Kit k = bench(g, 6651u + uint32_t(v)); Rng& r = k.rng; Mesh& M = g[Mat::Foliage]; const Col lo = hex(0x2c3a22), hi = hex(0x7a8650), pet = v == 1 ? hex(0xe0c070) : v == 2 ? hex(0xd8a8a0) : hex(0xe8e0cc);
	for (int i = 0; i < 6; ++i) { const float a = kTau * float(i) / 6 + r.range(-.2f, .2f), l = r.range(.09f, .13f); if (lod && i % 2) continue; leaf(M, {{0, 0, .01f}, {std::cos(a), std::sin(a), .3f}, {0, 0, 1}, lod ? l * 1.5f : l, l * .45f, lo, hi, 2, -.4f, .2f, .5f, 0, .1f, 1.4f}); }
	const int n = 2 + v % 2; for (int i = 0; i < n; ++i) { const float a = 2.4f * float(i) + r.range(-.3f, .3f), d = i ? r.range(.05f, .12f) : 0.f, H = r.range(.14f, .26f), tl = r.range(-.25f, .25f); const V3 b{std::cos(a) * d, std::sin(a) * d, 0}, t = b + V3{tl * .1f, 0, H}; if (lod && i) continue; strand(M, {b, t}, .004f, .003f, mix(lo, hi, .5f), 0, .4f); star(M, t, {tl, .1f, 1}, lod ? .075f : .055f, lod ? 6 : 12, .12f, hex(0xb08a2a), pet, .4f, a);
		if (!lod) { strand(M, {t + V3{0, 0, .004f}, t + V3{.03f * std::cos(a), .03f * std::sin(a), .012f}}, .004f, .002f, hex(0x2a1c10), .4f, .4f); strand(M, {t + V3{0, 0, .004f}, t + V3{-.02f * std::sin(a), .02f * std::cos(a), .012f}}, .004f, .002f, hex(0x2a1c10), .4f, .4f); } }
}
static void raederstreu(int v, int lod, Geo& g) { // was aus dem Werk gefallen ist: Raedchen, eine Feder, halb im Sand
	Kit k = bench(g, 6701u + uint32_t(v)); Rng& r = k.rng; const int n = 2 + v % 2;
	for (int i = 0; i < n; ++i) { const float a = 2.4f * float(i) + r.range(-.4f, .4f), d = i ? r.range(.25f, .6f) : 0.f, R = r.range(.12f, .24f), tl = r.range(.2f, 1.3f), yw = r.range(0, kTau); const Xf at{{std::cos(a) * d, std::sin(a) * d, R * .2f}, qYaw(yw) * Quat::axis({1, 0, 0}, tl)}; const bool br = (i + v) % 2 == 0; if (lod) { if (!i) put(k, br ? Mat::Brass : Mat::Iron, Poly::prism(7, R, -R * .1f, R * .1f).move(at), br ? Tone(brass) : Tone(rust)); continue; } gear(k, br ? Mat::Brass : Mat::Iron, at, R, R * .09f, 8, br ? Tone(brass) : Tone(rust), 1, uint32_t(i)); }
	const float ph = r.range(0, kTau), R = r.range(.05f, .08f); if (!lod) { Pts p; for (int j = 0; j <= 14; ++j) { const float t = float(j) / 14, a = t * kTau * 3 + ph; p.push_back({-.4f + .35f * t + std::cos(a) * R * .3f, .35f + std::cos(a) * R, .02f + R + std::sin(a) * R}); } strand(g[Mat::Foliage], p, .008f, .008f, al(hex(0x6a4a22), 0), 0, 0); }
}

// ------------------------------------------------------------------ Fels und Geraet
static void zahnrad(int v, int lod, Geo& g) { // Zahnrad, halb versunken; der Rost hat es festgefressen, der Sand weht darum
	Kit k = bench(g, 6801u + uint32_t(v) * 7u); const float R = v == 0 ? 1.9f : v == 1 ? 1.5f : 2.4f, T = R * .085f;
	const Xf at{{0, 0, v == 2 ? .25f : R * .34f}, qYaw(.3f + float(v)) * Quat::axis({1, 0, 0}, v == 2 ? .22f : kPi * .5f - .28f)}; gear(k, Mat::Iron, at, R, T, v == 2 ? 14 : 12, rust, lod, 3u + uint32_t(v)); solid(k, Mat::Rock, Poly::prism(8, R, -T, T).move(at));
	if (v == 1) { const Xf a2{{1.7f, .5f, .32f}, qYaw(.9f) * Quat::axis({1, 0, 0}, kPi * .5f - .5f)}; gear(k, Mat::Brass, a2, 1.f, .09f, 9, brass, lod, 8u); solid(k, Mat::Rock, Poly::prism(8, 1.f, -.09f, .09f).move(a2)); }
	if (v == 2) { Poly ax = Poly::prism(6, .16f, -.6f, 1.9f); ax.move(at); solid(k, Mat::Rock, ax); put(k, Mat::Brass, ax, brass); }
	mound(k, Mat::Leather, {.2f, -.3f, -.06f}, {R * .95f, R * .6f, .22f}, lod ? 6 : 10, lod ? 1 : 2, sandc, 7u + uint32_t(v));
}
static void pendel(int v, int lod, Geo& g) { // Pendel: die Stange ragt schraeg aus dem Sand, die Linse haengt noch daran, als waere sie mitten im Schwung stehen geblieben
	Kit k = bench(g, 6851u + uint32_t(v) * 7u); const float L = v == 0 ? 4.6f : v == 1 ? 3.4f : 5.6f, tl = v == 0 ? .62f : v == 1 ? -.35f : .95f, BR = v == 2 ? .85f : .68f;
	const Xf at{{0, 0, -.5f}, qYaw(.4f * float(v)) * Quat::axis({0, 1, 0}, tl)}; Poly rod = Poly::box({-.07f, -.035f, 0}, {.07f, .035f, L}); rod.move(at); solid(k, Mat::Rock, rod); put(k, Mat::Iron, rod, rust, {0, 0, 1}, lod ? 4.f : 1.2f);
	const float zb = v == 1 ? .6f : L - BR * .6f; Poly bob = Poly::prism(12, BR, -.13f, .13f); bob.bend([&](V3 p) { const float q = len(V2{p.x, p.y}) / BR; return V3{p.x, p.y, p.z * (q > .5f ? .35f : 1.f)}; }); bob.move({{0, 0, zb}, Quat::axis({1, 0, 0}, kPi * .5f)}); bob.move(at); solid(k, Mat::Rock, bob); put(k, Mat::Brass, bob, brass);
	Poly nut = Poly::prism(6, .14f, -.09f, .09f); nut.move({{0, 0, zb + (v == 1 ? BR + .15f : -BR - .15f)}, Quat::axis({1, 0, 0}, kPi * .5f)}); nut.move(at); put(k, Mat::Brass, nut, brass);
	Pts c; const int n = lod ? 6 : 10; for (int i = 0; i <= n; ++i) { const float a = kTau * float(i) / float(n); c.push_back(at.at({std::cos(a) * .2f, 0, (v == 1 ? L : L) + .16f + std::sin(a) * .2f})); } Limb o; o.r0 = o.r1 = .035f; o.seg = 4; o.seed = 3; limb(k, Mat::Iron, c, o, rust); // Oese
	mound(k, Mat::Leather, {.1f, 0, -.06f}, {1.f, .7f, .2f}, lod ? 6 : 9, lod ? 1 : 2, sandc, 5u + uint32_t(v));
}
static void felsnadel(int v, int lod, Geo& g) { // Felsnadel: was vom Tafelberg blieb, als der Wind fertig war; von weitem die Zeiger der Landschaft
	Kit k = bench(g, 6871u + uint32_t(v) * 7u); Rng& r = k.rng; const int n = v == 1 ? 3 : 2, ns = 5;
	for (int i = 0; i < n; ++i) { const float H = (i ? r.range(3.5f, 6.f) : r.range(7.f, 10.5f)) * (v == 2 ? 1.2f : 1.f), R = H * r.range(.15f, .2f), a = 2.4f * float(i) + r.range(-.3f, .3f), d = i ? r.range(2.2f, 3.4f) : 0.f, ln = r.range(-.08f, .08f); const V3 c{std::cos(a) * d, std::sin(a) * d, 0};
		for (int j = 0; j < ns; ++j) { const float t0 = float(j) / float(ns), t1 = float(j + 1) / float(ns), w = R * (1.2f - .85f * t0) * (j == ns - 2 ? 1.22f : 1.f) * r.range(.9f, 1.1f), yw = r.range(0, kTau), sq = r.range(.75f, .95f); Poly q = Poly::prism(6, w, H * t0 - (j ? .25f : 1.f), H * t1 + (j == ns - 1 ? -.1f : .05f), yw, sq); Rng e(uint32_t(i * 9 + j + v * 31) + 3u); q.chip(e, 5, w * .45f, -.4f); q.move({c + V3{ln * H * t0, 0, 0}, Quat{}}); solid(k, Mat::Rock, q); put(k, Mat::Leather, q, sandstone, {0, 0, 1}, lod ? 0.f : 1.2f); } }
	mound(k, Mat::Leather, {.3f, -.2f, -.06f}, {3.2f, 2.6f, .35f}, lod ? 7 : 11, lod ? 1 : 2, sandc, 7u + uint32_t(v));
}
static void kiesfleck(int v, int lod, Geo& g) { // Kiesfleck: wo der Wind den Sand fortgetragen hat, liegt dunkles Pflaster aus Kieseln
	Kit k = bench(g, 6881u + uint32_t(v)); Rng& r = k.rng; const float R = 2.f + .4f * float(v), ph = r.range(0, 9); auto rim = [&](float w) { return R * (1 + .22f * std::sin(w * 2 + ph) + .14f * std::sin(w * 3 - ph) + .1f * std::sin(w * 6 + ph)); }; const Col c0 = v == 1 ? hex(0x7e5632) : hex(0x86683a), c1 = v == 1 ? hex(0x9e7240) : hex(0xa4864c);
	Mesh m = dome(lod ? 10 : 16, lod ? 2 : 3, [&](float w, float t) { const float a = rim(w) * (1 - t); return V3{std::cos(w) * a, std::sin(w) * a, t <= 0 ? -.2f : .02f + .04f * t}; }); dress(k, Mat::Leather, m, [&](V3 p, V3) { Col c = mix(c0, c1, sat(.2f + .8f * vnoise3(p * 1.7f + V3{ph, 0, 0}, 6))); c.a = .9f; return c; }, .2f);
	for (int i = 0; i < 24; ++i) { const float a = 2.4f * float(i) + r.range(-.4f, .4f), d = .9f * std::sqrt((float(i) + .4f) / 24), S = r.range(.07f, .22f), yw = r.range(0, kTau); if (lod && i % 6) continue; Poly q = Poly::box({-S, -S * .8f, -S * .5f}, {S, S * .8f, S * .5f}); Rng e(uint32_t(i + v * 11) + 3u); q.chip(e, 7, S * .9f); q.move({{std::cos(a) * rim(a) * d, std::sin(a) * rim(a) * d, S * .15f}, qYaw(yw)}); put(k, Mat::Leather, q, sandstone); }
}
static void sandstein(int v, int lod, Geo& g) { // Sandstein, vom Wind unterhoehlt: unten schmal, oben ein Hut
	Kit k = bench(g, 6861u + uint32_t(v) * 7u); Rng& r = k.rng; struct Bl { V3 c, h; };
	const std::vector<Bl> bl = v == 0 ? std::vector<Bl>{{{0, 0, .4f}, {.9f, .8f, .9f}}, {{.05f, 0, 1.6f}, {.55f, .5f, .7f}}, {{-.05f, .05f, 2.7f}, {1.15f, 1.f, .55f}}} : v == 1 ? std::vector<Bl>{{{0, 0, .25f}, {2.1f, 1.4f, .7f}}, {{.4f, .1f, 1.15f}, {1.3f, 1.f, .4f}}, {{-1.9f, .9f, .1f}, {.7f, .6f, .45f}}} : std::vector<Bl>{{{-.9f, 0, .7f}, {.6f, .55f, 1.3f}}, {{-.9f, 0, 2.3f}, {.9f, .8f, .4f}}, {{1.f, .3f, .5f}, {.5f, .5f, 1.f}}, {{1.f, .3f, 1.8f}, {.8f, .7f, .35f}}};
	for (size_t i = 0; i < bl.size(); ++i) { const Bl& b = bl[i]; const float yw = r.range(-.4f, .4f); Poly q = Poly::box(b.c - b.h - V3{0, 0, i == 0 ? .6f : 0}, b.c + b.h); Rng e(uint32_t(i * 5 + size_t(v)) + 3u); q.chip(e, 10, b.h.x * .5f, -.4f); q.move({{0, 0, 0}, qYaw(yw)}); solid(k, Mat::Rock, q); if (!lod) { Rng ch(uint32_t(i) + 9u); q.chamfer(ch, .08f, .7f); } put(k, Mat::Leather, q, sandstone, {0, 0, 1}, lod ? 0.f : .9f); if (i + 1 == bl.size() || v == 1) cover(k, Mat::Leather, q, .07f, .8f, lod ? 6 : 9, lod ? 1 : 2, sandc, uint32_t(i) + 5u, .4f); }
	mound(k, Mat::Leather, {.3f, -.2f, -.06f}, {1.9f, 1.3f, .22f}, lod ? 6 : 10, lod ? 1 : 2, sandc, 7u + uint32_t(v));
}

// ------------------------------------------------------------------ Wahrzeichen
static void zeigertor(int v, int lod, Geo& g) { // Zeigertor: Stunden- und Minutenzeiger, hoch wie ein Kirchturm, in den Sand gestuerzt und aneinander gelehnt; dahinter ragt der Rand des Zifferblatts aus der Duene
	Kit k = bench(g, 6901u + uint32_t(v) * 31u); const float S = v ? 1.15f : 1.f; struct Hd { V3 foot, tip; float W; bool spade, br; };
	std::vector<Hd> hs{{{-5.2f, 0, -1.2f}, {.9f, .1f, 12.4f}, .50f, false, true}, {{4.6f, .9f, -1.f}, {-.5f, .45f, 9.6f}, .62f, true, false}}; if (v) hs.push_back({{.6f, -5.6f, -1.f}, {.2f, .5f, 13.4f}, .17f, false, false});
	for (const Hd& h : hs) { const V3 d = (h.tip - h.foot) * S; const Xf at{h.foot * S, Quat::between({0, 0, 1}, norm(d))}; hand(k, h.br ? Mat::Brass : Mat::Iron, at, len(d) * 1.12f, h.W * S, .17f * S, h.br ? Tone(brass) : Tone(rust), h.spade, lod); mound(k, Mat::Leather, h.foot * S + V3{0, 0, 1.f}, {2.2f, 1.8f, .5f}, lod ? 7 : 11, lod ? 1 : 2, sandc, 3u); }
	const Xf dial{{0, 2.2f * S, -1.2f}, Quat::axis({1, 0, 0}, 1.02f)}; const float DR = 7.4f * S; Pts c; const int n = lod ? 9 : 18; for (int i = 0; i <= n; ++i) { const float a = mix(-.12f, kPi + .12f, float(i) / float(n)); c.push_back(dial.at({std::cos(a) * DR, std::sin(a) * DR, 0})); } Limb o; o.r0 = o.r1 = .30f * S; o.seg = 4; o.seed = 7; limb(k, Mat::Brass, c, o, brass);
	for (int i = 0; i <= 6; ++i) { const float a = kPi * float(i) / 6; const bool big = i % 3 == 0; Poly m = Poly::box({DR - (big ? 1.5f : .9f), -(big ? .22f : .13f), -.16f}, {DR - .3f, big ? .22f : .13f, .16f}); m.move({{0, 0, 0}, qYaw(a)}); m.move(dial); if (i > 0 && i < 6) solid(k, Mat::Rock, m); put(k, Mat::Iron, m, rust); } // Stundenstriche
	for (float sx : {-1.f, 1.f}) solid(k, Mat::Rock, Poly::prism(6, .45f * S, -1.f, 1.6f).move({{sx * DR, 2.2f * S, 0}, Quat{}}));
	gear(k, Mat::Iron, {{2.6f, -3.2f, .12f}, qYaw(.7f) * Quat::axis({1, 0, 0}, .25f)}, 1.2f * S, .10f, 10, rust, lod, 3u); gear(k, Mat::Brass, {{-2.4f, -4.4f, .35f}, qYaw(2.f) * Quat::axis({1, 0, 0}, 1.1f)}, .8f * S, .08f, 8, brass, lod, 4u);
}
} // namespace aether::sculpt::uhr

namespace aether::flora {
void addUhr(std::vector<PlantKind>& l) {
	using namespace sculpt::uhr; const auto T = PlantLayer::Tree, S = PlantLayer::Shrub, R = PlantLayer::Rock, K = PlantLayer::Mark, H = PlantLayer::Herb;
	{ Habit h; h.per = 420; h.size = {.75f, 1.2f}; h.slope = {0, .55f}; h.wood = {.45f, 1}; h.group = 2; h.lean = .04f; h.way = 2; h.hue = .06f; put(l, {"uhr.dattelpalme", kUhr, 3, 3.4f, 11.5f, true, true, 800, .27f, T}, dattelpalme, h); }
	{ Habit h; h.per = 640; h.size = {.7f, 1.3f}; h.slope = {0, .7f}; h.wood = {.4f, 1}; h.group = 2; h.under = true; h.lean = .1f; h.way = 1; put(l, {"uhr.jungpalme", kUhr, 3, 1.7f, 2.4f, false, true, 300, 0, S}, jungpalme, h); }
	{ Habit h; h.per = 420; h.size = {.7f, 1.2f}; h.slope = {0, .5f}; h.wood = {.6f, 1}; h.patch = .6f; h.grain = 20; h.group = 3; h.under = true; h.lean = .1f; h.way = 1; put(l, {"uhr.oasenschilf", kUhr, 3, .9f, 2.4f, false, true, 260, 0, S}, oasenschilf, h); }
	{ Habit h; h.per = 60; h.size = {.7f, 1.25f}; h.slope = {0, .9f}; h.wood = {0, .3f}; h.patch = .92f; h.grain = 58; h.saat = 1; h.lean = .05f; h.way = 2; h.hue = .05f; put(l, {"uhr.orgelkaktus", kUhr, 3, 1.1f, 4.7f, true, false, 700, .45f, T}, orgelkaktus, h); }
	{ Habit h; h.per = 260; h.size = {.7f, 1.6f}; h.slope = {0, 1.2f}; h.wood = {0, .4f}; h.patch = .85f; h.grain = 58; h.saat = 1; h.group = 3; h.lean = .2f; h.way = 1.4f; h.hue = .07f; put(l, {"uhr.feigenkaktus", kUhr, 3, 1.1f, 1.7f, false, false, 320, 0, S}, feigenkaktus, h); }
	{ Habit h; h.per = 3600; h.size = {.7f, 1.4f}; h.slope = {0, .8f}; h.wood = {.4f, 1}; h.patch = .15f; h.grain = 12; h.lean = .4f; put(l, {"uhr.oasengras", kUhr, 3, .4f, .6f, false, true, 90, 0, H}, oasengras, h); }
	{ Habit h; h.saat = 1; h.wood = {0, .4f}; h.per = 62; h.size = {.7f, 1.3f}; h.slope = {0, 1.2f}; h.patch = .85f; h.grain = 58; h.group = 2; h.lean = .05f; h.way = 2; h.hue = .05f; put(l, {"uhr.sanduhrkaktus", kUhr, 3, 1.4f, 5.8f, true, false, 700, .5f, T}, sanduhrkaktus, h); }
	{ Habit h; h.wood = {.35f, .9f}; h.per = 60; h.size = {.8f, 1.25f}; h.slope = {0, .5f}; h.patch = 0; h.grain = 46; h.group = 3; h.lean = .04f; h.way = 2; h.hue = .05f; put(l, {"uhr.zeigerpalme", kUhr, 3, 3.3f, 9.6f, true, true, 800, .24f, T}, zeigerpalme, h); }
	{ Habit h; h.group = 2; h.wood = {.10f, .55f}; h.per = 46; h.size = {.75f, 1.3f}; h.slope = {0, .9f}; h.patch = .3f; h.grain = 36; h.lean = .06f; h.way = 2; h.hue = .06f; put(l, {"uhr.pendelbaum", kUhr, 3, 3.6f, 5.2f, true, true, 700, .24f, T}, pendelbaum, h); }
	{ Habit h; h.per = 90; h.size = {.7f, 1.4f}; h.slope = {0, 1.4f}; h.patch = .4f; h.grain = 22; h.group = 2; h.lean = .5f; put(l, {"uhr.zahnradrose", kUhr, 3, .8f, 1.4f, false, true, 260, 0, S}, zahnradrose, h); }
	{ Habit h; h.per = 360; h.size = {.75f, 1.4f}; h.slope = {0, 1.6f}; h.patch = .5f; h.grain = 44; h.band = 4; h.wave = .2f; h.wind = .75f; h.lean = .35f; h.group = 2; put(l, {"uhr.stundengras", kUhr, 3, .7f, 1.8f, false, true, 480, 0, S}, stundengras, h); }
	{ Habit h; h.per = 200; h.size = {.7f, 1.5f}; h.slope = {0, 1.8f}; h.patch = .3f; h.grain = 30; h.lean = .4f; put(l, {"uhr.unruhbusch", kUhr, 3, .8f, 1.3f, false, true, 380, 0, S}, unruhbusch, h); }
	{ Habit h; h.wood = {0, .6f}; h.per = 1900; h.size = {.7f, 1.5f}; h.slope = {0, 2.f}; h.patch = .3f; h.grain = 16; h.lean = .6f; h.wind = .5f; put(l, {"uhr.duerrgras", kUhr, 3, .3f, .4f, false, true, 85, 0, H}, duerrgras, h); }
	{ Habit h; h.wood = {0, .45f}; h.per = 70; h.size = {.8f, 1.6f}; h.slope = {0, .35f}; h.patch = .75f; h.grain = 30; h.lean = 1; h.hue = .03f; put(l, {"uhr.salzkruste", kUhr, 3, 1.f, .12f, false, false, 120, 0, H}, salzkruste, h); }
	{ Habit h; h.wood = {0, .45f}; h.per = 420; h.size = {.8f, 1.6f}; h.slope = {0, .9f}; h.patch = .35f; h.grain = 26; h.band = 3; h.wind = 1; h.lean = 1; h.hue = .02f; put(l, {"uhr.windrippel", kUhr, 3, 2.2f, .15f, false, false, 280, 0, H}, windrippel, h); }
	{ Habit h; h.per = 260; h.size = {.8f, 1.4f}; h.slope = {0, 1.2f}; h.patch = .7f; h.grain = 14; h.lean = .7f; put(l, {"uhr.zifferblume", kUhr, 3, .2f, .3f, false, true, 55, 0, H}, zifferblume, h); }
	{ Habit h; h.saat = 2; h.per = 330; h.size = {.7f, 1.6f}; h.slope = {0, 1.5f}; h.patch = .9f; h.grain = 50; h.lean = .9f; h.hue = 0; put(l, {"uhr.raederstreu", kUhr, 3, .8f, .4f, false, false, 110, 0, H}, raederstreu, h); }
	{ Habit h; h.wood = {0, .45f}; h.saat = 2; h.grain = 50; h.patch = .92f; h.per = 34; h.size = {.6f, 1.6f}; h.slope = {0, 1.8f}; h.lean = .3f; h.sink = .15f; h.group = 3; h.hue = 0; put(l, {"uhr.zahnrad", kUhr, 3, 2.8f, 3.2f, true, false, 800, 0, R}, zahnrad, h); }
	{ Habit h; h.wood = {0, .45f}; h.saat = 2; h.grain = 50; h.patch = .9f; h.per = 12; h.size = {.7f, 1.4f}; h.slope = {0, 1.2f}; h.lean = .2f; h.sink = .1f; h.hue = 0; put(l, {"uhr.pendel", kUhr, 3, 3.6f, 5.f, true, false, 700, 0, R}, pendel, h); }
	{ Habit h; h.wood = {0, .45f}; h.per = 22; h.size = {.6f, 2.2f}; h.slope = {.05f, 3.f}; h.lean = .15f; h.sink = .2f; h.group = 3; h.hue = 0; put(l, {"uhr.sandstein", kUhr, 3, 2.6f, 3.4f, true, false, 800, 0, R}, sandstein, h); }
	{ Habit h; h.wood = {0, .45f}; h.per = 6; h.size = {.7f, 1.5f}; h.slope = {0, 2.f}; h.patch = .5f; h.grain = 90; h.group = 3; h.lean = .05f; h.sink = .2f; h.way = 3; h.hue = 0; put(l, {"uhr.felsnadel", kUhr, 3, 3.6f, 12.5f, true, false, 1100, 0, R}, felsnadel, h); }
	{ Habit h; h.wood = {0, .45f}; h.per = 300; h.size = {.7f, 1.6f}; h.slope = {0, 2.2f}; h.patch = .45f; h.grain = 36; h.lean = 1; h.hue = 0; put(l, {"uhr.kiesfleck", kUhr, 3, 2.6f, .4f, false, false, 440, 0, H}, kiesfleck, h); }
	{ Habit h; h.per = .30f; h.size = {.9f, 1.1f}; h.slope = {0, .16f}; h.lean = 0; h.way = 9; h.hue = 0; put(l, {"uhr.zeigertor", kUhr, 2, 9.5f, 15.f, true, false, 1600, 0, K}, zeigertor, h); }
}
} // namespace aether::flora
