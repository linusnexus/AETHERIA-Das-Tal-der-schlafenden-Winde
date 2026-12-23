// Klinge der Nachtwache und ihre Scheide. +X laeuft zur Spitze, die Schneiden liegen in Z, die Flaechen in Y. Ursprung ist die Griffmitte der rechten Hand.
#include "Aether/Combat.h"
#include "Aether/Mesh.h"

namespace aether {
static const Col kSteel = hex(0xb9c8d2), kEdge = hex(0xe4eef2), kMessing = hex(0xd0a050), kGrip = hex(0x4a3226), kSchnur = hex(0xc8402c);

static float widthAt(float x) { const float t = sat((x - .105f) / (kBladeTip - .105f)); const float body = mix(.0285f, .0195f, t) + .0035f * std::sin(t * kPi * 1.15f); return body * std::sqrt(sat((1 - t) * 6.4f)); } // leicht tailliert, laeuft in einer schlanken Spitze aus

void bladeGeo(Kit& k, int level) {
	k.collide = false; const int N = 22; Mesh& M = k.g[Mat::Iron]; Mesh& L = k.g[Mat::Glow]; const float th = .0052f;
	auto put = [&](Mesh& m, V3 p, V3 n, float u, float v, Col c) { m.add({k.xf.at(p), k.xf.dir(norm(n)), u, v, c}); };
	// Je Seite drei Streifen: geschliffene Schneide, Flaeche, Schneide. Jede Flaeche mit eigener Normale, damit der Schliff eine Kante zeigt.
	for (float s : {-1.f, 1.f}) for (int strip = 0; strip < 3; ++strip) { const uint32_t o = uint32_t(M.v.size()); const V3 n = strip == 1 ? V3{0, s, 0} : V3{0, s * .55f, strip ? .83f : -.83f}; const Col c = strip == 1 ? kSteel : kEdge;
		for (int i = 0; i <= N; ++i) { const float t = float(i) / N, x = mix(.105f, kBladeTip, 1 - std::pow(1 - t, 1.25f)), w = widthAt(x), q = th * std::min(1.f, w / .016f), in = w * .62f; const float z0 = strip == 0 ? -w : strip == 1 ? -in : in, z1 = strip == 0 ? -in : strip == 1 ? in : w; const float y0 = strip == 0 ? 0 : q, y1 = strip == 2 ? 0 : q; put(M, {x, s * y0, z0}, n, x * 2.2f, z0 * 6, c); put(M, {x, s * y1, z1}, n, x * 2.2f, z1 * 6, c); if (i) { const uint32_t a = o + uint32_t(i) * 2; if (s > 0) M.quad(a - 2, a - 1, a + 1, a); else M.quad(a - 2, a, a + 1, a - 1); } } }
	// Lichtader in der Hohlkehle: bei jeder Stufe breiter und laenger, von Gold nach Gletscherblau
	const float len0 = level > 1 ? .80f : level ? .66f : .46f, hw = level > 1 ? .0062f : level ? .0046f : .0032f; const Col a = hex(level > 1 ? 0xffc35a : 0xe09a3c), z = hex(level > 1 ? 0xbff4ea : 0x74cfc8);
	for (float s : {-1.f, 1.f}) { const uint32_t o = uint32_t(L.v.size()); for (int i = 0; i <= 14; ++i) { const float t = float(i) / 14, x = .125f + len0 * t, w = hw * std::sqrt(sat((1 - t) * 5)) * (1 + .25f * std::sin(t * 19)); for (float e : {-1.f, 1.f}) put(L, {x, s * (th + .0007f), e * w}, {0, s, 0}, x, e, mix(a, z, t) * (level ? .55f + .15f * float(level) : .42f)); if (i) { const uint32_t q = o + uint32_t(i) * 2; if (s > 0) L.quad(q - 2, q - 1, q + 1, q); else L.quad(q - 2, q, q + 1, q - 1); } } }
	if (level) for (float s : {-1.f, 1.f}) for (int i = 0; i < 3; ++i) { const float x = .20f + .11f * float(i), y = s * (th + .001f); for (float e : {-1.f, 1.f}) k.quad(Mat::Brass, {x, y, e * .008f}, {x + .022f, y, e * .017f}, {x + .030f, y, e * .017f}, {x + .012f, y, e * .008f}, kMessing, true); } // Windzeichen, eingelegt
	// Parierstange: zwei Kranichfluegel, die zur Spitze schwingen
	for (float s : {-1.f, 1.f}) { std::vector<V3> p; for (int i = 0; i <= 7; ++i) { const float t = float(i) / 7; p.push_back({.088f + .052f * t * t, 0, s * (.008f + .098f * t)}); } k.path(Mat::Brass, p, .0105f, 8, kMessing, .0042f); for (int i = 0; i < 3; ++i) { const float t = .34f + .24f * float(i); const V3 r{.088f + .052f * t * t, 0, s * (.008f + .098f * t)}; k.path(Mat::Brass, {r, r + V3{.020f, 0, s * .010f}, r + V3{.034f - .004f * float(i), 0, s * .028f}}, .0048f, 6, kMessing, .0016f); } }
	k.box(Mat::Brass, {.092f, 0, 0}, {.013f, .0125f, .021f}, kMessing, .004f); k.sphere(Mat::Glow, {.097f, .0125f, 0}, {.0068f, .0045f, .0068f}, 8, hex(0xffc56a) * .75f); k.sphere(Mat::Glow, {.097f, -.0125f, 0}, {.0068f, .0045f, .0068f}, 8, hex(0xffc56a) * .75f);
	// Griff: Leder, darueber Messingdraht; Knauf mit gefasstem Splitter
	k.tube(Mat::Leather, {-.128f, 0, 0}, {.082f, 0, 0}, .0125f, .0142f, 10, kGrip); { std::vector<V3> p; for (int i = 0; i <= 66; ++i) { const float t = float(i) / 66, an = t * kTau * 6.5f; p.push_back({mix(-.122f, .076f, t), std::cos(an) * (.0132f + .0014f * t), std::sin(an) * (.0132f + .0014f * t)}); } k.path(Mat::Brass, p, .0011f, 4, kMessing); }
	k.tube(Mat::Brass, {-.137f, 0, 0}, {-.124f, 0, 0}, .0165f, .0150f, 12, kMessing); k.lathe(Mat::Brass, {-.137f, 0, 0}, {{.0165f, 0}, {.0200f, .009f}, {.0185f, .021f}, {.0110f, .028f}}, 12, kMessing, lookQuat({0, 0, 1}, {-1, 0, 0})); k.sphere(Mat::Glow, {-.163f, 0, 0}, {.0085f, .0085f, .0085f}, 8, hex(0xffb347) * .7f);
	k.tube(Mat::Rope, {-.133f, 0, 0}, {-.129f, 0, 0}, .0185f, .0185f, 10, kSchnur);
}
void sheathGeo(Kit& k) {
	k.collide = false; const Col le = hex(0x2f3a48); Mesh& M = k.g[Mat::Leather]; const int N = 14, S = 12; const uint32_t o = uint32_t(M.v.size());
	for (int i = 0; i <= N; ++i) { const float t = float(i) / N, x = mix(.108f, kBladeTip + .02f, t), w = mix(.037f, .027f, t) * std::sqrt(sat((1 - t) * 9 + .12f)), h = mix(.0135f, .0095f, t) * std::sqrt(sat((1 - t) * 9 + .12f)); for (int j = 0; j <= S; ++j) { const float a = kTau * float(j) / S; const V3 e{0, std::cos(a) * h, std::sin(a) * w}; M.add({k.xf.at(V3{x, 0, 0} + e), k.xf.dir(norm(V3{0, std::cos(a) / h, std::sin(a) / w})), x * 1.4f, a * .06f, le}); if (i && j) { const uint32_t q = o + uint32_t(i) * uint32_t(S + 1) + uint32_t(j), p = q - uint32_t(S + 1); M.quad(p - 1, p, q, q - 1); } } }
	for (float x : {.113f, .30f, .36f}) k.lathe(Mat::Brass, {x, 0, 0}, {{.0390f, -.007f}, {.0410f, -.004f}, {.0410f, .004f}, {.0390f, .007f}}, 16, kMessing, lookQuat({0, 0, 1}, {1, 0, 0})); // Ringe werden unten flachgedrueckt
	for (Vertex& v : k.g[Mat::Brass].v) { V3 p = rot(k.xf.q.inv(), v.p - k.xf.p); p.y *= .40f; v.p = k.xf.at(p); }
	k.box(Mat::Brass, {kBladeTip - .018f, 0, 0}, {.050f, .0078f, .0215f}, kMessing, .006f); std::vector<V3> strap; for (int i = 0; i <= 8; ++i) { const float t = float(i) / 8; strap.push_back({mix(.30f, .02f, t), .022f + .030f * std::sin(t * kPi), -.030f - .02f * t}); } k.path(Mat::Leather, strap, .0065f, 6, kGrip); k.path(Mat::Rope, {{.36f, .018f, .03f}, {.375f, .024f, -.02f}, {.40f, .020f, -.085f}, {.408f, .018f, -.15f}}, .0032f, 5, kSchnur); k.lathe(Mat::Rope, {.408f, .018f, -.15f}, {{.0035f, .0f}, {.0075f, -.012f}, {.0100f, -.055f}, {.0f, -.058f}}, 8, kSchnur);
}

} // namespace aether
