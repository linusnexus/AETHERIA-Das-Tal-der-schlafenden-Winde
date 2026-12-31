// Hochlaub, der Zug der Laternen: wer ihn traegt. Die vier Naechsten sind Figuren aus dem Baukasten, der Rest bis 14 m ein feines Netz, weiter weg ein grobes.
// Wer wo geht, sagt laternenleute(); hier entsteht nur, was man davon sieht.
#include "Aether/FxKit.h"
#include "Aether/Hamlet.h"
#include "Aether/HeroStage.h"
#include "Aether/Laternenleute.h"
#include "Aether/Show.h"

namespace aether {
namespace {
Col withA(Col c, float a) { c.a = a; return c; }
constexpr int kEcht = 4, kSchein = 6 /* so viele weitere Laternen geben Licht */; constexpr float kFein = kLaterneNah; constexpr uint32_t kSchluessel = 0x5E1F0000u;
constexpr V3 kHoch{0, 0, 1}; constexpr float kGriff = 1.12f; // Hoehe der Hand am Stab, bei einem Menschen von 1.75 m
const V3 kHand{.33f, .20f, kGriff};                          // Stab rechts vorn
const Col kEisen = hex(0x4a4238), kBronze = hex(0x9a7a48);
float gross(int art) { return art == 3 ? .74f : art == 1 ? 1.03f : 1.f; }
Col umhangfarbe(int art) { static const uint32_t stoff[] = {0x5f7470, 0x7d7a6a, 0x4f5d46, 0x5b566a}; return hex(stoff[art]); }

// Netz aus Zeilen mit weichen Normalen; zu: die letzte Spalte schliesst an die erste
void haut(Mesh& M, const std::vector<std::vector<V3>>& r, bool zu, const std::function<Col(size_t, size_t)>& farbe) {
	const size_t n = r[0].size(); const uint32_t b = uint32_t(M.v.size()); std::vector<V3> N(r.size() * n); const auto an = [&](size_t z, size_t i) { return z * n + i % n; };
	for (size_t z = 0; z + 1 < r.size(); ++z) for (size_t i = 0; i + (zu ? 0 : 1) < n; ++i) { const V3 a = r[z][i], c = r[z + 1][(i + 1) % n], q = cross(r[z][(i + 1) % n] - a, c - a) + cross(c - a, r[z + 1][i] - a); for (const size_t k : {an(z, i), an(z, i + 1), an(z + 1, i), an(z + 1, i + 1)}) N[k] += q; }
	for (size_t z = 0; z < r.size(); ++z) for (size_t i = 0; i < n + (zu ? 1 : 0); ++i) M.add({r[z][i % n], norm(N[an(z, i)], kHoch), float(i) * .05f, r[z][i % n].z, farbe(z, i % n)});
	const uint32_t w = uint32_t(n + (zu ? 1 : 0)); for (uint32_t z = 0; z + 1 < uint32_t(r.size()); ++z) for (uint32_t i = 0; i + 1 < w; ++i) M.quad(b + z * w + i, b + z * w + i + 1, b + (z + 1) * w + i + 1, b + (z + 1) * w + i);
}
// Laterne in Blattform: Fuss, sechs gebogene Rippen, Haube mit Oese, innen Docht und Flamme. l: Boden. Das Glas kommt eigens, siehe laternenglas
void laterne(Kit& k, V3 l, bool gelb, float h) {
	const Col aussen = (gelb ? hex(0xff9a3c) : hex(0x6fe0c0)) * 1.05f, kern = (gelb ? hex(0xffe2a0) : hex(0xe6fff4)) * 1.35f;
	k.lathe(Mat::Iron, l, {{0, -.022f * h}, {.020f * h, -.02f * h}, {.052f * h, 0}, {.056f * h, .012f * h}, {.044f * h, .022f * h}, {0, .022f * h}}, 12, kEisen);
	for (int i = 0; i < 6; ++i) { const V3 d = yawDir(kTau * float(i) / 6); k.path(Mat::Iron, {l + d * (.050f * h) + kHoch * (.012f * h), l + d * (.086f * h) + kHoch * (.075f * h), l + d * (.090f * h) + kHoch * (.115f * h), l + d * (.074f * h) + kHoch * (.180f * h), l + d * (.040f * h) + kHoch * (.235f * h)}, .0052f * h, 5, kEisen); }
	k.lathe(Mat::Iron, l + kHoch * (.118f * h), {{.089f * h, -.004f * h}, {.096f * h, 0}, {.089f * h, .004f * h}}, 18, kBronze);
	k.lathe(Mat::Iron, l + kHoch * (.222f * h), {{.066f * h, 0}, {.056f * h, .016f * h}, {.026f * h, .036f * h}, {.010f * h, .062f * h}, {0, .066f * h}}, 12, kEisen); for (int i = 0; i < 6; ++i) { const V3 d = yawDir(kTau * (float(i) + .5f) / 6), p = l + d * (.062f * h) + kHoch * (.222f * h); k.path(Mat::Iron, {p, p + d * (.020f * h) - kHoch * (.012f * h), p + d * (.030f * h) + kHoch * (.004f * h)}, .004f * h, 4, kBronze, .0015f * h); } // Blattspitzen am Rand der Haube
	k.lathe(Mat::Leather, l + kHoch * (.022f * h), {{.020f * h, 0}, {.018f * h, .030f * h}, {0, .032f * h}}, 8, hex(0xd9ceb0)); // Kerze
	k.lathe(Mat::Glow, l + kHoch * (.056f * h), {{0, 0}, {.017f * h, .012f * h}, {.021f * h, .030f * h}, {.012f * h, .062f * h}, {0, .098f * h}}, 9, aussen); k.lathe(Mat::Glow, l + V3{.004f, 0, .062f} * h, {{0, 0}, {.012f * h, .010f * h}, {.008f * h, .030f * h}, {0, .052f * h}}, 7, kern);
	std::vector<V3> ring; for (int i = 0; i <= 8; ++i) { const float a = kTau * float(i) / 8; ring.push_back(l + V3{std::cos(a) * .017f, 0, .300f + std::sin(a) * .017f} * h); } k.path(Mat::Iron, ring, .0035f * h, 4, kEisen);
}
// Stab mit Haken, Umwicklung, Trieb und Laterne; Ursprung am Boden unter dem Stab, die Laterne haengt vorn
constexpr V3 kAnStab{.235f, 0, 1.36f};
void stab(Kit& k, bool gelb, float h, float laternenmass) {
	const Col holz = hex(0x7c6a54); k.path(Mat::Bark, {V3{0, 0, .0f}, V3{.004f, .004f, .5f} * h, V3{-.004f, 0, 1.0f} * h, V3{.006f, -.004f, 1.42f} * h, V3{.035f, 0, 1.63f} * h, V3{.10f, .004f, 1.745f} * h, V3{.18f, 0, 1.765f} * h, V3{.235f, 0, 1.725f} * h, V3{.245f, 0, 1.690f} * h}, .0165f * h, 7, holz, .009f * h);
	for (int i = 0; i < 6; ++i) k.lathe(Mat::Leather, V3{0, 0, (kGriff - .07f + .024f * float(i))} * h, {{.0175f * h, -.011f * h}, {.0205f * h, 0}, {.0175f * h, .011f * h}}, 9, hex(0x5a4030) * (i % 2 ? 1.f : .86f)); // Griff
	k.lathe(Mat::Iron, {}, {{.012f * h, 0}, {.021f * h, .01f * h}, {.019f * h, .07f * h}}, 8, kEisen); k.path(Mat::Bark, {V3{.02f, 0, 1.56f} * h, V3{-.045f, .02f, 1.67f} * h, V3{-.035f, .03f, 1.77f} * h}, .008f * h, 5, holz, .003f * h);
	for (int i = 0; i < 5; ++i) { const float u = float(i) / 4; const V3 p = mix(V3{-.045f, .02f, 1.67f}, V3{.10f, .004f, 1.745f}, u) * h, d = norm(V3{-.3f + u, i % 2 ? .8f : -.8f, .5f}), q = norm(cross(d, kHoch)); k.triFace(Mat::Foliage, p, p + d * (.030f * h) + q * (.016f * h), p + d * (.066f * h), hex(0x6f8f48)); k.triFace(Mat::Foliage, p, p + d * (.066f * h), p + d * (.030f * h) - q * (.016f * h), hex(0x5d7d3c)); }
	const V3 l = kAnStab * h; k.tube(Mat::Rope, l + V3{.006f, 0, .315f} * h, V3{.243f, 0, 1.70f} * h, .0035f * h, .0035f * h, 5, hex(0xb9b08e), false); laterne(k, l, gelb, laternenmass * h);
}
const Geo& laternenglas() { static const Geo G = [] { Geo g; Kit k(g, {}, 3); k.collide = false; Col c = hex(0xbfd8d0); k.lathe(Mat::Glass, kAnStab, {{.050f, .014f}, {.082f, .075f}, {.086f, .115f}, {.070f, .180f}, {.040f, .228f}}, 14, c); return g; }(); return G; }

// Ein Traeger aus einem Stueck, fuer die zweite Reihe: Untergewand, offener Umhang mit Falten und Saum, Kapuze oder Haar, Gesicht, Haende
Geo traeger(int art, bool gelb) {
	Geo g; Kit k(g, {}, uint32_t(art) * 7u + 3u); k.collide = false; const float h = gross(art), kk = art == 3 ? 1.12f : 1.f; const Col stoff = umhangfarbe(art) * .95f, saum = mix(hex(0xb9a878), stoff, .25f), unter = mix(hex(0xb8ad94), stoff, .35f) * .8f, haarC = art == 2 ? hex(0xc9c6b8) : art == 1 ? hex(0x6b4a30) : hex(0x3a2c24), hautC = art % 2 ? hex(0xe0b592) : hex(0xc99a78); const float ph = float(art) * 1.7f;
	const auto falten = [&](float a, float t) { return 1 + (.055f * std::sin(a * 9 + ph) + .035f * std::sin(a * 15 + ph * 2 + t * 1.5f) + .02f * std::sin(a * 23 + ph)) * std::pow(1 - t, .7f); };
	{ std::vector<std::vector<V3>> r; for (int z = 0; z <= 8; ++z) { const float t = float(z) / 8; std::vector<V3> q; for (int i = 0; i < 28; ++i) { const float a = kTau * float(i) / 28, f = 1 + .05f * std::sin(a * 11 + ph) * (1 - t); q.push_back(V3{std::cos(a) * mix(.175f, .095f, t) * f, std::sin(a) * mix(.20f, .15f, t) * f, mix(.07f, 1.40f, t)} * h); } r.push_back(q); } haut(g.m[size_t(Mat::Cloth)], r, true, [&](size_t z, size_t) { Col c = z == 0 ? saum : unter * (.8f + .025f * float(z)); c.a = 0; return c; }); } // Gewand
	k.lathe(Mat::Leather, V3{0, 0, .98f} * h, {{.142f * h, -.02f * h}, {.150f * h, 0}, {.142f * h, .02f * h}}, 20, hex(0x5a4030)); k.sphere(Mat::Brass, V3{.150f, 0, .98f} * h, V3{.012f, .022f, .020f} * h, 8, kBronze);
	const int nA = 44, nZ = 15; std::vector<std::vector<V3>> r; std::vector<V3> links, rechts, unten; for (int z = 0; z <= nZ; ++z) { const float t = float(z) / float(nZ); std::vector<V3> q; const float offen = mix(.62f, .10f, std::pow(t, 1.4f)), tief = t < .86f ? mix(.275f, .150f, std::pow(t / .86f, .8f)) : mix(.150f, .075f, (t - .86f) / .14f), breit = t < .86f ? mix(.315f, .245f, t / .86f) : mix(.245f, .082f, smooth(0, 1, (t - .86f) / .14f)), H = t < .86f ? mix(.05f, 1.33f, t / .86f) : mix(1.33f, 1.485f, (t - .86f) / .14f);
		for (int i = 0; i <= nA; ++i) { const float a = offen + (kTau - 2 * offen) * float(i) / float(nA), f = falten(a, t); q.push_back(V3{std::cos(a) * tief * f - .01f, std::sin(a) * breit * f, H + (z == 0 ? .012f * std::sin(a * 9 + ph) : 0.f)} * h); } rechts.push_back(q.front() * 1.f); links.push_back(q.back()); if (!z) unten = q; r.push_back(q); }
	haut(g.m[size_t(Mat::Cloth)], r, false, [&](size_t z, size_t i) { const float a = kTau * float(i) / float(nA); Col c = stoff * (.86f + .16f * float(z) / float(nZ) + .10f * std::sin(a * 9 + ph)); if (z == 1) c = mix(c, saum, .55f); c.a = 0; return c; });
	k.path(Mat::Cloth, unten, .010f * h, 5, saum); k.path(Mat::Cloth, rechts, .009f * h, 5, saum); k.path(Mat::Cloth, links, .009f * h, 5, saum); k.sphere(Mat::Brass, V3{.082f, 0, 1.452f} * h, V3{.012f, .024f, .018f} * h, 9, kBronze); // Spange
	// Kopf
	const V3 K = V3{.025f, 0, 1.625f} * h; const auto m = [&](V3 p) { return K + p * (h * kk); }; k.lathe(Mat::Skin, V3{.008f, 0, 1.44f} * h, {{.048f * h, 0}, {.044f * h, .10f * h}}, 12, hautC * .9f); k.sphere(Mat::Skin, m({-.006f, 0, .018f}), V3{.092f, .077f, .100f} * (h * kk), 20, hautC); k.sphere(Mat::Skin, m({.022f, 0, -.052f}), V3{.060f, .054f, .062f} * (h * kk), 16, hautC);
	for (const float s : {-1.f, 1.f}) { k.sphere(Mat::Eye, m({.0775f, s * .030f, .010f}), V3{.0085f, .0135f, .0075f} * (h * kk), 10, hex(0xf0ece0)); k.sphere(Mat::Eye, m({.0845f, s * .030f, .010f}), V3{.0035f, .0062f, .0066f} * (h * kk), 8, art % 2 ? hex(0x4a6a50) : hex(0x55707c)); k.path(Mat::Hair, {m({.0835f, s * .014f, .0180f}), m({.0865f, s * .030f, .0215f}), m({.074f, s * .046f, .0150f})}, .0019f * h, 4, haarC * .7f); k.path(Mat::Hair, {m({.0860f, s * .012f, .0330f}), m({.0860f, s * .030f, .0390f}), m({.0720f, s * .049f, .0330f})}, .0032f * h, 4, haarC * .8f, .0016f * h);
		k.path(Mat::Skin, {m({-.004f, s * .070f, -.012f}), m({-.012f, s * .088f, .012f}), m({-.030f, s * .108f, .062f})}, .013f * h, 7, hautC * 1.02f, .002f * h); }
	k.path(Mat::Skin, {m({.0830f, 0, .022f}), m({.0980f, 0, -.012f}), m({.0860f, 0, -.024f})}, .0085f * h, 7, hautC * 1.03f, .0105f * h); k.path(Mat::Skin, {m({.0720f, -.021f, -.0525f}), m({.0820f, 0, -.0500f}), m({.0720f, .021f, -.0525f})}, .0040f * h, 5, hex(0xb0705c)); k.path(Mat::Skin, {m({.0730f, -.015f, -.0590f}), m({.0815f, 0, -.0580f}), m({.0730f, .015f, -.0590f})}, .0048f * h, 5, hex(0xb87c66));
	const auto kappe = [&](float R, float tiefe, float rand, float hinten, Mat M, Col c, float spitze) { std::vector<std::vector<V3>> q; for (int u = 0; u <= 9; ++u) { const float t = float(u) / 9, rr = std::sqrt(std::max(0.f, 1 - std::pow(t, 2.3f))); std::vector<V3> p; for (int i = 0; i < 26; ++i) { const float a = kTau * float(i) / 26, ob = std::sin(a); p.push_back(m(V3{rand - hinten * t + (ob < 0 ? .035f * ob * (1 - t) : .012f * ob * (1 - t)), std::cos(a) * R * rr * (1 + .03f * std::sin(a * 7 + u)), .010f + ob * (R + tiefe) * rr + spitze * t * t})); } q.push_back(p); } haut(g.m[size_t(M)], q, true, [&](size_t u, size_t i) { Col f = c * (.86f + .02f * float(u) + .08f * std::sin(float(i) * 1.7f)); f.a = M == Mat::Cloth ? 0.f : 1.f; return f; }); return q; };
	if (art != 2) { const auto q = kappe(.112f, .030f, .072f, .215f, Mat::Cloth, stoff, -.010f); std::vector<V3> rand = q[0]; rand.push_back(rand[0]); k.path(Mat::Cloth, rand, .0085f * h, 5, saum); for (const float s : {-1.f, 1.f}) for (int i = 0; i < 5; ++i) { const float o = .010f * float(i); k.path(Mat::Hair, {m({.066f - o, s * (.030f + o * 1.2f), .098f}), m({.082f - o, s * (.064f + o * .4f), .050f}), m({.066f - o, s * (.078f + o * .3f), -.030f}), m({.070f - o * .6f, s * (.074f + o * .5f), -.105f - .012f * float(i % 3)})}, .0075f * h, 5, haarC * (.85f + .08f * float(i % 3)), .002f * h); } } // Kapuze, darunter fallen Straehnen heraus
	else { kappe(.088f, .022f, .044f, .150f, Mat::Hair, haarC, .006f); for (int i = 0; i < 34; ++i) { const float a = mix(-2.45f, 2.45f, float(i) / 33) + kPi, l = .20f + .05f * std::sin(float(i) * 2.3f), seit = std::sin(a), vor = std::cos(a); k.path(Mat::Hair, {m({-.006f + vor * .012f, seit * .020f, .124f}), m({-.004f + vor * .074f, seit * .072f, .078f}), m({-.004f + vor * .098f, seit * .090f, .0f}), m({-.012f + vor * .098f, seit * .094f, -.09f}), m({-.020f + vor * .104f, seit * .104f, -l})}, .012f * h, 5, haarC * (.80f + .10f * float(i % 4)), .003f * h); } k.path(Mat::Brass, {m({.070f, -.062f, .056f}), m({.093f, 0, .062f}), m({.070f, .062f, .056f})}, .0032f * h, 5, kBronze); }
	// Arme: rechts haelt den Stab, links haengt unter dem Umhang hervor
	const V3 hand = kHand * h; for (int s = 0; s < 2; ++s) { const std::vector<V3> p = s ? std::vector<V3>{V3{0, .15f, 1.30f} * h, V3{.05f, .222f, 1.12f} * h, V3{.18f, .235f, 1.075f} * h, hand - V3{.045f, -.008f, .005f} * h} : std::vector<V3>{V3{0, -.15f, 1.30f} * h, V3{0, -.218f, 1.10f} * h, V3{.09f, -.240f, .92f} * h, V3{.13f, -.228f, .85f} * h}; k.path(Mat::Cloth, p, .050f * h, 10, stoff * 1.02f, .052f * h); const V3 e = p.back(), d = norm(e - p[2]); k.path(Mat::Cloth, {e - d * (.014f * h), e + d * (.006f * h)}, .055f * h, 10, saum); const V3 f = s ? hand : e + d * (.055f * h); k.sphere(Mat::Skin, s ? hand - V3{.022f, -.006f, 0} * h : f, V3{.030f, .024f, .040f} * h, 10, hautC); k.path(Mat::Skin, {e, s ? hand - V3{.026f, -.006f, 0} * h : f}, .022f * h, 8, hautC);
		for (int i = 0; i < 4; ++i) { const float o = (.030f - .020f * float(i)) * h; if (s) k.path(Mat::Skin, {hand + V3{-.018f * h, .024f * h, o}, hand + V3{.010f * h, .026f * h, o}, hand + V3{.026f * h, .006f * h, o - .003f}, hand + V3{.016f * h, -.018f * h, o - .004f}}, .0088f * h, 6, hautC, .0072f * h); else k.path(Mat::Skin, {f + V3{.004f * h, -o * .4f, -.02f * h}, f + V3{.014f * h, -o * .5f, -.055f * h}, f + V3{.006f * h, -o * .4f, -.082f * h}}, .0085f * h, 6, hautC, .0062f * h); } }
	for (const float s : {-1.f, 1.f}) { k.path(Mat::Leather, {V3{-.015f, s * .085f, .33f} * h, V3{-.012f, s * .085f, .10f} * h, V3{.0f, s * .085f, .055f} * h}, .050f * h, 9, hex(0x4a3a2e), .044f * h); k.sphere(Mat::Leather, V3{.055f, s * .087f, .038f} * h, V3{.120f, .045f, .040f} * h, 12, hex(0x43352a)); }
	{ Geo S; Kit ks(S, {}, 5); ks.collide = false; stab(ks, gelb, h, 1.15f); for (size_t i = 0; i < size_t(Mat::Count); ++i) if (!S.m[i].empty()) g.m[i].append(S.m[i], Xf{V3{kHand.x, kHand.y, 0} * h, {}}); } return g;
}
Geo fernTraeger(int art, bool gelb) { // ab 14 m: Umhang mit Falten, Kapuze, Gesicht, ein Arm haelt den Stab, der andere haengt
	Geo g; Kit k(g, {}, uint32_t(art) + 3u); k.collide = false; Col c = umhangfarbe(art); c.a = 0; const float h = gross(art);
	const auto ring = [&](float z, float tief, float breit, float falte) { std::vector<V3> r; for (int i = 0; i < 14; ++i) { const float a = kTau * float(i) / 14, f = 1 + falte * (i % 2 ? 1.f : -1.f); r.push_back(V3{std::cos(a) * tief * f, std::sin(a) * breit * f, z} * h); } return r; };
	haut(g.m[size_t(Mat::Cloth)], {ring(.06f, .26f, .30f, .08f), ring(.60f, .19f, .25f, .06f), ring(1.05f, .15f, .23f, .03f), ring(1.32f, .13f, .235f, .02f), ring(1.44f, .09f, .15f, 0), ring(1.50f, .065f, .07f, 0)}, true, [&](size_t z, size_t i) { Col f = c * (i % 2 ? 1.05f : .88f) * (z ? 1.f : .85f); f.a = 0; return f; });
	const V3 kopf = V3{.03f, 0, 1.62f} * h; k.sphere(Mat::Skin, kopf, V3{.088f, .075f, .11f} * std::sqrt(h), 9, art % 2 ? hex(0xe0b592) : hex(0xc99a78)); k.sphere(art == 2 ? Mat::Hair : Mat::Cloth, kopf + V3{-.035f, 0, .025f} * h, V3{.105f, .105f, .125f} * std::sqrt(h), 10, art == 2 ? hex(0xc9c6b8) : c); for (const float s : {-1.f, 1.f}) k.box(Mat::Leather, V3{.04f, s * .08f, .035f} * h, V3{.11f, .045f, .035f} * h, hex(0x3f362c));
	const V3 hand = kHand * h; k.path(Mat::Cloth, {V3{0, .20f, 1.34f} * h, V3{.08f, .26f, 1.10f} * h, hand}, .048f * h, 5, c); k.path(Mat::Cloth, {V3{0, -.20f, 1.34f} * h, V3{-.02f, -.27f, 1.06f} * h, V3{.06f, -.25f, .82f} * h}, .046f * h, 5, c);
	k.path(Mat::Bark, {V3{kHand.x, kHand.y, .02f} * h, V3{kHand.x, kHand.y, 1.5f} * h, V3{.43f, kHand.y, 1.76f} * h, V3{.565f, kHand.y, 1.72f} * h}, .015f, 4, hex(0x7c6a54)); const V3 l = (V3{kHand.x, kHand.y, 0} + kAnStab) * h; k.tube(Mat::Rope, l + kHoch * (.28f * h), l + kHoch * (.36f * h), .005f, .005f, 3, hex(0xb9b08e), false); k.lathe(Mat::Glow, l, {{0, 0}, {.085f * h, .08f * h}, {.066f * h, .18f * h}, {0, .27f * h}}, 7, (gelb ? hex(0xffb058) : hex(0x9aebd0)) * .95f); return g;
}
Geo weiterTraeger(int art, bool gelb) { // ab 26 m: nur noch Umriss, Gesicht und Licht, denn es sind ueber hundert
	Geo g; Kit k(g, {}, uint32_t(art) + 3u); k.collide = false; Col c = umhangfarbe(art); c.a = 0; const float h = gross(art), w = std::sqrt(h);
	const auto ring = [&](float z, float tief, float breit) { std::vector<V3> r; for (int i = 0; i < 7; ++i) { const float a = kTau * float(i) / 7; r.push_back(V3{std::cos(a) * tief, std::sin(a) * breit, z} * h); } return r; };
	haut(g.m[size_t(Mat::Cloth)], {ring(.06f, .26f, .30f), ring(1.05f, .15f, .23f), ring(1.34f, .13f, .23f), ring(1.50f, .065f, .07f)}, true, [&](size_t z, size_t i) { Col f = c * (i % 2 ? 1.05f : .88f) * (z ? 1.f : .85f); f.a = 0; return f; });
	const V3 kopf = V3{.03f, 0, 1.62f} * h; k.sphere(Mat::Skin, kopf, V3{.088f, .075f, .11f} * w, 5, art % 2 ? hex(0xe0b592) : hex(0xc99a78)); k.sphere(art == 2 ? Mat::Hair : Mat::Cloth, kopf + V3{-.035f, 0, .025f} * h, V3{.105f, .105f, .125f} * w, 6, art == 2 ? hex(0xc9c6b8) : c);
	k.path(Mat::Cloth, {V3{0, .20f, 1.34f} * h, V3{.08f, .26f, 1.10f} * h, kHand * h}, .048f * h, 3, c); k.path(Mat::Bark, {V3{kHand.x, kHand.y, .02f} * h, V3{kHand.x, kHand.y, 1.5f} * h, V3{.43f, kHand.y, 1.76f} * h, V3{.565f, kHand.y, 1.72f} * h}, .015f, 3, hex(0x7c6a54));
	k.lathe(Mat::Glow, (V3{kHand.x, kHand.y, 0} + kAnStab) * h, {{0, 0}, {.085f * h, .09f * h}, {.066f * h, .18f * h}, {0, .27f * h}}, 5, (gelb ? hex(0xffb058) : hex(0x9aebd0)) * .95f); return g;
}
std::shared_ptr<PropMesh> netz(const std::string& id, std::vector<Geo> l, std::vector<float> bis) { auto m = std::make_shared<PropMesh>(); m->id = id; m->lod = std::move(l); m->upTo = std::move(bis); m->bound(); return m; }

HeroLook aussehen(int i) { // vier aus dem Volk der Elfen, im Umhang; keine und keiner sieht aus wie jemand aus dem Dorf
	static const struct { uint32_t saat; float sex; const char* kleid; uint32_t stoff, zweit, leder; } W[kEcht] = {{4711, -1, "hemd=rankenhemd jacke=mondmantel beine=hose schuhe=spitzstiefel.1 guertel=schaerpe umhang=umhang.lang schmuck=stirnreif.1", 0x5f7470, 0xc9bf9e, 0x5c4432}, {907, 1, "hemd=rankenhemd jacke=blattwams beine=hose.1 schuhe=spitzstiefel haende=armriemen umhang=laubumhang schmuck=ohrranken.1", 0x4f5d46, 0xb8ad8a, 0x4a3a2c}, {2203, -1, "hemd=rankenhemd.2 jacke= beine=rock.lang schuhe=wickelschuhe guertel=schaerpe umhang=umhang.lang.1 schmuck=stirnreif", 0x7d7a6a, 0xd8cdb0, 0x5a4030}, {3391, 1, "hemd=rankenhemd.1 jacke=mondmantel.1 beine=hose schuhe=wickelschuhe umhang=umhang.lang schmuck=ohrranken", 0x5b566a, 0xb7b0c0, 0x4c3c34}};
	const auto& w = W[i]; HeroLook l = heroDice(w.saat, int(Volk::Elfen), w.sex); dressIn(l, w.kleid); l[Dye::Stoff] = hex(w.stoff); l[Dye::Zweit] = hex(w.zweit); l[Dye::Schnur] = hex(0xb9a060); l[Dye::Leder] = hex(w.leder); l.body.paint = l.body.scar = 0; clampHero(l); return l;
}

struct ZugActor : StageActor {
	struct Echt { HeroBody b; Figure f; Mover m; bool gesetzt = false, an = false; uint32_t id = ~0u; HeroCalm calm; float still = 0; }; std::unique_ptr<Echt[]> E_ = std::make_unique<Echt[]>(kEcht); std::vector<Xf> pose;
	struct Reihe { Echt* a; Echt* begin() const { return a; } Echt* end() const { return a + kEcht; } Echt& operator[](size_t i) const { return a[i]; } Echt* data() const { return a; } }; const Reihe E{E_.get()};
	void reset() override { for (Echt& e : E) { e.b.rest(); e.f.reset(); e.an = false; e.id = ~0u; } }
	static const std::shared_ptr<const PropMesh>& leib(int art, bool gelb) { static const std::array<std::shared_ptr<const PropMesh>, 8> N = [] { std::array<std::shared_ptr<const PropMesh>, 8> n; for (int i = 0; i < 8; ++i) n[size_t(i)] = netz("hochlaub.traeger." + std::to_string(i), {traeger(i / 2, i % 2)}, {1e9f}); return n; }(); return N[size_t(art * 2 + int(gelb))]; }
	static const std::shared_ptr<const PropMesh>& stabnetz(bool gelb) { static const std::array<std::shared_ptr<const PropMesh>, 2> N = [] { std::array<std::shared_ptr<const PropMesh>, 2> n; for (int i = 0; i < 2; ++i) { Geo g; Kit k(g, {}, 5); k.collide = false; stab(k, i, 1, 1); n[size_t(i)] = netz("hochlaub.stab." + std::to_string(i), {std::move(g)}, {1e9f}); } return n; }(); return N[size_t(gelb)]; }
	void tick(StageCtx& c) override {
		const Lichterzug& Z = c.s.zug; nahesGlas().clear(); if (!Z.stand || dist(c.eye, lichterMitte()) > 330) { for (Echt& e : E) { e.an = false; e.id = ~0u; } return; }
		const bool echt = heroReady() && c.s.staged; if (echt && dist(c.eye, lichterMitte()) < 130) for (Echt& e : E) { if (!e.gesetzt) { e.gesetzt = true; e.b.set(aussehen(int(&e - E.data())), aussehen(int(&e - E.data())).dressed(), 0x5E1Fu + uint64_t(&e - E.data())); } if (e.b.build()) break; } // schon im Dunkeln, ein Schritt je Bild
		if (Z.stand != 2) return; const std::vector<Traeger> L = laternenleute(c.g, Z);
		// Wer ist eine echte Figur? Die Naechsten; wer es schon ist, bleibt es, bis jemand deutlich naeher steht
		struct Nah { float d; size_t i; }; std::vector<Nah> nah; if (echt) for (size_t i = 0; i < L.size(); ++i) { float d = dist(L[i].p + kHoch * 1.2f, c.eye); if (L[i].art == 3 || d > kFein + 2) continue; const V3 v = rot(c.s.cam.out.q.inv(), L[i].p + kHoch * 1.2f - c.eye); if (v.x < -.5f) d += 6; for (const Echt& e : E) if (e.an && e.id == L[i].id) d *= .7f; if (d < kFein) nah.push_back({d, i}); }
		std::sort(nah.begin(), nah.end(), [](const Nah& a, const Nah& b) { return a.d < b.d; }); if (nah.size() > size_t(kEcht)) nah.resize(size_t(kEcht)); std::vector<int> wer(L.size(), -1);
		for (Echt& e : E) { bool da = false; for (const Nah& n : nah) if (e.an && L[n.i].id == e.id) { wer[n.i] = int(&e - E.data()); da = true; } if (!da) { e.an = false; e.id = ~0u; } } for (const Nah& n : nah) if (wer[n.i] < 0) for (Echt& e : E) if (!e.an && e.b.ready) { e.an = true; e.id = L[n.i].id; e.f.reset(); e.b.rest(); e.calm.free(); e.still = 0; wer[n.i] = int(&e - E.data()); break; }
		struct Schein { float d; V3 p; bool gelb; }; std::vector<Schein> schein;
		for (size_t i = 0; i < L.size(); ++i) { const Traeger& T = L[i]; const bool gelb = laterneWarm(T.id); const V3 kopf = T.p + kHoch * (1.4f * gross(T.art)); const float d = dist(kopf, c.eye); if (d >= kFein) continue; /* zeichnet Lichterzug::bau */ BodyFx fx; fx.tint.a = smooth(.55f, 1.15f, d); if (fx.tint.a < .02f) continue; // wem das Auge zu nahe kommt, der loest sich auf statt das Bild zu verdecken
			if (wer[i] >= 0) { figur(c, E[size_t(wer[i])], T, gelb, d, fx, uint32_t(wer[i])); continue; }
			const float wiege = T.tempo > .05f ? 1.f : .25f; V3 p = T.p; if (T.tempo > .05f) p.z += .03f * std::fabs(std::sin(T.gang)); const Xf x{p, qYaw(T.yaw + .05f * wiege * std::sin(T.gang)) * Quat::axis({1, 0, 0}, .02f * wiege * std::sin(T.gang))}; c.st.put(leib(T.art, gelb), x, fx, kSchluessel + 64 + T.id);
			const float h = gross(T.art); const Xf S = x * Xf{V3{kHand.x, kHand.y, 0} * h, {}}; nahesGlas().push_back({S, h}); schein.push_back({d, S.at((kAnStab + V3{.10f, 0, .1f}) * h), gelb}); }
		std::sort(schein.begin(), schein.end(), [](const Schein& a, const Schein& b) { return a.d < b.d; }); for (size_t i = 0; i < schein.size() && i < size_t(kSchein); ++i) licht(c, schein[i].p, schein[i].gelb, schein[i].d, float(i));
	}
	static void licht(StageCtx& c, V3 p, bool gelb, float d, float ph) { GlowLight l; l.p = p; l.radius = 4.f; l.c = gelb ? V3{1.f, .66f, .34f} : V3{.50f, .95f, .80f}; const float t = float(std::fmod(c.g.time, 628.318530718)); l.power = .26f * (1 + .05f * std::sin(t * 7.3f + ph * 2)) * smooth(kFein, kFein - 4, d); l.prio = 3; if (l.power > .02f) c.st.lights.push_back(l); }
	void figur(StageCtx& c, Echt& e, const Traeger& T, bool gelb, float d, const BodyFx& fx, uint32_t nr) {
		Mover& m = e.m; m.mode = Move::Ground; m.modeTime += c.dt; m.p = T.p; m.yaw = T.yaw; m.v = yawDir(T.yaw) * T.tempo; m.wallN = {}; Figure& f = e.f; f.onStage = true; f.look.glider = false; f.look.h = heroScale(*e.b.fit); f.leib = e.b.fit;
		FigureInput in; in.m = &m; in.world = &c.g.world; in.wind = c.g.wind.at(T.p) * .4f; in.reduced = c.o.reduced; const int pl = c.local; if (pl >= 0 && size_t(pl) < c.g.players.size() && T.tempo < .05f) { const V3 q = c.g.players[size_t(pl)].m.p + kHoch * 1.5f; if (dist(q, T.p) < 7 && dot(norm(flat(q - T.p)), yawDir(T.yaw)) > .2f) { in.looking = true; in.lookAt = q; } } // wer steht, sieht einen an
		f.tick(c.dt, in); Face face; const float h = e.b.fit->height / 1.75f; const Quat dreh = qYaw(T.yaw + .03f * std::sin(T.gang * .5f)); const V3 fuss = T.p + rot(dreh, V3{kHand.x, kHand.y, 0} * h), neig = norm(V3{0, 0, 1} + yawDir(T.yaw) * (.02f * std::sin(T.gang)));
		const Xf S{fuss, (Quat::between(kHoch, neig) * dreh).normalized()}; const V3 griff = S.at(V3{0, 0, kGriff} * h); // die Rechte greift um den Stab
		f.grip[1] = griff; f.firm[1] = 1; for (float& k : f.pose.curl[1]) k = .92f; const V3 arm = norm(griff - (f.j.shoulder[1] - kHoch * .27f * h)); f.j.hand[1].q = lookQuat(neig, -arm);
		heroPose(f, *e.b.fit, pose, face); face.smile = .25f; const bool steht = f.speed < .12f; e.still = steht ? std::min(1.f, e.still + c.dt) : 0; bodyPose(*e.b.fit, face, pose); HairAir air; air.wind = in.wind; air.wet = c.g.wetAt(T.p) * .5f; air.reduced = c.o.reduced; e.b.draw(c.st, pose, face, air, T.p.z, c.dt, d, kSchluessel + nr * 4, fx); c.st.put(stabnetz(gelb), S, fx, kSchluessel + 32 + nr, V3{h, h, h}); nahesGlas().push_back({S, h});
		licht(c, S.at((kAnStab + V3{.10f, 0, .1f}) * h), gelb, d, float(nr) + 9);
	}
};
// Feuer in den Doerfern: Zungen und ein heller Kern aus dem Effektbaukasten, dazu Funken. In den Bauten liegen nur Scheite und Glut (HousePlan::flammen)
struct HerdActor : StageActor {
	float funken = 0; void reset() override { funken = 0; }
	void tick(StageCtx& c) override {
		for (size_t h = 0; h < hamlets().size(); ++h) { const LandSite* o = landSite(hamlets()[h].site); if (!o || len(V2{o->p.x - c.eye.x, o->p.y - c.eye.y}) > 220) continue; const std::vector<Flamme>& F = hamletPlan(h).flammen; // Plaene entstehen erst, wenn jemand in die Naehe kommt
			for (size_t i = 0; i < F.size(); ++i) { const float s = F[i].s, d = dist(F[i].p, c.eye), w = F[i].draussen ? 110.f : 30.f; if (d > w) continue; const V3 p = F[i].p; const float t = float(std::fmod(c.g.time, 512.0)) + float(i) * 3.1f, fl = .90f + .07f * std::sin(t * 8.3f) + .04f * std::sin(t * 21.7f), nah = smooth(w, w * .73f, d);
				const auto zunge = [&](V3 q, float m, Col f, float stark) { f.a *= nah; c.fx.hold(Form::Card, int(Paint::Flame), 0, p + q * s, m * s * fl, .4f, f, stark).kind |= ((uint32_t(m * 997) + uint32_t(i) * 53u) & 255u) << 24; }; // jede Zunge mit eigener Saat, sonst reisst bei allen im selben Moment dieselbe Spitze ab
				zunge({.03f, .02f, .33f}, .42f, hex(0xff9234), 1.9f); if (d < 45) zunge({.02f, -.04f, .17f}, .17f, hex(0xffe6a8), 2.8f); if (d < 30) { zunge({-.10f, .13f, .24f}, .30f, hex(0xff7a24), 1.6f); zunge({.08f, -.15f, .22f}, .28f, hex(0xff8a2c), 1.6f); zunge({.06f, .05f, .22f}, .24f, hex(0xffc86c), 2.3f); if (s > 1.2f) { zunge({.19f, .10f, .20f}, .27f, hex(0xff7a24), 1.6f); zunge({-.20f, -.09f, .21f}, .29f, hex(0xff8a2c), 1.6f); } /* grosse Feuer sind auch breit */ }
				c.fx.hold(Form::Card, int(Paint::Glow), 0, p + kHoch * (.18f * s), s * fl, .5f, withA(hex(0xff9a48), .35f * nah), .9f);
				if (d < 18 && c.fx.every(funken, 7, c.dt)) { Burst b; b.look = Mote::Ember; b.c0 = hex(0xffd08a); b.c1 = withA(hex(0xff7a20), 0); b.glow = 2.6f; b.size = .014f; b.life = 1.5f; b.v0 = .35f; b.v1 = .95f; b.cone = .45f; b.curl = .5f; b.radius = .16f * s; b.wind = 0; c.fx.burst(p + kHoch * (.15f * s), kHoch, 1, b); } } }
	}
};
} // namespace
const Geo& laternenGlas() { return laternenglas(); }
std::vector<NahesGlas>& nahesGlas() { static std::vector<NahesGlas> x; return x; }
bool laterneWarm(uint32_t id) { return id % 5 < 3; }
const Geo& laterneFern(int art, bool gelb, bool weit) { static const std::array<Geo, 16> G = [] { std::array<Geo, 16> g; for (int i = 0; i < 8; ++i) { g[size_t(i)] = fernTraeger(i / 2, i % 2); g[size_t(i + 8)] = weiterTraeger(i / 2, i % 2); } return g; }(); return G[size_t(art * 2 + int(gelb) + (weit ? 8 : 0))]; }
std::unique_ptr<StageActor> herdActor() { return std::make_unique<HerdActor>(); }
std::unique_ptr<StageActor> zugActor() { return std::make_unique<ZugActor>(); }
} // namespace aether
