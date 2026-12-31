// Abstandsfelder der ausgeformten Teile. +X ist vorn, +Z oben. Ein Kopf misst rund 1 im Halbmesser, der Rumpf ist in Koerperhoehen, Glieder und Haende haben die Laenge 1.
#include "NightForm.h"
#include "Nets.h"
#include <memory>

namespace aether {
namespace {
float smin(float a, float b, float k) { const float q = std::max(k - std::fabs(a - b), 0.f) / k; return std::min(a, b) - q * q * k * .25f; }
float smax(float a, float b, float k) { return -smin(-a, -b, k); }
float ell(V3 p, V3 c, V3 r) { p = p - c; const float a = len(V3{p.x / r.x, p.y / r.y, p.z / r.z}), b = len(V3{p.x / (r.x * r.x), p.y / (r.y * r.y), p.z / (r.z * r.z)}); return b < 1e-4f ? -std::min(r.x, std::min(r.y, r.z)) : a * (a - 1) / b; }
float kap(V3 p, V3 a, V3 b, float ra, float rb) { const V3 d = b - a; const float h = sat(dot(p - a, d) / std::max(1e-6f, len2(d))); return len(p - a - d * h) - mix(ra, rb, h); }
float zug(V3 p, const V3* a, const float* r, int n, float k) { float d = 1e3f; for (int i = 0; i + 1 < n; ++i) d = smin(d, kap(p, a[i], a[i + 1], r[i], r[i + 1]), k); return d; }
float linie(V3 p, float f, uint32_t s, float w) { return smooth(w, w * .25f, std::fabs(vnoise3(p * f, s) - .5f)); } // duenne, irrende Linien
float riss(V3 p, float f, uint32_t s, float w, float selten) { return linie(p, f, s, w) * smooth(selten, selten + .10f, vnoise3(p * (f * .45f) + V3{3.1f, 7.7f, 1.9f}, s + 9)); }
float rau(V3 p, float f, uint32_t s) { return vnoise3(p * f, s) - .5f; }
struct Mal { float d, zwei = .2f, hell = 1, glut = 0; }; // Abstand und was dort zu malen ist

// ------------------------------------------------------------------ Rachen: Keil, Kroetenmaul, Ramme. Masse wie Zaehne, Augen und Hoerner in Bau::kopf
constexpr float kLX[3] = {1.30f, .84f, .92f}, kLY[3] = {.62f, 1.10f, .84f}, kJX[3] = {.96f, 1.02f, 1.14f};
float lippe(V3 q, float vorn, float ly, float z, float r) { if (q.x > .06f) { const float a = std::atan2(q.y / (.80f * ly), (q.x - .06f) / (vorn - .06f)); return len(q - V3{.06f + (vorn - .06f) * std::cos(a), .80f * ly * std::sin(a), z + .035f * std::cos(a * 6)}) - r; } return len(q - V3{std::max(q.x, -.12f), .80f * ly, z}) - r; }
Mal rachen(V3 p, int f) {
	const float lx = kLX[f], ly = kLY[f], tip = 1.18f * lx; const V3 q{p.x, std::fabs(p.y), p.z}; Mal m;
	float d = ell(q, {-.05f, 0, .30f}, {.78f, ly * .92f, f == 1 ? .42f : .50f}); d = smin(d, ell(q, {.40f * lx, 0, .17f}, {.80f * lx, ly * .72f, f == 0 ? .22f : .28f}), .22f); d = smin(d, ell(q, {-.55f, 0, .10f}, {.42f, ly * .70f, .42f}), .20f); // Hirnschale, Schnauze, Nacken
	d = smin(d, ell(q, {-.16f, ly * .74f, .02f}, {.36f, .17f, .36f}), .10f); // Kaumuskel
	const float braue = std::min(kap(q, {-.16f, .72f * ly, .58f}, {.32f, .70f * ly, .72f}, .08f, .15f), kap(q, {.32f, .70f * ly, .72f}, {.86f, .14f * ly, .44f}, .15f, .06f)); d = smin(d, braue, .08f);
	const float joch = kap(q, {.12f, .88f * ly, .16f}, {.78f * lx, .52f * ly, .12f}, .06f, .08f); d = smin(d, joch, .07f);
	d = smin(d, kap(q, {.45f * lx, 0, .42f}, {tip * .84f, 0, f == 0 ? .28f : .36f}, .10f, .13f), .10f); d = smin(d, len(q - V3{tip * .88f, .16f * ly, f == 0 ? .22f : .29f}) - .10f, .07f); // Nasenruecken, Nuestern
	const float hoehle = len(q - V3{.56f, .64f * ly, .46f}) - .21f; d = smax(d, -hoehle, .06f); const float nase = len(q - V3{tip * .985f, .20f * ly, f == 0 ? .23f : .30f}) - .058f; d = smax(d, -nase, .03f); d = smax(d, -ell(q, {.42f * lx, .78f * ly, .34f}, {.24f, .12f, .10f}), .08f); // Augenhoehle, Nuester, Grube unter dem Auge
	d += .024f * std::sin(p.x * 30 + q.y * 9) * smooth(.30f * lx, .5f * lx, p.x) * smooth(tip * .9f, tip * .7f, p.x) * smooth(.22f, .32f, p.z); // gerunzelte Schnauze
	const float maul = ell(q, {.42f * lx, 0, -.17f}, {.84f * lx, ly * .66f, .21f}); d = smax(d, -maul, .05f); const float lp = lippe(q, tip, ly, .03f, .072f); d = smin(d, lp, .06f);
	for (int i = 0; i < 3; ++i) { const float o = float(i) * .17f; d = smax(d, -kap(p, {-.30f + o, -.80f * ly, .74f - o * .3f}, {.48f + o, -.42f * ly, .30f - o * .4f}, .030f, .012f), .035f); } // drei alte Schmisse ueber dem rechten Auge
	d -= .055f * rau(p, 4.5f, 11) + .030f * std::max(0.f, rau(p, 11, 12)); const float r = riss(p, 2.4f, 13, .055f, .50f) * smooth(.02f, .10f, std::min(hoehle, lp)); d += .075f * r; m.d = d;
	m.zwei = sat(.55f * smooth(.07f, 0, braue) + .35f * smooth(.05f, 0, joch) + .35f * vnoise3(p * 3.2f, 14) - .05f); m.hell = (1 - .82f * smooth(.03f, -.04f, maul)) * (1 - .75f * smooth(.04f, -.03f, hoehle)) * (1 - .8f * smooth(.02f, -.02f, nase)) * (1 - .35f * smooth(.03f, 0, lp)); m.glut = r; return m;
}
Mal rachenKiefer(V3 w, int f) { // Ursprung im Kiefergelenk
	const float lx = kLX[f], ly = kLY[f], jx = kJX[f], tip = 1.18f * lx; const V3 p = w - V3{.32f, 0, 0}, q{p.x, std::fabs(p.y), p.z}; Mal m;
	float d = ell(q, {.36f * lx, 0, -.13f}, {.80f * lx * jx, ly * .74f, .18f}); d = smin(d, kap(q, {-.26f, .66f * ly, .14f}, {.10f, .72f * ly, -.12f}, .10f, .13f), .12f); d = smin(d, ell(q, {tip * jx * .84f, .10f * ly, -.17f}, {.16f, .20f * ly, .15f}), .12f); d = smin(d, ell(q, {-.10f, 0, -.22f}, {.42f, ly * .50f, .14f}), .12f); // Kiefer, Ast, Kinn, Kehle
	const float mulde = ell(q, {.44f * lx, 0, .08f}, {.80f * lx * jx, ly * .58f, .20f}); d = smax(d, -mulde, .05f); const float lp = lippe(q, tip * jx * .97f, ly, -.01f, .062f); d = smin(d, lp, .05f); d = smin(d, ell(q, {.42f * lx, 0, -.03f}, {.52f * lx, ly * .34f, .07f}), .03f); // Mulde, Lippe, Zunge
	d += .020f * std::sin(p.x * 22 + q.y * 5) * smooth(-.14f, -.24f, p.z); d -= .050f * rau(p, 4.5f, 21) + .028f * std::max(0.f, rau(p, 11, 22)); const float r = riss(p, 2.6f, 23, .055f, .52f) * smooth(-.02f, -.12f, p.z); d += .065f * r; m.d = d;
	m.zwei = sat(.45f * smooth(-.10f, -.28f, p.z) + .4f * vnoise3(p * 3.4f, 24) - .1f); m.hell = (1 - .80f * smooth(.03f, -.03f, mulde)) * (1 - .3f * smooth(.03f, 0, lp)); m.glut = r; return m;
}

// ------------------------------------------------------------------ Langer Schaedel mit ausgeschlagenem Loch in der Decke
Mal schaedel(V3 p) {
	const V3 q{p.x, std::fabs(p.y), p.z}; Mal m; float d = ell(q, {.12f, 0, .17f}, {1.00f, .64f, .57f}); d = smin(d, ell(q, {1.08f, 0, .00f}, {.70f, .35f, .27f}), .22f); d = smin(d, kap(q, {-.72f, 0, .46f}, {.45f, 0, .70f}, .07f, .05f), .10f); // Schale, Schnauze, Scheitelkamm
	const float braue = kap(q, {.50f, .16f, .56f}, {.92f, .58f, .38f}, .11f, .08f), joch = std::min(kap(q, {-.05f, .60f, -.12f}, {.62f, .66f, -.08f}, .07f, .085f), kap(q, {.62f, .66f, -.08f}, {1.18f, .36f, -.08f}, .085f, .06f)); d = smin(d, braue, .07f); d = smin(d, joch, .05f);
	d = smax(d, -ell(q, {.16f, .82f, .12f}, {.40f, .30f, .24f}), .12f); const float hoehle = ell(q, {.86f, .50f, .19f}, {.27f, .24f, .21f}); d = smax(d, -hoehle, .05f); const float nase = kap(q, {1.36f, .075f, .22f}, {1.74f, .065f, .06f}, .080f, .055f); d = smax(d, -nase, .03f); d = smax(d, -(p.z + .29f), .06f); // Schlaefe, Augenhoehle, Nase, Zahnleiste
	d += .020f * std::fabs(std::sin(p.x * 19.6f)) * smooth(-.08f, -.16f, p.z) * smooth(.62f, .75f, p.x); const float loch = ell(p, {-.12f, -.34f, .66f}, {.24f, .20f, .24f}) + .10f * rau(p, 6, 31); d = smax(d, -loch, .02f);
	d -= .030f * rau(p, 5, 32) + .012f * rau(p, 14, 33); const float r = std::max(riss(p, 1.9f, 34, .045f, .44f), linie(p + V3{0, 0, .4f}, 1.3f, 35, .020f)) * smooth(.02f, .08f, hoehle); d += .06f * r; m.d = d;
	m.zwei = sat(.35f * vnoise3(p * 2.6f, 36) + .4f * smooth(.10f, -.25f, p.z)); m.hell = (1 - .88f * smooth(.02f, -.05f, hoehle)) * (1 - .85f * smooth(.02f, -.03f, nase)) * (1 - .25f * r); m.glut = std::max(r * .55f, smooth(.015f, -.03f, loch)); return m;
}
Mal schaedelKiefer(V3 p) { // Ursprung im Gelenk, zwei Aeste laufen vorn zusammen
	const V3 q{p.x, std::fabs(p.y), p.z}; static const V3 a[5] = {{.02f, .54f, .12f}, {.16f, .54f, -.16f}, {.90f, .33f, -.13f}, {1.50f, .15f, -.10f}, {1.72f, 0, -.09f}}; static const float r[5] = {.075f, .115f, .095f, .095f, .100f}; Mal m; float d = zug(q, a, r, 5, .05f); d = smin(d, kap(q, {.9f, .0f, -.13f}, {1.5f, 0, -.12f}, .05f, .08f), .10f);
	d -= .028f * rau(p, 5, 41) + .012f * rau(p, 14, 42); const float s = riss(p, 2.2f, 43, .045f, .48f); d += .05f * s; m.d = d; m.zwei = .35f * vnoise3(p * 2.6f, 44); m.hell = 1 - .3f * s; m.glut = s * .5f; return m;
}

// ------------------------------------------------------------------ Irma: ein eingefallenes, bleiches Gesicht, gesprungen wie Porzellan, der Mund bis zu den Wangen aufgerissen
float irmaMund(V3 q) { return std::min(ell(q, {.66f, 0, -.52f}, {.30f, .27f, .24f}), kap(q, {.56f, .20f, -.44f}, {.40f, .50f, -.16f}, .070f, .018f)); }
Mal irma(V3 p) {
	const V3 q{p.x, std::fabs(p.y), p.z}; Mal m; float d = ell(q, {-.05f, 0, .20f}, {.72f, .60f, .78f}); d = smin(d, ell(q, {.24f, 0, -.22f}, {.44f, .42f, .66f}), .16f); d = smin(d, kap(q, {.67f, .05f, .24f}, {.46f, .48f, .42f}, .055f, .075f), .07f); d = smin(d, kap(q, {.58f, .30f, -.10f}, {.30f, .53f, .04f}, .080f, .060f), .08f); // Schaedel, Gesicht, Brauen (innen tief), Jochbein
	d = smax(d, -ell(q, {.50f, .47f, -.40f}, {.22f, .20f, .27f}), .12f); const float auge = ell(q, {.70f, .235f, .10f}, {.19f, .165f, .120f}); d = smax(d, -auge, .04f); // eingefallene Wange, Augenhoehle
	d = smin(d, kap(q, {.62f, 0, .18f}, {.76f, 0, -.13f}, .035f, .060f), .05f); d = smax(d, -kap(q, {.82f, .035f, -.20f}, {.76f, .040f, -.12f}, .026f, .018f), .02f); const float mund = irmaMund(q); d = smax(d, -mund, .03f); d = smax(d, -(p.z + .66f - .5f * smooth(.35f, -.1f, p.x)), .05f); // Nase, Mund, unten offen fuer den Kiefer
	d -= .016f * rau(p, 6, 51); const float r = std::max(riss(p, 2.3f, 52, .040f, .40f), riss(p, 4.6f, 53, .040f, .50f) * .7f) * smooth(.0f, .06f, std::min(auge, mund)); d += .045f * r; m.d = d;
	m.zwei = sat(.75f * smooth(.10f, 0, auge) + .60f * smooth(.08f, 0, mund) + .25f * vnoise3(p * 3, 54) * smooth(.3f, -.5f, p.z)); m.hell = (1 - .90f * smooth(.015f, -.05f, auge)) * (1 - .92f * smooth(.01f, -.04f, mund)) * (1 - .45f * r); m.glut = r * .45f; return m;
}
Mal irmaKiefer(V3 p) { // gleicher Ursprung wie das Gesicht
	const V3 q{p.x, std::fabs(p.y), p.z}; static const V3 a[4] = {{.06f, .46f, -.28f}, {.18f, .42f, -.60f}, {.50f, .25f, -.86f}, {.64f, 0, -.90f}}; static const float r[4] = {.065f, .085f, .085f, .100f}; Mal m; float d = zug(q, a, r, 4, .06f); d = smin(d, ell(q, {.66f, 0, -.96f}, {.10f, .13f, .10f}), .07f); d = smin(d, ell(q, {.32f, 0, -.88f}, {.34f, .30f, .060f}), .06f);
	d -= .014f * rau(p, 6, 61); const float s = riss(p, 3, 62, .040f, .42f); d += .04f * s; m.d = d; const float innen = ell(q, {.36f, 0, -.74f}, {.30f, .26f, .16f}); m.zwei = .4f * smooth(.08f, 0, innen); m.hell = (1 - .88f * smooth(.05f, -.02f, innen)) * (1 - .4f * s); m.glut = s * .4f; return m;
}
Mal kutte(V3 p) { // Kapuze, Schultertuch und zerschlissener Rock. In Halbmessern des Wesens, Mitte wie der Leib
	const V3 q{p.x, std::fabs(p.y), p.z}; Mal m; float haube = ell(q, {-.36f, 0, 1.17f}, {.60f, .50f, .66f}); haube = smin(haube, kap(q, {-.62f, 0, 1.52f}, {-1.16f, 0, 1.28f}, .28f, .035f), .22f);
	haube += .030f * std::sin(p.x * 13 + q.y * 7 + 4 * vnoise3(p * 1.5f, 71)) * smooth(.2f, -.2f, p.x); float mantel = ell(q, {-.50f, 0, .48f}, {.44f, .70f, .40f}); const float az = std::atan2(p.y, p.x + .50f), n = vnoise3({std::cos(az) * 1.7f, std::sin(az) * 1.7f, p.z * .5f + 3}, 72);
	mantel += .050f * std::sin(az * 8 + 3 * n) * smooth(.75f, .15f, p.z); mantel = std::max(mantel, .12f + .16f * vnoise3({std::cos(az) * 3.1f, std::sin(az) * 3.1f, 2}, 73) + .06f * std::fabs(std::sin(az * 7)) - p.z); // Saum des Schultertuchs
	const float u = sat((.45f - p.z) / 1.65f), rx = mix(.28f, .52f, std::pow(u, .8f)) + .05f * smooth(.25f, 0, u), ry = mix(.36f, .66f, std::pow(u, .8f)) + .05f * smooth(.25f, 0, u); const V3 e{(p.x + .50f + .28f * u * u) / rx, p.y / ry, 0}; float rock = (len(e) - 1) * std::min(rx, ry); rock += (.020f + .105f * smooth(.05f, .7f, u)) * (std::sin(az * 7 + 5 * n) + .45f * std::sin(az * 15 + 8 * n)) * .62f;
	rock = smax(rock, -(rock + .105f + 3 * smooth(-.10f, .30f, p.z)), .03f); const float saum = -1.42f + .60f * vnoise3({std::cos(az) * 2.3f, std::sin(az) * 2.3f, 9}, 74) + .22f * std::fabs(std::sin(az * 5.5f + 2 * n)); rock = std::max(rock, (saum - p.z) * .8f); rock = std::max(rock, p.z - .62f); const float loch = (vnoise3(V3{p.x, p.y, p.z * .55f} * 3.4f, 75) - .70f - .5f * smooth(-.7f, -.1f, p.z)) * .30f; rock = smax(rock, loch, .03f);
	const float d0 = smin(smin(haube, mantel, .10f), rock, .05f), innen = ell(q, {-.10f, 0, 1.10f}, {.56f, .385f, .53f}); float d = smax(d0, -innen, .04f); d -= .018f * rau(p, 7, 76); m.d = d; m.zwei = sat(.5f * vnoise3(p * 2.2f, 77) + .5f * smooth(-.5f, -1.35f, p.z)); m.hell = (1 - .90f * smooth(.03f, -.06f, innen)) * (.72f + .56f * vnoise3(V3{p.x, p.y, p.z * .25f} * 9, 78)); return m;
}

// ------------------------------------------------------------------ Rumpf eines Laeufers, Ursprung in der Huefte, in Koerperhoehen: Rippen, Brust, Buckel, Wirbel
Mal rumpf(V3 p) {
	const V3 q{p.x, std::fabs(p.y), p.z}; Mal m; float d = ell(q, {0, 0, -.01f}, {.112f, .134f, .10f}); d = smin(d, ell(q, {-.004f, 0, .14f}, {.080f, .100f, .13f}), .05f); d = smin(d, ell(q, {.018f, 0, .30f}, {.150f, .185f, .165f}), .05f); d = smin(d, ell(q, {-.085f, 0, .37f}, {.115f, .155f, .12f}), .06f); // Becken, Bauch, Brustkorb, Buckel
	d = smin(d, ell(q, {.110f, .088f, .345f}, {.070f, .098f, .062f}), .022f); d = smin(d, kap(q, {-.04f, .13f, .43f}, {.05f, 0, .52f}, .055f, .070f), .06f); d = smin(d, kap(q, {.05f, .02f, .42f}, {.09f, .0f, .55f}, .070f, .065f), .04f); d = smin(d, ell(q, {.02f, .195f, .39f}, {.075f, .070f, .075f}), .04f); d = smin(d, kap(q, {.10f, .02f, .435f}, {.05f, .19f, .45f}, .016f, .020f), .02f); // Brustmuskel, Nacken, Hals, Schulter, Schluesselbein
	{ const float zc = clampf(std::round(p.z / .048f) * .048f, 0.f, .48f), xb = -.092f - .105f * smooth(.10f, .36f, zc) + .10f * smooth(.40f, .50f, zc); d = smin(d, len(p - V3{xb, 0, zc}) - .024f, .022f); } // Wirbel
	const float seite = smooth(.03f, .09f, q.y) * smooth(.11f, .16f, p.z) * smooth(.36f, .29f, p.z), rw = std::sin((p.z + .30f * p.x + .02f * rau(p, 9, 81)) * kTau / .050f), bauch = smooth(.02f, .06f, p.x) * smooth(.23f, .18f, p.z) * smooth(.0f, .05f, p.z); d -= .0085f * rw * seite; d += .010f * bauch * (smooth(.014f, 0, q.y) + smooth(.75f, 1, std::cos(p.z * kTau / .062f)) * smooth(.08f, .05f, q.y)); // Rippen, Bauchmuskeln
	d -= .020f * rau(p, 13, 82) + .009f * rau(p, 34, 83); const float r = riss(p, 9, 84, .055f, .47f) * smooth(.02f, .12f, p.z); d += .020f * r; m.d = d; m.zwei = sat(.42f * seite * smooth(.0f, 1, rw) + .40f * vnoise3(p * 14, 85) + .3f * smooth(-.10f, -.17f, p.x) - .08f); m.hell = 1 - .30f * seite * smooth(.2f, -1, rw); m.glut = r; return m;
}
Mal glied(V3 p, bool ober) {
	const float w = std::atan2(p.z, p.y); Mal m; float d; if (ober) { d = kap(p, {0, 0, 0}, {1, 0, 0}, .165f, .125f); d = smin(d, ell(p, {.40f, .02f, .065f}, {.34f, .14f, .13f}), .06f); d = smin(d, ell(p, {.46f, -.03f, -.070f}, {.36f, .13f, .11f}), .05f); d = smin(d, ell(p, {.12f, .05f, .05f}, {.20f, .17f, .16f}), .06f); }
	else { d = kap(p, {0, 0, 0}, {1, 0, 0}, .130f, .080f); d = smin(d, ell(p, {.28f, .035f, .035f}, {.30f, .135f, .125f}), .05f); d = smin(d, ell(p, {.32f, -.055f, -.040f}, {.30f, .10f, .11f}), .04f); for (float s : {-1.f, 1.f}) d = smin(d, kap(p, {.50f, s * .045f, .085f}, {1.02f, s * .040f, .062f}, .028f, .022f), .03f); d = smin(d, ell(p, {1, 0, 0}, {.09f, .095f, .080f}), .04f); }
	d = smin(d, len(p) - .150f, .05f); d += .010f * std::sin(w * 5 + p.x * 3) * smooth(.1f, .3f, p.x) * smooth(1, .8f, p.x); d -= .045f * rau(p, 6, 91) + .020f * rau(p, 15, 92); const float r = riss(p + V3{ober ? 0.f : 5.f, 0, 0}, 3.4f, 93, .060f, .52f); d += .035f * r; m.d = d; m.zwei = sat(.55f * vnoise3(p * 5, 94) - .05f); m.hell = 1 - .15f * smooth(.6f, 1, p.x); m.glut = r * .8f; return m;
}
constexpr float kFingerY[4] = {-.150f, -.052f, .050f, .148f};
Mal hand(V3 p, bool faust) {
	Mal m; float d = ell(p, {.20f, 0, .0f}, {.27f, .20f, .085f}); d = smin(d, kap(p, {-.05f, 0, 0}, {.10f, 0, 0}, .090f, .100f), .05f); static const float r[4] = {.060f, .052f, .044f, .026f}; for (int i = 0; i < 4; ++i) { const float y = kFingerY[i], l = i == 0 || i == 3 ? .88f : 1.f; V3 a[4]; if (faust) { a[0] = {.36f, y, .03f}; a[1] = {.52f, y * 1.02f, -.05f}; a[2] = {.44f, y, -.24f}; a[3] = {.24f, y * .98f, -.20f}; } else { a[0] = {.36f, y, .02f}; a[1] = {.36f + .27f * l, y * 1.35f, .10f}; a[2] = {.36f + .48f * l, y * 1.55f, .02f}; a[3] = {.36f + .60f * l, y * 1.60f, -.12f}; }
		d = smin(d, zug(p, a, r, 4, .015f), .035f); for (int j = 0; j < 3; ++j) d = smin(d, len(p - a[j]) - r[j] * 1.22f, .02f); d = smin(d, kap(p, {.05f, y * .4f, .07f}, {.36f, y, .06f}, .016f, .022f), .02f); } // Finger mit Knoecheln, Sehnen
	{ V3 a[4] = {{.06f, .14f, -.03f}, {.28f, .32f, -.06f}, {.46f, .36f, -.10f}, {.58f, .33f, -.18f}}; if (faust) { a[1] = {.26f, .24f, -.10f}; a[2] = {.36f, .16f, -.24f}; a[3] = {.38f, .02f, -.29f}; } static const float t[4] = {.075f, .062f, .050f, .028f}; d = smin(d, zug(p, a, t, 4, .02f), .04f); }
	d -= .022f * rau(p, 11, 95); m.d = d; m.zwei = sat(.5f * vnoise3(p * 7, 96)); m.hell = .90f - .25f * smooth(.4f, .9f, p.x); return m;
}
Mal fuss(V3 p) { Mal m; float d = kap(p, {-.18f, 0, .10f}, {.42f, 0, .10f}, .105f, .120f); d = smin(d, kap(p, {-.04f, 0, .34f}, {.18f, 0, .12f}, .095f, .110f), .08f); for (int i = 0; i < 3; ++i) { const float y = (float(i) - 1) * .15f; const V3 a[3] = {{.36f, y, .10f}, {.60f, y * 1.35f, .15f}, {.82f, y * 1.55f, .045f}}; static const float r[3] = {.080f, .068f, .040f}; d = smin(d, zug(p, a, r, 3, .02f), .04f); } d = smax(d, -p.z + .005f, .03f); d -= .025f * rau(p, 9, 97); m.d = d; m.zwei = sat(.5f * vnoise3(p * 6, 98)); m.hell = .85f; return m; }

// ------------------------------------------------------------------ Leiber der uebrigen Bauarten. Was sie gemein haben: in ihnen steckt jemand
// Ein schreiendes Gesicht, das sich durch die Haut drueckt. at Mitte, aus Blickrichtung, s halbe Hoehe
void fratze(V3 p, V3 at, V3 aus, float s, float& d, Mal& m, V3 oben = {0, 0, 1}, float k = .22f) {
	aus = norm(aus); const V3 r = p - at; if (len2(r) > s * s * 3.2f) return; const V3 y = norm(cross(oben, aus), {0, 1, 0}), z = cross(aus, y); const V3 q = V3{dot(r, aus), std::fabs(dot(r, y)), dot(r, z)} * (1 / s); d = smin(d, ell(q, {-.22f, 0, .04f}, {.50f, .58f, .88f}) * s, k * s);
	d = smin(d, kap(q, {.30f, .07f, .24f}, {.10f, .46f, .40f}, .07f, .07f) * s, .10f * s); d = smin(d, kap(q, {.26f, 0, .20f}, {.36f, 0, -.10f}, .045f, .080f) * s, .07f * s); d = smin(d, kap(q, {.20f, .34f, -.08f}, {.02f, .50f, .06f}, .08f, .06f) * s, .10f * s); // Brauen, Nase, Jochbein
	const float auge = ell(q, {.28f, .24f, .12f}, {.19f, .15f, .10f}), mund = ell(q, {.26f, 0, -.46f}, {.26f, .19f + .05f * smooth(-.3f, -.6f, q.z), .27f}); d = smax(d, -auge * s, .04f * s); d = smax(d, -mund * s, .05f * s); m.hell *= (1 - .85f * smooth(.03f, -.05f, auge)) * (1 - .55f * smooth(.03f, -.05f, mund)); m.glut = std::max(m.glut, smooth(-.02f, -.10f, mund) * .9f); m.zwei = std::max(m.zwei, .5f * smooth(.9f, .3f, len(q)));
}
void kruste(V3 p, float f, float t, uint32_t s, float& d, Mal& m, float glut = .8f) { d -= t * (rau(p, f, s) + .5f * rau(p, f * 2.6f, s + 1)); const float r = riss(p, f * .55f, s + 2, .055f, .50f) * smooth(.2f, .7f, m.hell); d += t * .9f * r; m.glut = std::max(m.glut, r * glut); }
Mal kriechleib(V3 p) { // x laengs, y und z in Halbmessern. Brust, Bauch, Becken eines Menschen auf allen vieren, der Ruecken klafft
	const V3 q{p.x, std::fabs(p.y), p.z}; Mal m; float d = ell(q, {.10f, 0, .02f}, {.74f, .60f, .44f}); d = smin(d, ell(q, {-.58f, 0, .00f}, {.56f, .40f, .34f}), .16f); d = smin(d, ell(q, {-1.18f, 0, .02f}, {.50f, .50f, .38f}), .18f); d = smin(d, ell(q, {.42f, .46f, .10f}, {.32f, .25f, .27f}), .12f); d = smin(d, ell(q, {-1.22f, .38f, -.02f}, {.30f, .22f, .27f}), .10f); d = smin(d, kap(q, {.50f, 0, .10f}, {1.02f, 0, .05f}, .28f, .24f), .14f);
	d = smin(d, kap(q, {.62f, .06f, .26f}, {.30f, .52f, .34f}, .07f, .10f), .08f); const float rw = std::sin((p.x + .35f * p.z) * 21 + 1.5f * rau(p, 3, 101)), seite = smooth(.24f, .40f, q.y) * smooth(-.75f, -.45f, p.x) * smooth(.55f, .35f, p.x); d -= .030f * rw * seite;
	const float irr = .10f * rau({p.x, 0, 0}, 3.1f, 102) * 2, spalt = kap({p.x, p.y - irr, p.z}, {-1.30f, 0, .46f}, {.42f, 0, .56f}, .13f, .21f) + .05f * std::fabs(std::sin(p.x * 11)); d -= .085f * smooth(.16f, .02f, spalt) * smooth(.1f, .3f, p.z); d = smax(d, -spalt, .035f); // aufgeworfene Raender, dann der Riss
	m.zwei = sat(.5f * seite * smooth(0, 1, rw) + .5f * smooth(.14f, .02f, spalt) + .35f * vnoise3(p * 3, 103) - .1f); m.hell = (1 - .5f * smooth(.02f, -.05f, spalt)) * (1 - .3f * seite * smooth(.2f, -1, rw)); m.glut = smooth(-.03f, -.10f, spalt); kruste(p, 5, .075f, 104, d, m); m.d = d; return m;
}
Mal springleib(V3 p) { // Halbmesser 1. Ein Sack aus Haut, schwer nach unten, drei Gesichter vorn, zwei hinten
	Mal m; float d = ell(p, {-.04f, 0, .10f}, {.86f, .86f, .82f}); d = smin(d, ell(p, {.04f, 0, -.34f}, {.96f, .98f, .58f}), .20f); const float az = std::atan2(p.y, p.x), n = vnoise3({std::cos(az) * 2, std::sin(az) * 2, p.z}, 111); d += .030f * std::sin(p.z * 19 + 5 * n) * smooth(.15f, -.1f, p.z) * smooth(-.95f, -.75f, p.z); d += .028f * std::sin(az * 11 + 6 * n) * smooth(0, .4f, p.z); // Falten quer am Bauch, laengs am Buckel
	{ const float w = std::atan2(p.z, -p.x), k = clampf(std::round(w / .27f) * .27f, -.3f, 1.6f); d = smin(d, len(p - V3{-std::cos(k) * .90f, 0, std::sin(k) * .88f}) - .115f, .08f); } // Wirbel
	m.zwei = sat(.55f * n + .3f * smooth(-.2f, -.7f, p.z) - .1f); fratze(p, {.72f, 0, -.52f}, {1, 0, -.30f}, .36f, d, m); fratze(p, {.44f, .74f, -.16f}, {.55f, 1, -.05f}, .40f, d, m, {.18f, 0, 1}); fratze(p, {.40f, -.76f, -.30f}, {.5f, -1, -.2f}, .43f, d, m, {-.25f, 0, 1}); fratze(p, {-.52f, .72f, .12f}, {-.7f, 1, .2f}, .36f, d, m, {.3f, 0, 1}); fratze(p, {-.58f, -.68f, -.22f}, {-.8f, -1, -.1f}, .42f, d, m, {-.2f, 0, 1});
	kruste(p, 4.5f, .055f, 112, d, m, .55f); m.d = d; return m;
}
Mal ring(V3 p) { // x entlang des Wurms, z zum Bauch, -z zum Ruecken
	const float az = std::atan2(p.y, p.z), r = std::sqrt(p.y * p.y + p.z * p.z), n = vnoise3({std::cos(az) * 2, std::sin(az) * 2, p.x * 1.5f}, 121); Mal m; float d = ell(p, {0, 0, 0}, {.64f, .98f, 1.0f}); d = smin(d, std::sqrt((p.x - .16f) * (p.x - .16f) + (r - .92f) * (r - .92f)) - .115f - .035f * std::sin(az * 7 + 5 * n), .14f); d += .045f * std::sin(az * 13 + 6 * n) * smooth(.45f, .1f, p.x) * smooth(-.6f, -.2f, p.x); // Wulst am vorderen Rand, Falten laufen darauf zu
	const V3 q{p.x, std::fabs(p.y), p.z}; d = smin(d, kap(q, {-.38f, 0, -.80f}, {.34f, 0, -1.10f}, .15f, .06f), .10f); d = smin(d, kap(q, {-.30f, .70f, -.55f}, {.24f, .84f, -.62f}, .09f, .05f), .08f); const float schild = smooth(.55f, .80f, p.z); d += .05f * schild * (smooth(.04f, 0, std::fabs(p.x + .12f)) + smooth(.03f, 0, q.y)); // Kamm, Seitengrat, Bauchschilde
	m.zwei = sat(.7f * schild + .45f * smooth(.10f, .0f, std::fabs(p.x - .16f)) * n + .25f * n - .05f); m.hell = 1 - .45f * smooth(-.25f, -.6f, p.x); kruste(p, 4, .08f, 122, d, m, .85f); m.d = d; return m;
}
Mal stelzleib(V3 p) { // haengt waagrecht zwischen den Armen: Schultern vorn, der Brustkorb unten offen, dahinter nur noch Wirbel und Becken
	const V3 q{p.x, std::fabs(p.y), p.z}; Mal m; float d = ell(q, {-.12f, 0, .02f}, {.74f, .42f, .46f}); const float hohl = ell(q, {-.10f, 0, -.12f}, {.60f, .33f, .40f}); d = smax(d, -hohl, .04f); d = smax(d, -(p.z + .06f), .05f); // Schale des Rueckens
	{ const float e = len(V3{0, p.y / .42f, (p.z - .02f) / .46f}) - 1, bogen = std::sqrt(std::max(.05f, 1 - (p.x + .12f) * (p.x + .12f) / .56f)), t = (p.x - .25f * p.z) / .185f, u = (t - std::round(t)) * .185f, w = (e + 1 - bogen) * .43f; if (p.x > -.74f && p.x < .50f) d = smin(d, std::max(std::sqrt(u * u + w * w) - .042f, -(p.z + .40f) + .10f * std::sin(std::round(t) * 2.7f)), .04f); } // Rippen, unten abgebrochen
	{ const float k = clampf(std::round(p.x / .17f) * .17f, -1.35f, .45f); d = smin(d, len(p - V3{k, 0, .46f + .05f * std::sin(k * 2.2f) - .10f * smooth(-.7f, -1.3f, k)}) - .085f, .07f); d = smin(d, kap(p, {k, 0, .50f}, {k - .10f, 0, .66f}, .035f, .012f), .03f); } // Wirbel mit Dornfortsaetzen
	d = smin(d, kap(q, {-.70f, 0, .30f}, {-1.10f, 0, .26f}, .13f, .13f), .10f); d = smin(d, ell(q, {-1.12f, .14f, .16f}, {.24f, .24f, .28f}), .08f); d = smin(d, ell(q, {.34f, .32f, .10f}, {.22f, .18f, .20f}), .10f); d = smin(d, kap(q, {.40f, 0, .22f}, {.72f, 0, .16f}, .19f, .15f), .10f); m.zwei = sat(.8f * smooth(.10f, -.25f, p.z) + .35f * vnoise3(p * 4, 131) - .1f); m.hell = 1 - .6f * smooth(.03f, -.02f, hohl); m.glut = smooth(-.10f, -.22f, hohl) * .5f;
	kruste(p, 6, .040f, 132, d, m, .7f); m.d = d; return m;
}
Mal wurzelrock(V3 p) { // z nach oben, 0 ist die Taille: gedrehter Stamm wie ein Rock, in den Astloechern steckt, womit sie duengt
	const float az = std::atan2(p.y, p.x), u = sat(-p.z / .55f), n = vnoise3({std::cos(az) * 2, std::sin(az) * 2, p.z * 3}, 141), r = std::sqrt(p.x * p.x + p.y * p.y); Mal m; const float strang = std::sin(az * 5 + p.z * 15 + 3 * n), r0 = .105f + .125f * std::pow(u, 1.4f) + .035f * smooth(.02f, .12f, p.z) + (.016f + .016f * u) * strang + .009f * std::sin(az * 13 + p.z * 31 + 7 * n); float d = (r - r0) * .75f; d = smax(d, p.z - .14f - .04f * std::sin(az * 7), .03f); d = smax(d, -p.z - .50f - .07f * std::sin(az * 5 + 1) , .03f);
	m.zwei = sat(.5f + .5f * strang); m.hell = .65f + .35f * smooth(-1, .2f, strang); fratze(p, {.135f, .055f, -.20f}, {1, .35f, .05f}, .105f, d, m, {.1f, .3f, 1}); fratze(p, {-.02f, -.165f, -.27f}, {.15f, -1, .05f}, .115f, d, m, {-.3f, 0, 1}); fratze(p, {-.13f, .10f, -.14f}, {-1, .7f, .1f}, .095f, d, m); { V3 w = p * 8; kruste(w, 3, .09f, 142, d, m, .5f); } m.d = d; return m;
}
Mal zeckleib(V3 p) { // Halbmesser 1: praller Buckel, von Ranken geschnuert, dazwischen woelbt sich, wer nicht gezahlt hat
	const float az = std::atan2(p.y, p.x), n = vnoise3(p * 1.7f, 151); Mal m; float d = ell(p, {0, 0, 0}, {1, 1, 1}); d = smin(d, ell(p, {-.38f, 0, .22f}, {.72f, .72f, .88f}), .2f); d = smax(d, -(p.z + .50f), .14f);
	const float s1 = std::fabs(std::sin(az * 2.5f + p.z * 1.6f + 1.2f * n)), s2 = std::fabs(std::sin(p.z * 4.2f + p.x * 1.5f + 1.4f * n)), schnur = std::min(s1 * .40f, s2 * .24f); d += .11f * smooth(.13f, .02f, schnur); d = smin(d, std::max(schnur - .040f, std::fabs(d - .035f) - .050f), .03f); // eingeschnittene Schnuere
	m.zwei = sat(.8f * smooth(.07f, .02f, schnur) + .4f * n - .1f); m.hell = 1 - .45f * smooth(.05f, .10f, schnur) * smooth(.17f, .10f, schnur); fratze(p, {.52f, .56f, .30f}, {.8f, 1, .45f}, .34f, d, m, {0, .2f, 1}); fratze(p, {.50f, -.60f, .14f}, {.7f, -1, .2f}, .36f, d, m, {.2f, 0, 1}); fratze(p, {-.42f, .74f, .34f}, {-.4f, 1, .4f}, .36f, d, m, {-.3f, 0, 1}); fratze(p, {-.50f, -.70f, .40f}, {-.5f, -1, .5f}, .34f, d, m); fratze(p, {.56f, .02f, .72f}, {.9f, 0, 1}, .33f, d, m, {-.6f, .2f, 1});
	kruste(p, 4.5f, .060f, 152, d, m, .55f); m.d = d; return m;
}
float stielMund(V3 p) { return ell(p, {.72f, 0, .66f}, {.46f, .30f + .10f * std::sin((p.z - .22f) * 3.2f), .42f}); }
Mal stiel(V3 p) { // z 0 bis 1.5: ein Stamm aus zusammengewachsenen Leibern, vorn ein Mund vom Fuss bis unter den Ring
	const float az = std::atan2(p.y, p.x), r = std::sqrt(p.x * p.x + p.y * p.y), n = vnoise3({std::cos(az) * 1.8f, std::sin(az) * 1.8f, p.z}, 161); Mal m; const float r0 = .60f + .26f * std::exp(-(p.z - .34f) * (p.z - .34f) * 9) - .20f * smooth(.55f, 1.3f, p.z) + .10f * smooth(.10f, -.02f, p.z) + .040f * std::sin(az * 9 + 5 * n + p.z * 1.5f) + .018f * std::sin(az * 21 + 9 * n); float d = (r - r0) * .82f; d = smax(d, p.z - 1.52f, .04f); d = smax(d, -p.z - .02f, .04f);
	{ const float rr = r - (.66f + .05f * std::sin(az * 6 + 3 * n)), zz = p.z - 1.10f + .45f * std::max(0.f, r - .45f) + .05f * std::sin(az * 9); d = smin(d, smax(std::fabs(zz) - .050f, rr, .05f), .08f); } // zerfranster Ring
	fratze(p, {-.10f, .62f, .62f}, {-.1f, 1, .1f}, .28f, d, m, {.3f, 0, 1}); fratze(p, {-.06f, -.64f, .52f}, {-.05f, -1, .1f}, .30f, d, m, {-.25f, 0, 1}); fratze(p, {-.62f, .06f, .70f}, {-1, .1f, .1f}, .28f, d, m); const float mund = stielMund(p); d = smin(d, std::max(std::fabs(mund - .045f) - .055f, std::fabs((r - r0)) - .10f), .09f); d = smax(d, -mund, .05f); // Lippen, dann der Schlund
	m.zwei = sat(std::max(m.zwei, .75f * smooth(.11f, .04f, mund)) + .3f * n - .05f); m.hell *= 1 - .70f * smooth(.02f, -.08f, mund); m.glut = std::max(m.glut, smooth(-.16f, -.26f, mund)); kruste(p, 5, .050f, 162, d, m, .5f); m.d = d; return m;
}
Mal hutform(V3 p) { // Halbmesser rund 1.2: schwere Kappe, zerfressen, der Rand tropft, darunter Lamellen
	const float az = std::atan2(p.y, p.x), r = std::sqrt(p.x * p.x + p.y * p.y), n = vnoise3({std::cos(az) * 2.2f, std::sin(az) * 2.2f, 1}, 171); Mal m; float d = ell(p, {-.04f, 0, -.02f}, {1.20f, 1.20f, .84f}); d = smin(d, ell(p, {-.20f, .10f, .52f}, {.52f, .50f, .44f}), .25f); const float rand = -.06f - .34f * std::pow(std::fabs(std::sin(az * 5.5f + 3 * n)), 5.f) - .10f * n; d = smax(d, rand - p.z, .05f); const float innen = ell(p, {0, 0, -.22f}, {1.06f, 1.06f, .52f}); d = smax(d, -innen, .05f);
	d += .040f * std::sin(az * 22 + 2 * n) * smooth(.10f, .02f, innen); static const V3 L_[5] = {{.62f, .52f, .52f}, {.30f, -.72f, .50f}, {-.70f, -.40f, .54f}, {-.62f, .62f, .40f}, {.98f, -.14f, .26f}}; static const float R_[5] = {.20f, .24f, .18f, .22f, .15f}; float loch = 1e3f; for (int i = 0; i < 5; ++i) { loch = std::min(loch, len(p - L_[i]) - R_[i] - .05f * rau(p, 6, 172)); } d -= .05f * smooth(.12f, .02f, loch); d = smax(d, -loch, .03f); // Loecher mit Wulst
	d -= .05f * smooth(.55f, .75f, vnoise3(p * 4.2f, 173)) * smooth(.1f, .3f, p.z); m.zwei = sat(.6f * smooth(.55f, .75f, vnoise3(p * 4.2f, 173)) + .5f * smooth(.95f, 1.2f, r) + .6f * smooth(.10f, .0f, innen)); m.hell = (1 - .5f * smooth(.03f, -.05f, loch)) * (1 - .35f * smooth(.08f, -.02f, innen)); m.glut = smooth(-.07f, -.13f, loch); kruste(p, 4, .050f, 174, d, m, .6f); m.d = d; return m;
}
Mal schlundform(V3 p) { // +X offen: Fleisch in Falten, wulstige Lippe, innen drei Wuelste hintereinander
	const float az = std::atan2(p.y, p.z), r = std::sqrt(p.y * p.y + p.z * p.z), n = vnoise3({std::cos(az) * 2, std::sin(az) * 2, p.x}, 181), x = p.x; Mal m; const float falt = .050f * std::sin(az * 8 + 4 * n) + .022f * std::sin(az * 19 + 7 * n), aussen = mix(.56f, .78f, smooth(-1.0f, -.35f, x)) + .56f * smooth(-.35f, .62f, x) + falt, innen = .20f + .92f * smooth(-.55f, .60f, x) + .06f * std::sin(x * 13) + falt * .6f;
	float d = (r - aussen) * .74f; const float hohl = std::max((r - innen) * .72f, -(x + .62f)); d = smax(d, -hohl, .05f); d = smax(d, x - .50f - .05f * std::sin(az * 5), .05f); d = smax(d, -x - 1.0f, .05f); { const float rr = r - 1.21f - falt, xx = x - .52f - .05f * std::sin(az * 5); d = smin(d, std::sqrt(rr * rr + xx * xx) - .115f - .03f * std::sin(az * 14 + 3 * n), .06f); } // Lippe
	m.zwei = sat(.6f * smooth(.25f, .5f, x) + .35f * n + .5f * smooth(.06f, -.02f, hohl) - .1f); m.hell = 1 - .5f * smooth(.45f, -.3f, x) * smooth(.06f, -.02f, hohl); m.glut = smooth(-.12f, -.40f, x) * smooth(.04f, -.02f, hohl); kruste(p, 4, .065f, 182, d, m, .8f); m.d = d; return m;
}
Mal rose(V3 p) { // +X offen: drei Kraenze aus Haut statt Blaettern, am Rand eingerissen und eingerollt. In der Mitte bleibt Platz fuer ihr Gesicht
	const float az = std::atan2(p.y, p.z), r = std::sqrt(p.y * p.y + p.z * p.z); Mal m; float d = ell(p, {-.38f, 0, 0}, {.42f, .46f, .46f}); m.zwei = .8f; static const float R_[3] = {1.30f, 1.02f, .76f}, S_[3] = {.36f, .62f, 1.05f}, X_[3] = {-.34f, -.28f, -.20f}; static const int N_[3] = {7, 6, 5};
	for (int k = 0; k < 3; ++k) { const float t = (az / kTau + .37f * float(k)) * float(N_[k]), u = t - std::floor(t) - .5f, nn = vnoise3({std::floor(t) + .5f, float(k) * 3, r * 2.2f}, 191), weit = R_[k] * (.74f + .26f * std::sqrt(std::max(0.f, 1 - 3.6f * u * u))) * (.90f + .22f * hash2(int(std::floor(t)) + 40, k)) - .06f * std::fabs(std::sin(az * 17 + 5 * nn)); const float f = X_[k] + S_[k] * r * r * .62f + .10f * (1 - 4 * u * u) * r + .05f * std::sin(az * 11 + 3 * nn) * smooth(.4f, 1, r) - .55f * std::pow(std::max(0.f, r / weit - .72f), 1.6f); const float b = std::max((std::fabs(p.x - f) - .034f) * .70f, (r - weit) * .8f); if (b < d) m.zwei = sat(.15f + 1.2f * smooth(.70f, 1.f, r / weit)); d = smin(d, b, .025f); } // Rand welk
	d -= .020f * rau(p, 6, 192); const float ader = linie({p.x * .5f, p.y, p.z}, 3.2f, 193, .035f); d -= .012f * ader; m.hell = (.62f + .38f * smooth(.2f, .8f, r)) * (1 - .25f * ader); m.glut = 0; m.d = d; return m;
}
Mal zangenkopf(V3 p) { // ein Schaedel ohne Gesicht: Helm mit Naht, je drei Augenloecher, darunter der senkrechte Schlitz
	const V3 q{p.x, std::fabs(p.y), p.z}; Mal m; float d = ell(q, {-.08f, 0, .04f}, {.80f, .62f, .46f}); d = smin(d, ell(q, {.42f, 0, -.06f}, {.36f, .40f, .30f}), .14f); d = smin(d, kap(q, {.72f, .06f, .26f}, {-.10f, .62f, .22f}, .075f, .10f), .07f); d = smin(d, ell(q, {.34f, .36f, -.14f}, {.24f, .20f, .22f}), .08f); d = smin(d, kap(q, {.66f, 0, .30f}, {-.82f, 0, .50f}, .05f, .09f), .06f); d = smin(d, kap(q, {-.35f, .46f, .24f}, {-.95f, .60f, .42f}, .12f, .02f), .10f); // Schnauze, Brauen, Zangengelenk, Kamm, Nackenhorn
	float auge = 1e3f; for (int i = 0; i < 3; ++i) auge = std::min(auge, len(q - V3{.66f - .17f * float(i), .22f + .15f * float(i), .15f + .02f * float(i)}) - (.115f - .018f * float(i))); d = smax(d, -auge, .03f); const float schlitz = ell(q, {.78f, 0, -.16f}, {.30f, .070f, .25f}); d = smin(d, std::max(std::fabs(schlitz - .03f) - .035f, std::fabs(d) - .05f), .04f); d = smax(d, -schlitz, .03f); d += .020f * std::sin(q.x * 24 + q.y * 10) * smooth(.12f, .3f, p.z);
	m.zwei = sat(.55f * vnoise3(p * 3, 201) + .5f * smooth(.10f, .0f, schlitz)); m.hell = (1 - .85f * smooth(.02f, -.04f, auge)) * (1 - .6f * smooth(.02f, -.04f, schlitz)); m.glut = smooth(-.03f, -.06f, schlitz); kruste(p, 5, .055f, 202, d, m, .7f); m.d = d; return m;
}
Mal beisser(V3 p) { // eine Zange, Ursprung im Gelenk, Spitze nach vorn und innen (-y)
	static const V3 a[5] = {{0, 0, 0}, {.42f, .24f, .03f}, {.86f, .20f, .02f}, {1.18f, -.06f, -.04f}, {1.34f, -.38f, -.10f}}; static const float r[5] = {.21f, .185f, .140f, .085f, .018f}; Mal m; float d = zug(p, a, r, 5, .05f); d = smin(d, ell(p, {.02f, 0, 0}, {.25f, .24f, .22f}), .08f); d = smin(d, kap(p, {.30f, .34f, .06f}, {.95f, .32f, .04f}, .05f, .02f), .05f); // Aussengrat
	static const V3 z[4] = {{.40f, .10f, .01f}, {.62f, .08f, .01f}, {.84f, .04f, 0}, {1.02f, -.06f, -.02f}}; for (int i = 0; i < 4; ++i) d = smin(d, kap(p, z[i], z[i] + V3{.05f, -.20f + .03f * float(i), -.02f}, .065f, .012f), .03f); d += .012f * std::sin(p.x * 26 + p.y * 9) * smooth(.9f, .4f, p.x); d -= .030f * rau(p, 6, 205); const float s = riss(p, 3, 206, .045f, .52f); d += .03f * s; m.d = d; m.zwei = sat(.3f + .6f * p.x + .3f * vnoise3(p * 5, 207)); m.hell = 1 - .3f * s; m.glut = 0; return m;
}
Mal maske(V3 p) { // eine Platte vor dem Gesicht: zu breites, zugenaehtes Laecheln, ein Stueck ist herausgeschlagen
	const V3 q{p.x, std::fabs(p.y), p.z}; Mal m; const float voll = ell(q, {-.30f, 0, 0}, {.62f, .72f, 1.02f}); float d = std::max(voll, -(voll + .11f)); d = smax(d, -(p.x + .16f), .03f); d = smin(d, kap(q, {.32f, .05f, .30f}, {.10f, .52f, .50f}, .05f, .07f), .07f); d = smin(d, kap(q, {.30f, 0, .22f}, {.44f, 0, -.12f}, .035f, .065f), .06f); d = smin(d, ell(q, {.10f, .42f, -.10f}, {.20f, .20f, .17f}), .10f); d = smin(d, ell(q, {.16f, 0, -.80f}, {.16f, .20f, .16f}), .08f); // Brauen, Nase, Wangen, Kinn
	const float auge = smax(ell(q, {.28f, .30f, .20f}, {.40f, .22f, .13f}), (p.z - .20f) - .42f * (q.y - .30f) - .03f, .02f), mund = std::max(std::fabs(p.z + .42f - .62f * q.y * q.y) - .050f - .05f * smooth(.3f, 0, q.y), q.y - .56f); d = smax(d, -auge, .02f); d = smax(d, -mund, .02f); const float loch = ell(p, {.10f, .50f, .72f}, {.50f, .34f, .30f}) + .16f * rau(p, 4, 211); d = smax(d, -loch, .01f); // Augen, Mund, Bruch
	const float s = std::max(riss(p, 2.2f, 212, .035f, .38f), linie(p + V3{0, .2f, .1f}, 1.1f, 213, .016f)); d += .035f * s; d -= .014f * rau(p, 7, 214); m.d = d; m.zwei = sat(.25f * vnoise3(p * 3, 215) + .7f * smooth(.10f, .01f, std::min(auge, std::min(mund, loch)))); m.hell = 1 - .6f * s; m.glut = 0; return m;
}
Mal uhr(V3 p) { // +X vorn: verbeultes Gehaeuse, im Blatt ein Gesicht aus Email. Die Zeiger wachsen ihm aus der Nase
	const float az = std::atan2(p.y, p.z), r = std::sqrt(p.y * p.y + p.z * p.z); Mal m; float d = ell(p, {-.42f, 0, 0}, {.52f, .80f, .80f}); d = smin(d, smax(std::fabs(p.x + .02f) - .10f, r - .92f, .03f), .05f); { const float beule = .05f * std::sin(az * 3 + 1) + .03f * std::sin(az * 7), rr = r - .97f - beule * .5f, xx = p.x - .04f - beule; d = smin(d, std::sqrt(rr * rr + xx * xx) - .105f, .04f); const float t = az / kTau * 24; d = smin(d, std::sqrt(rr * rr + (p.x + .12f) * (p.x + .12f) + (t - std::round(t)) * (t - std::round(t)) * .068f) - .055f, .02f); } // Reif mit Nieten
	const V3 q{p.x, std::fabs(p.y), p.z}; d = smin(d, kap(q, {.16f, .10f, .20f}, {.10f, .50f, .40f}, .05f, .06f), .06f); d = smin(d, ell(q, {.08f, .40f, -.12f}, {.10f, .18f, .16f}), .08f); d = smin(d, len(p - V3{.10f, 0, 0}) - .12f, .05f); const float auge = ell(q, {.10f, .32f, .18f}, {.20f, .19f, .12f}), mund = ell(q, {.10f, 0, -.42f}, {.20f, .40f - .1f * smooth(-.40f, -.55f, p.z), .15f}); d = smax(d, -auge, .02f); d = smax(d, -mund, .02f); // Brauen, Wangen, Nabe, Augen, Mund
	const float bruch = ell(p, {.05f, .74f, .62f}, {.30f, .30f, .26f}) + .12f * rau(p, 5, 221); d = smax(d, -bruch, .015f); const float s = riss(p, 2.6f, 222, .035f, .38f) * smooth(.95f, .85f, r); d += .03f * s; d -= .014f * rau(p, 8, 223); const float blatt = smooth(.88f, .82f, r) * smooth(-.02f, .04f, p.x); m.d = d; m.zwei = blatt; m.hell = (1 - .7f * smooth(.02f, -.03f, std::min(auge, std::min(mund, bruch)))) * (1 - .6f * s); m.glut = std::max(smooth(-.05f, -.10f, mund), smooth(-.05f, -.10f, bruch)); return m;
}

struct Bauplan { V3 lo, hi; float zelle; Mal (*f)(V3); };
const Bauplan& plan(Teil t) {
	static const Bauplan P[size_t(Teil::Count)] = {
		{{-1.15f, -.85f, -.50f}, {1.80f, .85f, 1.10f}, .050f, [](V3 p) { return rachen(p, 0); }}, {{-1.15f, -1.30f, -.50f}, {1.25f, 1.30f, 1.05f}, .056f, [](V3 p) { return rachen(p, 1); }}, {{-1.15f, -1.05f, -.50f}, {1.35f, 1.05f, 1.10f}, .052f, [](V3 p) { return rachen(p, 2); }},
		{{-.35f, -.75f, -.50f}, {2.00f, .75f, .40f}, .052f, [](V3 p) { return rachenKiefer(p, 0); }}, {{-.35f, -1.15f, -.50f}, {1.55f, 1.15f, .40f}, .056f, [](V3 p) { return rachenKiefer(p, 1); }}, {{-.35f, -.95f, -.50f}, {1.75f, .95f, .40f}, .052f, [](V3 p) { return rachenKiefer(p, 2); }},
		{{-1.05f, -.90f, -.45f}, {1.95f, .90f, .95f}, .048f, schaedel}, {{-.15f, -.75f, -.35f}, {1.95f, .75f, .30f}, .050f, schaedelKiefer}, {{-.90f, -.75f, -.90f}, {.95f, .75f, 1.10f}, .038f, irma}, {{-.10f, -.65f, -1.15f}, {.90f, .65f, -.15f}, .038f, irmaKiefer},
		{{-1.35f, -.95f, -1.50f}, {.35f, .95f, 1.95f}, .070f, kutte}, {{-.26f, -.30f, -.15f}, {.24f, .30f, .66f}, .0155f, rumpf}, {{-.25f, -.32f, -.32f}, {1.20f, .32f, .32f}, .045f, [](V3 p) { return glied(p, true); }}, {{-.25f, -.32f, -.32f}, {1.20f, .32f, .32f}, .042f, [](V3 p) { return glied(p, false); }},
		{{-.20f, -.40f, -.35f}, {1.10f, .52f, .28f}, .034f, [](V3 p) { return hand(p, false); }}, {{-.20f, -.35f, -.42f}, {.70f, .48f, .24f}, .034f, [](V3 p) { return hand(p, true); }}, {{-.36f, -.36f, -.06f}, {1.00f, .36f, .54f}, .048f, fuss},
		{{-1.95f, -.85f, -.60f}, {1.40f, .85f, .85f}, .062f, kriechleib}, {{-1.25f, -1.25f, -1.10f}, {1.30f, 1.25f, 1.15f}, .060f, springleib}, {{-.80f, -1.25f, -1.35f}, {.80f, 1.25f, 1.25f}, .105f, ring}, {{-1.60f, -.65f, -.60f}, {1.00f, .65f, .85f}, .045f, stelzleib}, {{-.40f, -.40f, -.65f}, {.40f, .40f, .25f}, .0165f, wurzelrock}, {{-1.40f, -1.30f, -.75f}, {1.30f, 1.30f, 1.35f}, .066f, zeckleib}, {{-1.10f, -1.10f, -.15f}, {1.20f, 1.10f, 1.65f}, .054f, stiel}, {{-1.45f, -1.45f, -.70f}, {1.45f, 1.45f, 1.15f}, .070f, hutform},
		{{-1.15f, -1.55f, -1.55f}, {.80f, 1.55f, 1.55f}, .080f, schlundform}, {{-.95f, -1.55f, -1.55f}, {1.15f, 1.55f, 1.55f}, .058f, rose}, {{-1.10f, -.85f, -.60f}, {1.00f, .85f, .75f}, .046f, zangenkopf}, {{-.35f, -.55f, -.35f}, {1.45f, .55f, .35f}, .042f, beisser}, {{-.30f, -.85f, -1.15f}, {.60f, .85f, 1.15f}, .040f, maske}, {{-1.05f, -1.20f, -1.20f}, {.35f, 1.20f, 1.20f}, .048f, uhr}};
	return P[size_t(t)];
}
std::unique_ptr<TeilNetz> lager[size_t(Teil::Count)];
struct Werk { Teil t; std::unique_ptr<Geo> g; Haeppchen h; }; std::unique_ptr<Werk> werk; // was gerade entsteht
constexpr size_t kStueck = 10; // Bloecke je Haeppchen
std::unique_ptr<Werk> beginne(Teil t, size_t stueck) {
	const Bauplan* P = &plan(t); auto G = std::make_unique<Geo>(); Geo& g = *G; const float w = P->zelle * 2.2f; auto dichte = [P](V3 p) { return P->f(p).d; };
	auto malen = [P, dichte, w](V3 p, V3 n) { const Mal m = P->f(p); float zu = 0; for (int i = 1; i <= 3; ++i) { const float h = w * float(i); zu += std::max(0.f, h - dichte(p + n * h)) / h; } const float kante = sat(-dichte(p + n * -w) / w); /* duenne Grate fangen Licht */ return Col{m.zwei, m.hell * (1 - .62f * sat(zu / 2.2f)) * mix(1.22f, .95f, kante), m.glut, 1}; };
	return std::unique_ptr<Werk>(new Werk{t, std::move(G), netsStueck(g, Mat::Stone, NetSpec{P->lo, P->hi, P->zelle, 2.6f}, dichte, malen, stueck)});
}
void lege(const Werk& W) { // Gruende der Risse von der Haut trennen
	auto T = std::make_unique<TeilNetz>(); const Mesh& M = (*W.g)[Mat::Stone]; std::vector<int64_t> wo[2]; wo[0].assign(M.v.size(), -1); wo[1] = wo[0]; for (size_t i = 0; i + 2 < M.i.size(); i += 3) { const uint32_t* e = &M.i[i]; const float gl = (M.v[e[0]].c.b + M.v[e[1]].c.b + M.v[e[2]].c.b) / 3; const int z = gl > .45f; Mesh& Z = z ? T->glut : T->haut; for (int k = 0; k < 3; ++k) { int64_t& o = wo[z][e[k]]; if (o < 0) o = int64_t(Z.add(M.v[e[k]])); Z.i.push_back(uint32_t(o)); } }
	lager[size_t(W.t)] = std::move(T);
}
uint64_t braucht(const NightLook& L) {
	if (!L.zier) return 0; uint64_t m = 0; auto an = [&](Teil t) { m |= uint64_t(1) << uint32_t(t); }; switch (L.kopf) { case NKopf::Keil: an(Teil::Keil); an(Teil::KeilKiefer); break; case NKopf::Breitmaul: an(Teil::Maul); an(Teil::MaulKiefer); break; case NKopf::Rachen: an(Teil::Ramme); an(Teil::RammeKiefer); break; case NKopf::Schaedel: an(Teil::Schaedel); an(Teil::SchaedelKiefer); break;
		case NKopf::Zange: an(Teil::Zangenkopf); an(Teil::Beisser); break; case NKopf::Maske: an(Teil::Maske); break; case NKopf::Zifferblatt: an(Teil::Uhr); break; case NKopf::Schlund: an(Teil::Schlund); break; case NKopf::Scherbe: an(Teil::Irma); break; case NKopf::Bluete: an(Teil::Rose); an(Teil::Irma); an(Teil::IrmaKiefer); break; case NKopf::Hut: an(Teil::Hut); an(Teil::Irma); an(Teil::IrmaKiefer); break; default: break; }
	switch (L.plan) { case Plan::Kriecher: an(Teil::Kriechleib); break; case Plan::Springer: an(L.zug == NZug::Garbe ? Teil::Rumpf : Teil::Springleib); an(Teil::Fuss); break; case Plan::Wurm: an(Teil::Ring); break; case Plan::Stelzer: an(Teil::Stelzleib); an(Teil::Irma); break; case Plan::Strauch: an(Teil::Wurzelrock); an(Teil::Rumpf); break; case Plan::Zecke: an(Teil::Zeckleib); break; case Plan::Pilz: an(Teil::Stiel); break; default: break; }
	if (L.zug == NZug::Angel) { an(Teil::Irma); an(Teil::IrmaKiefer); an(Teil::Kutte); an(Teil::Faust); an(Teil::Schaedel); } if (L.plan == Plan::Laeufer) { an(Teil::Rumpf); an(Teil::Fuss); } an(Teil::Ober); an(Teil::Unter); an(Teil::Hand); return m;
}
} // namespace

const TeilNetz& nightTeil(Teil t) { if (!lager[size_t(t)]) { std::unique_ptr<Werk> W = werk && werk->t == t ? std::move(werk) : beginne(t, ~size_t(0)); while (W->h.weiter()) {} lege(*W); } return *lager[size_t(t)]; }
bool nightVorbau(const NightLook& L) {
	const uint64_t m = braucht(L); size_t i = 0; while (i < size_t(Teil::Count) && (!(m >> i & 1u) || lager[i])) ++i; if (i == size_t(Teil::Count)) return false;
	if (!werk) werk = beginne(Teil(i), kStueck); if (!werk->h.weiter()) { const std::unique_ptr<Werk> W = std::move(werk); lege(*W); } return true;
}
} // namespace aether
