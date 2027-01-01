// Rasen: der dichte Grasteppich im Land um das Tal. Je Gebiet eine Sorte mit vier Gestalten (kurz, hoch, bluehend, Aehren), gesetzt in Kacheln von 40 m um den Betrachter.
// Steht auf den Dreiecken des feinsten Netzes, laesst Wege, Wasser, Fels und alles Gebaute frei. Reine Funktion der Kachel.
#include "Aether/Turm.h"
#include "Aether/Riss.h"
#include "Aether/Region.h"
#include "Grow.h"
#include "Aether/Hamlet.h"
#include "Aether/Grund.h"
#include "Aether/Outland.h"
#include "../Land/Land.h"

namespace aether {
namespace flora {
struct Turf { float per; float h[4]; int blades[4]; uint32_t lo, hi, ear, bloom; float wide, lean, hide /* Anteil kahler Flecken */, high /* Anteil hohes Gras */, extra /* Blueten und Aehren */; };
static const Turf kTurf[kLands] = { // je m2; Hoehen kurz, hoch, bluehend, Aehren
	{},
	{4.6f, {.26f, .46f, .27f, .58f}, {14, 12, 10, 8}, 0x36492a, 0x8a9c55, 0x9a8a58, 0xdfe6ee, 1.f, .9f, .16f, .30f, .13f},   // Nebel: weiches Waldgras, blasser Sauerklee
	{2.7f, {.36f, .62f, .30f, .80f}, {10, 11, 8, 7}, 0x7f8250, 0xd6cb8e, 0xe6d6a0, 0xb79ad0, .8f, 1.1f, .42f, .55f, .16f},   // Kueste: Strandhafer, Strandflieder
	{6.2f, {.46f, .84f, .44f, 1.05f}, {13, 12, 10, 9}, 0x7d7a38, 0xd9bf66, 0xf0d890, 0xe6a23c, .95f, 1.35f, .05f, .62f, .30f}, // Grasmeer: kniehoch, golden, Aehren
	{1.9f, {.22f, .36f, .24f, .46f}, {13, 11, 9, 8}, 0x232c1c, 0x4f5a32, 0x65503a, 0xcf6f86, 1.f, .8f, .24f, .28f, .17f},    // Dorn: dunkel, Heckenroeschen
	{2.9f, {.18f, .30f, .20f, .38f}, {13, 11, 10, 8}, 0x2c453f, 0x64877a, 0x8fa69a, 0x9fb8f0, .85f, .6f, .34f, .20f, .22f},  // Glas: kurze Alpmatte, Enzianblau
	{1.3f, {.20f, .34f, .20f, .42f}, {9, 8, 7, 6}, 0x8a9c98, 0xe2ecec, 0xf0f4f6, 0xdfe8f4, .9f, .5f, .55f, .30f, .20f},      // Frost: bereifte Halme aus dem Schnee
	{2.3f, {.20f, .36f, .20f, .44f}, {8, 8, 6, 6}, 0x382b25, 0x7c5c40, 0x9a6c44, 0xa85a34, .9f, .9f, .40f, .35f, .22f},     // Asche: versengtes Rispengras, dicht genug, dass der Hang nicht kahl liegt
	{1.5f, {.24f, .42f, .22f, .52f}, {8, 8, 7, 6}, 0x6a5630, 0xb09a62, 0xc0ac78, 0xc8b890, .8f, 1.f, .50f, .40f, .22f},       // Uhr: duerre Bueschel im Sand
};
static void halm(Mesh& M, Rng& r, const Turf& T, float h, float spread, Col lo, Col hi, bool ear) { // Halm in vier Reihen, dieselbe Ordnung wie das Gras im Tal: daran erkennt ihn der Zeichner
	const float a = r.range(0, kTau), d = spread * std::sqrt(r.f()), H = h * r.range(.6f, 1.15f), lean = r.range(.1f, .5f) * H * T.lean, w = r.range(.012f, .021f) * T.wide, a2 = a + r.range(-1.2f, 1.2f); const V3 b{std::cos(a) * d, std::sin(a) * d, -.03f}, l{std::cos(a2), std::sin(a2), 0}, s{-std::sin(a2), std::cos(a2), 0}; const uint32_t base = uint32_t(M.v.size());
	for (int j = 0; j <= 3; ++j) { const float t = float(j) / 3; const V3 c = b + l * (lean * t * t) + V3{0, 0, H * t * (1 - .15f * t)}; Col q = mix(lo, hi, ear ? t * t : t); q.a = t; const float ww = w * (ear ? (j == 0 ? .5f : j == 1 ? .42f : j == 2 ? 1.5f : .15f) : 1 - t * t * .92f); const V3 n = norm(V3{l.x * -.3f, l.y * -.3f, 1.f}); M.add({c - s * ww, n, 0, t, q}); M.add({c + s * ww, n, 1, t, q}); }
	for (uint32_t j = 0; j < 3; ++j) M.quad(base + j * 2, base + j * 2 + 1, base + j * 2 + 3, base + j * 2 + 2);
}
static void bloom(Mesh& M, Rng& r, float h, Col stem, Col petal, float R) {
	const float a = r.range(0, kTau), d = r.range(.03f, .26f), H = h * r.range(.9f, 1.35f), dx = r.range(-.05f, .05f), dy = r.range(-.05f, .05f); const V3 b{std::cos(a) * d, std::sin(a) * d, 0}, t = b + V3{dx, dy, H}; Col q = stem * .7f; q.a = 0; const uint32_t s = M.add({b - V3{.004f, 0, 0}, {0, 0, 1}, 0, 0, q}); M.add({b + V3{.004f, 0, 0}, {0, 0, 1}, 1, 0, q}); q = stem; q.a = 1; M.add({t, {0, 0, 1}, 0, 1, q}); M.tri(s, s + 1, s + 2);
	Col f = petal; f.a = 1; for (int p = 0; p < 5; ++p) { const float pa = kTau * float(p) / 5; const V3 u{std::cos(pa), std::sin(pa), .3f}, v{-std::sin(pa), std::cos(pa), 0}; const uint32_t c = M.add({t, {0, 0, 1}, 0, 1, mix(f, hex(0xf2d06a), .6f)}); M.v[c].c.a = 1; M.add({t + u * (R * .7f) + v * (R * .5f), {0, 0, 1}, 0, 1, f}); M.add({t + u * (R * 1.15f), {0, 0, 1}, 0, 1, f}); M.add({t + u * (R * .7f) - v * (R * .5f), {0, 0, 1}, 0, 1, f}); M.quad(c, c + 3, c + 2, c + 1); }
}
static void grow(size_t land, int v, Geo& out) {
	const Turf& T = kTurf[land]; Mesh& M = out[Mat::Grass]; Rng r(uint32_t(5200 + land * 8) + uint32_t(v)); const Col lo = hex(T.lo), hi = hex(T.hi), ear = hex(T.ear); const float h = T.h[v];
	if (v == 3) { for (int i = 0; i < T.blades[3]; ++i) halm(M, r, T, h, .24f, lo, ear, true); for (int i = 0; i < 6; ++i) halm(M, r, T, h * .55f, .30f, lo, hi, false); return; }
	for (int i = 0; i < T.blades[v]; ++i) halm(M, r, T, h, v == 1 ? .26f : .32f, lo, v == 1 ? mix(hi, ear, .25f) : hi, false); if (v == 2) for (int i = 0; i < 4; ++i) bloom(M, r, h, hi, hex(T.bloom), .036f);
}
template <size_t L> static void growL(int v, int, Geo& out) { grow(L, v, out); }
void addTurf(std::vector<PlantKind>& k) {
	static const char* id[kLands] = {"", "rasen.nebel", "rasen.kueste", "rasen.gras", "rasen.dorn", "rasen.glas", "rasen.frost", "rasen.asche", "rasen.uhr"}; static const GrowFn f[kLands] = {nullptr, growL<1>, growL<2>, growL<3>, growL<4>, growL<5>, growL<6>, growL<7>, growL<8>};
	for (size_t l = 1; l < kLands; ++l) put(k, {id[l], Land(l), 4, .35f, kTurf[l].h[1], false, true, 160, 0, PlantLayer::Turf, {0, 0, 0, 0}}, f[l], {});
}
} // namespace flora
using namespace flora;

static void landRasen(int cx, int cy, std::vector<Plant>& out) {
	const int per = int(kLandTile / kTurfTile); const float x0 = float(cx) * kTurfTile - kLandHalf, y0 = float(cy) * kTurfTile - kLandHalf; const int tx = cx / per, ty = cy / per; if (cx < 0 || cy < 0 || tx >= kLandTiles || ty >= kLandTiles) return;
	const bool innen = tx >= 6 && tx <= 9 && ty >= 6 && ty <= 9; constexpr float kAb = 318.f; if (innen && std::hypot(std::max(std::fabs(x0), std::fabs(x0 + kTurfTile)), std::max(std::fabs(y0), std::fabs(y0 + kTurfTile))) < kAb) return; // im Quadrat des alten Tals: die Ecken, wo laengst das naechste Land liegt (ab hier ist die Hoehe dort allein outland)
	const int N = innen ? 33 : 17; const float zelle = kTurfTile / float(N - 1); /* das Netz des Tals ist doppelt so fein */ constexpr int C = 6; static const int first = plantKind("rasen.nebel"); const float cs = kTurfTile / float(C - 1); // Hoehen im Raster des Netzes, Gebiet und Farbe im Raster von 8 m
	struct Soil { float w[kLands]; Col c; float sea; }; std::vector<Soil> S(size_t(C * C)); float top = 0; for (int j = 0; j < C; ++j) for (int i = 0; i < C; ++i) { Soil& s = S[size_t(j * C + i)]; const float x = x0 + float(i) * cs, y = y0 + float(j) * cs; landMix(x, y, s.w); s.sea = std::max(seaAt(x, y), lavaAt(x, y)); for (const size_t l : {size_t(1), size_t(4)}) if (s.w[l] > .02f) s.w[l] *= 1 - .93f * waldAt(l, x, y) * smooth(1.f, 7.f, land::wayEdge(x, y)); /* tief im Nebelwald und im Dornicht traegt der Boden Laub, Farn und Ranken statt Gras */ float d = 0; for (size_t l = 1; l < kLands; ++l) d += s.w[l] * kTurf[l].per; top = std::max(top, d); } if (top < .05f) return;
	std::vector<float> z(size_t(N * N)); for (int j = 0; j < N; ++j) for (int i = 0; i < N; ++i) z[size_t(j * N + i)] = outland(x0 + float(i) * zelle, y0 + float(j) * zelle); if (innen) for (int k = 1; k < N - 1; k += 2) for (int e : {0, N - 1}) { /* an der Kante des Quadrats schliesst das Tal mit doppelter Zelle an, siehe Terrain::build */ if (std::fabs(std::fabs(y0 + float(e) * zelle) - 320.f) < .01f) z[size_t(e * N + k)] = (z[size_t(e * N + k - 1)] + z[size_t(e * N + k + 1)]) * .5f; if (std::fabs(std::fabs(x0 + float(e) * zelle) - 320.f) < .01f) z[size_t(k * N + e)] = (z[size_t((k - 1) * N + e)] + z[size_t((k + 1) * N + e)]) * .5f; } for (int j = 0; j < C; ++j) for (int i = 0; i < C; ++i) S[size_t(j * C + i)].c = landTint(x0 + float(i) * cs, y0 + float(j) * cs, 0, {0, 0, 1});
	std::vector<const LandSite*> near_; for (const LandSite& s : landSites()) if (std::fabs(s.p.x - x0 - 20) < s.r + 26 && std::fabs(s.p.y - y0 - 20) < s.r + 26) near_.push_back(&s);
	Rng r(uint32_t(cy * 64 + cx) * 9176u + 4447u); const int want = int(top * kTurfTile * kTurfTile); out.reserve(out.size() + size_t(want));
	for (int n = 0; n < want; ++n) {
		const float fx = r.f() * kTurfTile, fy = r.f() * kTurfTile, luck = r.f(), pick = r.f(), which = r.f(), size = r.f(), turn = r.range(0, kTau), shade = r.range(-1, 1); const float x = x0 + fx, y = y0 + fy; if (innen && x * x + y * y < kAb * kAb) continue;
		const float u = fx / zelle, v = fy / zelle; const int i = std::min(int(u), N - 2), j = std::min(int(v), N - 2); const float f = u - float(i), g = v - float(j), a = z[size_t(j * N + i)], b = z[size_t(j * N + i + 1)], c = z[size_t((j + 1) * N + i + 1)], d = z[size_t((j + 1) * N + i)]; const float h = f > g ? a + f * (b - a) + g * (c - b) : a + g * (d - a) + f * (c - d); const V3 up = norm(V3{a - b, a - d, zelle}); if (up.z < .74f) continue; // Diagonale wie landTile
		const Soil& s = S[size_t(int(fy / cs + .5f) * C + int(fx / cs + .5f))]; if (h < s.sea + .12f || h > 230) continue; float all = 0; for (size_t l = 1; l < kLands; ++l) all += s.w[l] * kTurf[l].per; if (luck * top >= all) continue; size_t L = 0; { float q = pick * all; for (size_t l = 1; l < kLands && !L; ++l) if ((q -= s.w[l] * kTurf[l].per) < 0) L = l; } if (!L) continue; const Turf& T = kTurf[L];
		const float patch = .5f + .5f * fbm(x * .055f, y * .055f, 2, 611), fine = .5f + .5f * fbm(x * .16f, y * .16f, 2, 617); if (patch * .6f + fine * .4f < T.hide * .75f + .10f * shade) continue; // kahle Flecken mit weichem Rand
		if (land::wayEdge(x, y) < .10f + .55f * fine) continue; bool frei = true; float still = 1; for (const LandSite* q : near_) { const float e = len(V2{x, y} - q->p); if (q->kind[0] == 'a') still = std::min(still, mix(.45f, 1.f, smooth(q->r * .55f, q->r, e))); else if (q->kind[0] == 't' || q->kind[0] == 'r') frei = frei && e > q->r * .62f + .8f * fine; else if (q->kind[0] == 'l') still = std::min(still, mix(.3f, 1.f, smooth(q->r * .4f, q->r, e))); else if (q->kind[0] == 'd' && e < q->r + 2) frei = frei && !hamletSite(x, y, .12f); } if (!frei || size > still) continue;
		if (L == size_t(Land::Kueste) && (h < kSeaZ + 1.35f || (up.z > .955f && land::rippelfeld(x, y) > .4f))) continue; // Spuelsaum und Rippel bleiben frei
		if (L == size_t(Land::Dorn) && dornAt(x, y) > .15f) continue; if (L == size_t(Land::Glas) && (land::glasfeld(x, y) > .25f + .35f * fine || scherbAt(x, y) > .15f)) continue; // Dornicht, Glasplatten und Scherben bleiben blank
		const float hain = L == size_t(Land::Uhr) ? smooth(.30f, .62f, waldAt(L, x, y) + .25f * (fine - .5f)) : 0.f; // im Palmenhain wird das duerre Gras gruen
		const bool high = patch + .16f * shade > 1 - T.high; int var = high ? 1 : 0; if (which < T.extra * (.4f + 1.2f * fine)) var = high ? 3 : fine > .52f ? 2 : 0;
		Plant q; q.kind = uint16_t(first + (hain > luck * .9f + .05f ? int(Land::Nebel) : int(L)) - 1); q.variant = uint16_t(var); q.p = {x, y, h - .02f}; q.yaw = turn; q.scale = (.74f + .5f * size) * (.85f + .35f * patch); const Col base = hex(T.lo), t = s.c; auto ton = [&](float have, float own) { return clampf(1 + .35f * (have / std::max(.02f, own * 2.2f) - 1), .72f, 1.3f); }; const float k = 1 + .07f * shade; q.tint = {ton(t.r, base.r) * k, ton(t.g, base.g) * k, ton(t.b, base.b) * k, 1}; if (hain > luck * .9f + .05f) q.tint = {1.15f * k, 1.12f * k, .80f * k, 1}; out.push_back(q);
	}
	std::erase_if(out, [](const Plant& q) { return lotBare(Realm::Valley, q.p.x, q.p.y) || turmSite(q.p.x, q.p.y, -.5f) || rissSite(q.p.x, q.p.y, -.4f) || torSite(q.p.x, q.p.y, -.3f); });
}
// Dorfanger von Rosenried: kurzer Rasen mit Klee und Gaensebluemchen bis an Gassen, Trittpfade und Haeuser, hohes Gras vor der Hecke. Draussen laeuft das Dorf mit Farn, Taubnesseln,
// Rosenteppichen und Heckenrosen in den Wald aus. Eigener Wuerfel, hinten angehaengt: das Gras des Landes bleibt, wie es war
static void dorfanger(int cx, int cy, std::vector<Plant>& out) {
	static const LandSite* o = landSite("dorf.dorn"); constexpr float R = 66, kHeck = 35; if (!o) return; const float x0 = float(cx) * kTurfTile - kLandHalf, y0 = float(cy) * kTurfTile - kLandHalf; if (std::hypot(std::max(0.f, std::fabs(x0 + 20 - o->p.x) - 20), std::max(0.f, std::fabs(y0 + 20 - o->p.y) - 20)) > R) return;
	static const size_t dorf = [] { size_t h = 0; while (h < hamlets().size() && std::string(hamlets()[h].id) != "rosenried") ++h; return h; }(); if (dorf >= hamlets().size()) return; static const int weich = plantKind("rasen.nebel"), farn = plantKind("dorn.dornfarn"), nessel = plantKind("dorn.taubnessel"), teppich = plantKind("dorn.rosenteppich"), rose = plantKind("dorn.heckenrose"), beere = plantKind("dorn.brombeere");
	constexpr int N = 17; std::vector<float> z(size_t(N * N)); for (int j = 0; j < N; ++j) for (int i = 0; i < N; ++i) z[size_t(j * N + i)] = outland(x0 + float(i) * kLandCell, y0 + float(j) * kLandCell); const Xf& at = hamletPlan(dorf).at; const size_t first = out.size(); Rng r(uint32_t(cy * 64 + cx) * 7703u + 91u);
	const auto boden = [&](float fx, float fy, V3& up) { const float u = fx / kLandCell, v = fy / kLandCell; const int i = std::min(int(u), N - 2), j = std::min(int(v), N - 2); const float f = u - float(i), g = v - float(j), a = z[size_t(j * N + i)], b = z[size_t(j * N + i + 1)], c = z[size_t((j + 1) * N + i + 1)], d = z[size_t((j + 1) * N + i)]; up = norm(V3{a - b, a - d, kLandCell}); return f > g ? a + f * (b - a) + g * (c - b) : a + g * (d - a) + f * (c - d); };
	const auto lichtung = [&](V3 q) { for (const float g : {0.f, 41.f, 134.f, -91.f}) { const V3 d = yawDir(rad(g)); if (const float t = dot(q, d); t > 20 && t < 47 && std::fabs(q.y * d.x - q.x * d.y) < 2.5f) return true; } return false; }; // vor den vier Oeffnungen der Hecke
	for (int n = 0, want = int(4.4f * kTurfTile * kTurfTile); n < want; ++n) {
		const float fx = r.f() * kTurfTile, fy = r.f() * kTurfTile, luck = r.f(), wahl = r.f(), size = r.f(), turn = r.range(0, kTau), shade = r.range(-1, 1), x = x0 + fx, y = y0 + fy; const V3 q = at.toLocal({x, y, o->z}); const float d = len(q.xy()); if (d < 9 || d > R || (d > kHeck - 1.3f && d < kHeck + 1.3f)) continue; const bool innen = d < kHeck; const float fleck = .5f + .5f * fbm(x * .09f, y * .09f, 2, 631), saum = smooth(kHeck - 6.f, kHeck - 2.2f, d);
		if (innen ? luck > .97f : luck > .78f * smooth(R, R - 12, d) * (lichtung(q) ? .35f : 1.f)) continue; V3 up; const float h = boden(fx, fy, up); if (up.z < .74f || hamletSite(x, y, .06f) || land::wayEdge(x, y) < .25f) continue;
		Plant p; p.kind = uint16_t(weich); p.p = {x, y, h - .02f}; p.yaw = turn; const float k = 1 + .08f * shade; if (innen) { const bool hoch = wahl < .8f * saum; p.variant = uint16_t(hoch ? 1 : wahl > 1.02f - .55f * fleck ? 2 : 0); p.scale = hoch ? 1.05f + .55f * size : (.56f + .28f * size) * (p.variant == 2 ? 1.12f : 1.f); p.tint = {.98f * k, 1.06f * k, .82f * k, 1}; } else { const bool hoch = fleck + .2f * shade > .42f; p.variant = uint16_t(wahl > .93f ? 3 : hoch ? 1 : 0); p.scale = .85f + .5f * size; const float dunkel = mix(.95f, .66f, smooth(38.f, R - 6, d)); p.tint = {dunkel * k, dunkel * 1.02f * k, dunkel * .80f * k, 1}; } out.push_back(p); }
	std::vector<V3> gross; for (int n = 0, want = int(.34f * kTurfTile * kTurfTile); n < want; ++n) { // Stauden und Buesche: ohne Kollision, die Rosen mit Abstand untereinander
		const float fx = r.f() * kTurfTile, fy = r.f() * kTurfTile, wahl = r.f(), size = r.f(), turn = r.range(0, kTau), shade = r.range(-1, 1), x = x0 + fx, y = y0 + fy; const uint32_t gestalt = r.next(); const V3 q = at.toLocal({x, y, o->z}); const float d = len(q.xy()); const bool innen = d > kHeck - 4.6f && d < kHeck - 1.6f; if (!innen && (d < kHeck + 1.5f || d > R)) continue; const float fleck = .5f + .5f * fbm(x * .075f, y * .075f, 2, 633);
		int k = -1; if (innen) k = wahl < .16f ? nessel : wahl < .22f ? teppich : -1; else if (wahl < .30f + .22f * fleck) k = farn; else if (wahl < .60f) k = nessel; else if (wahl < .72f) k = teppich; else if (wahl < .78f) k = beere; else if (wahl < .90f) k = rose; if (k < 0) continue; const PlantKind& P = plantKinds()[size_t(k)]; float s = mix(.75f, 1.3f, size); if (k == rose) s *= mix(.62f, .95f, smooth(kHeck + 3, kHeck + 16, d)); const float w = P.r * s; if (d > kHeck && d - w * .7f < kHeck + 1.1f) continue; if (lichtung(q) || hamletSite(x, y, std::min(.5f, w * .5f)) || land::wayEdge(x, y) < (P.h > 1 ? w * .75f + .5f : .3f)) continue;
		V3 up; const float h = boden(fx, fy, up); if (up.z < .70f) continue; if (P.h > 1) { bool frei = true; for (const V3& g : gross) frei = frei && len(V2{g.x - x, g.y - y}) > (g.z + w) * .72f; if (!frei) continue; gross.push_back({x, y, w}); } Plant p; p.kind = uint16_t(k); p.variant = uint16_t(gestalt % uint32_t(P.variants)); p.p = {x, y, h - .03f}; p.yaw = turn; p.scale = s; const float t = 1 + .08f * shade; p.tint = {t, t, t * .97f, 1}; p.lean = Quat::between({0, 0, 1}, norm(mix(V3{0, 0, 1}, up, .5f))); out.push_back(p); }
	out.erase(std::remove_if(out.begin() + std::ptrdiff_t(first), out.end(), [](const Plant& q) { return lotBare(Realm::Valley, q.p.x, q.p.y) || turmSite(q.p.x, q.p.y, -.5f) || rissSite(q.p.x, q.p.y, -.4f); }), out.end());
}
void turfTile(int cx, int cy, std::vector<Plant>& out) { landRasen(cx, cy, out); if (cx >= 0 && cy >= 0) dorfanger(cx, cy, out); }
} // namespace aether
