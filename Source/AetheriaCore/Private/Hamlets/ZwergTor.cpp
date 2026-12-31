// Stadt im Berg: Vorplatz, Torbau mit Balkon und der Torgang. Die Loecher im Gelaende (Berg.h) liegen ganz im Grundriss des Torbaus und unter seinem Dach.
#include "Zwerg.h"
#include "Teile.h"
#include "../TurmKit.h"

namespace aether::zwerg {
using namespace carve;
namespace {
const Bogen kTor{3.6f, 6.8f, 10.2f}, kLoggia{2.7f, 2.7f, 4.3f};
void schnee(Kit& k, V3 a, V3 b, float w, float h) { const Dry dry(k); schneeleiste(k, a, b, w, h); }

// Rosette aus Zahnkranz, Sechsstern und Glas: am Abend das hoechste Licht der Wand
void rosette(Kit& k, HousePlan& p, V3 c) {
	const Dry dry(k); const Quat q = lookQuat(kUp, {1, 0, 0}); k.lathe(Mat::Stone, c, {{3.35f, -.1f}, {3.35f, .5f}, {2.75f, .5f}, {2.55f, .12f}}, 24, kHell, q); k.lathe(Mat::Glow, c + V3{.05f, 0, 0}, {{2.6f, 0}, {0, .02f}}, 24, kGlut * .34f, q); turmkit::rad(k, c + V3{.26f, 0, 0}, q, 2.35f, .16f, 24, Mat::Brass, kMess, 6);
	for (int i = 0; i < 6; ++i) { const float a = kTau * float(i) / 6, b = a + kTau / 3; const auto P = [&](float w, float r) { return c + V3{.42f, std::cos(w) * r, std::sin(w) * r}; }; k.beam(Mat::Brass, P(a, 1.72f), P(b, 1.72f), .10f, .10f, kMess * 1.1f, 0, {1, 0, 0}); } p.lamps.push_back({k.xf.at(c + V3{2.2f, 0, 0}), lampenfarbe(), 12.f, 1.1f, true, false});
}
void pfeiler(Kit& k, float y, float w, float h) { // drei Absaetze, Messingband, Pultkopf
	float z = -1.2f, vor = 1.75f, b = w; const float st[] = {.26f, .66f, 1.f};
	for (int i = 0; i < 3; ++i) { const float z1 = h * st[i]; k.box(Mat::Stone, {vor * .5f, y, (z + z1) * .5f}, {vor * .5f, b, (z1 - z) * .5f}, k.vary(kGrau * (.88f + .07f * float(i)), .04f), .08f); { const Dry dry(k); k.box(Mat::Stone, {vor * .5f + .03f, y, z1 - .02f}, {vor * .5f + .12f, b + .12f, .14f}, kHell * .95f, .04f); schnee(k, {vor + .02f, y - b, z1 + .10f}, {vor + .02f, y + b, z1 + .10f}, .34f, .16f); tafel(k, Mat::Stone, y - b + .22f, y + b - .22f, z + (i ? .5f : 1.6f), z1 - .5f, .07f, .10f, kGrau * 1.05f, vor); } z = z1; vor -= .42f; b -= .16f; }
	const Dry dry(k); const float zb = h * st[1] - .85f; k.box(Mat::Brass, {.70f, y, zb}, {.72f, w - .12f, .12f}, kMess, .02f); for (int i = -1; i <= 1; ++i) k.box(Mat::Brass, {1.42f, y + float(i) * w * .52f, zb}, {.05f, .13f, .13f}, kMess * 1.12f, .02f, Quat::axis({1, 0, 0}, kPi * .25f));
	k.lathe(Mat::Stone, {.42f, y, h}, {{b * 1.15f, 0}, {b * 1.15f, .3f}, {b * .55f, 1.1f}, {0, 1.5f}}, 4, kHell, qYaw(kPi * .25f)); k.box(Mat::Brass, {.42f, y, h + 1.6f}, {.12f, .12f, .28f}, kMess, .03f, qYaw(kPi * .25f));
}
} // namespace

void tor(Kit& K, const HouseArgs& a) {
	HousePlan& p = a.plan; Kit k = K.sub({kTorX, 0, kF}), r = a.room.sub({kTorX, 0, kF}), f = a.away.sub({kTorX, 0, kF}); const float W = 13.2f, M = 7.2f, H0 = 12.4f, H1 = kBalkon - .2f, Hs = 19.2f, H = 25.6f, tief = -12.6f;
	// Mauerwerk: Mitte mit Tor, Balkon und Rosette, Fluegel niedriger. Alles reicht nach hinten bis in den gewachsenen Fels
	const auto huelle = [&](Kit& q, bool nah) { const Col c = kGrau * .92f; for (const float s : {-1.f, 1.f}) { wand(q, Mat::Stone, s < 0 ? -W : M, s < 0 ? -M : W, -2.5f, Hs, c * .95f, 1, nullptr, 0, -.5f); const float y = s * W; const V3 A{-.5f, y, -2.5f}, B{tief, y, -2.5f}, u{0, 0, Hs + 2.5f}; if (s > 0) q.quad(Mat::Stone, A, B, B + u, A + u, c * .8f); else q.quad(Mat::Stone, B, A, A + u, B + u, c * .8f);
			const float m = s * M; const V3 C{0, m, -2.5f}, D{tief, m, -2.5f}, v{0, 0, H + 2.5f}; if (s > 0) q.quad(Mat::Stone, C, D, D + v, C + v, c * .85f); else q.quad(Mat::Stone, D, C, C + v, D + v, c * .85f); q.quad(Mat::Stone, {-.5f, std::min(m, y), Hs}, {-.5f, std::max(m, y), Hs}, {tief, std::max(m, y), Hs + 1.2f}, {tief, std::min(m, y), Hs + 1.2f}, hex(0xdfe7f0)); }
		wand(q, Mat::Stone, -M, M, 0, H0, c, 1, &kTor); wand(q, Mat::Stone, -M, M, H0, H1, c); wand(q, Mat::Stone, -M, M, H1, Hs + .4f, c, 1, &kLoggia); wand(q, Mat::Stone, -M, M, Hs + .4f, H, c); wand(q, Mat::Stone, -M, M, -2.5f, 0, c); q.quad(Mat::Stone, {0, -M, H}, {0, M, H}, {tief, M, H + 1.5f}, {tief, -M, H + 1.5f}, hex(0xe3eaf2)); (void)nah; };
	huelle(k, true); { const Dry dry(f); huelle(f, false); for (const float y : {-12.f, -5.7f, 5.7f, 12.f}) f.box(Mat::Stone, {.6f, y, std::fabs(y) > 8 ? 9.f : 11.f}, {.7f, 1.2f, std::fabs(y) > 8 ? 9.5f : 11.5f}, kGrau); f.quad(Mat::Glow, {.3f, -1.8f, 20.f}, {.3f, 1.8f, 20.f}, {.3f, 1.8f, 23.6f}, {.3f, -1.8f, 23.6f}, kGlut * .3f); f.quad(Mat::Glow, {-6, -3, .2f}, {-6, 3, .2f}, {-6, 3, 8}, {-6, -3, 8}, kGlut * .10f); }
	// Quaderwerk, Gesimse, Zinnenkranz
	tafelfeld(k, Mat::Stone, -4.5f, 4.5f, .1f, H0 - .1f, 1.7f, .13f, kGrau, &kTor); for (const float s : {-1.f, 1.f}) { Kit w = k.sub({-.5f, 0, 0}); tafelfeld(w, Mat::Stone, s < 0 ? -10.9f : 6.9f, s < 0 ? -6.9f : 10.9f, -.4f, Hs - .5f, 1.9f, .16f, kGrau * .96f); tafelfeld(k, Mat::Stone, s < 0 ? -4.5f : 3.0f, s < 0 ? -3.0f : 4.5f, H1 + .1f, Hs, 1.4f, .12f, kGrau * 1.02f); }
	{ const Dry dry(k); k.box(Mat::Stone, {.22f, 0, H0 + .15f}, {.38f, M, .22f}, kHell, .06f); k.box(Mat::Stone, {.16f, 0, Hs + .35f}, {.30f, M, .20f}, kHell, .06f); k.box(Mat::Brass, {.30f, 0, H0 - .30f}, {.10f, 4.4f, .10f}, kMess, .02f); for (int i = -5; i <= 5; ++i) k.box(Mat::Stone, {.28f, float(i) * 1.28f, H + .1f}, {.42f, i % 2 ? .34f : .5f, i % 2 ? .30f : .62f}, k.vary(kHell, .05f), .06f); schnee(k, {.25f, -M, H + .45f}, {.25f, M, H + .45f}, .5f, .2f); for (const float s : {-1.f, 1.f}) { k.box(Mat::Stone, {-.25f, s * 10.2f, Hs + .1f}, {.45f, 3.1f, .26f}, kHell, .07f); schnee(k, {-.1f, s * 7.3f, Hs + .34f}, {-.1f, s * 13.f, Hs + .34f}, .5f, .24f); } }
	for (const float s : {-1.f, 1.f}) { pfeiler(k, s * 5.75f, 1.28f, 22.f); pfeiler(k, s * 12.1f, 1.18f, 17.f); }
	// Torbogen: drei zurueckspringende Rahmen, Schlussstein mit Schachtrad
	rahmen(k, Mat::Stone, kTor, 0, 0, 0, .50f, .30f, kDunkel * 1.05f); { const Dry dry(k); rahmen(k, Mat::Brass, kTor, 0, 0, .05f, .16f, .34f, kMess, .50f); rahmen(k, Mat::Stone, kTor, 0, 0, 0, .42f, .62f, kHell, .66f); const std::vector<V2> R = kTor.punkte(.28f); for (size_t i = 0; i + 1 < R.size(); ++i) { const float L = len(R[i + 1] - R[i]); const int n = std::max(1, int(L / .95f)); for (int j = 0; j < n; ++j) { const V2 q = mix(R[i], R[i + 1], (float(j) + .5f) / float(n)); k.box(Mat::Brass, {.32f, q.x, q.y}, {.03f, .10f, .10f}, kMess, .015f, Quat::axis({1, 0, 0}, kPi * .25f)); } } }
	{ const Dry dry(k); const Quat q = lookQuat(kUp, {1, 0, 0}); k.lathe(Mat::Stone, {.4f, 0, 11.15f}, {{1.15f, -.3f}, {1.15f, .42f}, {.92f, .52f}, {0, .52f}}, 6, kHell, q); turmkit::rad(k, {1.02f, 0, 11.15f}, q, .72f, .16f, 12, Mat::Brass, kMess, 4); }
	rosette(k, p, {.12f, 0, 22.15f});
	// Balkon ueber dem Tor
	k.box(Mat::Stone, {1.3f, 0, kBalkon - .22f}, {1.5f, 4.35f, .22f}, kHell * .96f, .05f); { const Dry dry(k); for (int i = -2; i <= 2; ++i) for (int j = 0; j < 3; ++j) k.box(Mat::Stone, {1.05f - .32f * float(j), float(i) * 1.75f, kBalkon - .62f - .36f * float(j)}, {1.15f - .32f * float(j), .26f, .19f}, k.vary(kGrau, .05f), .04f); } bruestung(k, {2.62f, -4.2f, kBalkon}, {2.62f, 4.2f, kBalkon}, kHell); for (const float s : {-1.f, 1.f}) bruestung(k, {.05f, s * 4.2f, kBalkon}, {2.62f, s * 4.2f, kBalkon}, kHell);
	rahmen(k, Mat::Stone, kLoggia, 0, H1, 0, .42f, .26f, kHell); for (const float s : {-1.f, 1.f}) wandleuchte(k, p, {.10f, s * 3.75f, kBalkon + 2.5f}, {1, 0, 0}, 1.1f, 7, false);
	// Freitreppe und Vorplatz
	for (int i = 0; i < 4; ++i) k.box(Mat::Stone, {1.7f - .42f * float(i), 0, -.8f + .15f * float(i)}, {1.7f, 8.4f - .4f * float(i), .35f + 0.f}, k.vary(kGrau * .95f, .05f), .03f);
	{ const Dry dry(K); for (int j = -7; j <= 7; ++j) for (int i = 0; i < 17; ++i) { const float x = -11.2f + 1.62f * float(i) + (j & 1 ? .81f : 0.f), y = float(j) * 1.40f; const float d = std::fabs(y) + std::max(0.f, x - 4.f) * .42f; if (d > 6.2f + K.rng.range(-.8f, .8f) || x > 15.6f) continue; K.lathe(Mat::Stone, {x, y, K.rng.range(-.02f, .035f)}, {{.88f, -.12f}, {.86f, .02f}, {.80f, .05f}, {0, .05f}}, 6, K.vary(kGrau * .9f, .12f), qYaw(kPi / 6)); } }
	for (const float s : {-1.f, 1.f}) { feuerschale(K, p, {-10.6f, s * 7.6f, -.05f}, 1.15f, false); feuerschale(K, p, {4.2f, s * 6.4f, -.05f}, .8f, false); } for (const float s : {-1.f, 1.f}) for (int i = 0; i < 4; ++i) { const float x = -6.4f + 3.6f * float(i), y = s * (8.6f - .35f * float(i)); K.box(Mat::Stone, {x, y, .35f}, {.34f, .34f, .8f}, K.vary(kGrau * .9f, .06f), .06f, qYaw(.1f * float(i))); schnee(K, {x - .25f, y, 1.14f}, {x + .25f, y, 1.14f}, .5f, .22f); if (i < 3) { const Dry dry(K); K.rope({x, y, .85f}, {x + 3.6f, y - s * .35f, .85f}, .10f, .035f, kEisen, 7); } }
	// Torgang: Boden, Kappe, Rippen, das hochgezogene Tor mit Ketten
	const float x1 = kHalleX - kTorX; k.box(Mat::Stone, {x1 * .5f, 0, -.6f}, {-x1 * .5f + .02f, kTor.b + .4f, .6f}, kGrau * .8f); platten(r, x1, .0f, -kTor.b, kTor.b, 0, 1.2f, kGrau * .92f); leibung(k, Mat::Stone, kTor, 0, 0, x1, 0, kGrau * .85f);
	for (int i = 0; i < 4; ++i) { const float x = -5.2f - 3.1f * float(i); const Dry dry(k); const Bogen I{kTor.b - .34f, kTor.zs - .10f, kTor.H - .32f}; rahmen(k, Mat::Stone, I, 0, 0, x - .30f, .36f, .60f, kDunkel * 1.12f, 0, 1); rahmen(k, Mat::Stone, I, 0, 0, x + .30f, .36f, .60f, kDunkel * 1.12f, 0, -1); rahmen(k, Mat::Brass, {I.b - .02f, I.zs, I.H - .02f}, 0, 0, x - .06f, .06f, .12f, kMess, 0, 1); k.colBox({x, I.b + .2f, 3.4f}, {.3f, .2f, 3.4f}, Mat::Stone); k.colBox({x, -I.b - .2f, 3.4f}, {.3f, .2f, 3.4f}, Mat::Stone); }
	{ const Dry dry(k); const float z = 8.3f; for (int j = 0; j < 7; ++j) { const float y = -3.f + float(j); const float o = std::fabs(y) > 2.4f ? .55f : 0.f; k.box(Mat::Stone, {-2.4f, y, z + 1.4f - o * .4f}, {.34f, .47f, 1.35f}, k.vary(kDunkel, .06f), .05f); k.lathe(Mat::Brass, {-2.4f, y, z + .06f - o * .4f}, {{0, -.55f}, {.40f, 0}, {.42f, .12f}}, 4, kMess, qYaw(kPi * .25f)); k.box(Mat::Brass, {-2.03f, y, z + .9f}, {.05f, .20f, .20f}, kMess, .02f, Quat::axis({1, 0, 0}, kPi * .25f)); } for (const float s : {-1.f, 1.f}) k.box(Mat::Stone, {-2.4f, s * 3.52f, 3.6f}, {.55f, .16f, 3.6f}, kDunkel * .9f, .03f); }
	for (const float x : {-4.0f, -10.2f}) bergleuchte(k, p, {x + 1.0f, 0, kTor.H}, 1.5f, .9f, 12); for (const float s : {-1.f, 1.f}) { wandleuchte(k, p, {-6.75f, s * kTor.b, 3.0f}, {0, -s, 0}, .9f, 7, true, .8f); wandleuchte(k, p, {.32f, s * 4.72f, 5.1f}, {1, 0, 0}, 1.5f, 11, false, 1.2f); }
	// Loggia und die Treppe hinunter zur Galerie der Halle
	const float zl = kBalkon, xs = -4.2f; k.box(Mat::Stone, {xs * .5f, 0, zl - .25f}, {-xs * .5f + .05f, kLoggia.b + .5f, .25f}, kGrau * .85f); const Bogen L{kLoggia.b, kLoggia.zs - .2f, kLoggia.H - .2f}; leibung(k, Mat::Stone, L, 0, zl, xs, 0, kGrau * .9f); const float zu = kStirn - zl; // Gang faellt mit der Treppe
	Arch::stair(k, {x1 + .3f, 0, kStirn}, {xs, 0, zl}, 2 * kLoggia.b, kGrau * .95f, true); { const std::vector<V2> P = L.punkte(); static const float ton[] = {.9f, .8f, .7f, .8f, .9f}; for (size_t i = 0; i + 1 < P.size(); ++i) { const V2 A = P[i], B = P[i + 1]; const float ua = i == 0 ? -.4f : 0.f, ub = i == 4 ? -.4f : 0.f; k.quad(Mat::Stone, {x1, A.x, kStirn + A.y + ua}, {xs, A.x, zl + A.y + ua}, {xs, B.x, zl + B.y + ub}, {x1, B.x, kStirn + B.y + ub}, kGrau * (.9f * ton[i])); } } (void)zu;
	bergleuchte(k, p, {xs * .5f, 0, zl + L.H}, .25f, .6f, 8, .8f); wandleuchte(k, p, {-8.6f, kLoggia.b, kStirn + 2.9f}, {0, -1, 0}, .7f, 6, true, .8f);
	// Wege und Plaetze
	const auto w = [&](V3 q) { return k.xf.at(q); }; p.nodes = {{"zugang", {20.f, 0, 0}, ""}, {"platz", {2.f, 0, 0}, "zugang"}, {"treppe", {-12.6f, 0, 0}, "platz"}, {"tor", w({-.8f, 0, 0}), "treppe"}, {"gang", w({-8.f, 0, 0}), "tor"}, {"halle", w({x1 - 1.6f, 0, 0}), "gang"}, {"balkon", w({1.3f, 0, zl}), ""}, {"loggia", w({xs + .5f, 0, zl}), "balkon"}, {"stirn", w({x1 - 1.4f, 0, kStirn}), "loggia"}};
	p.rooms.push_back({"Vorplatz", "platz", 0}); p.rooms.push_back({"Torgang", "gang", 0}); p.rooms.push_back({"Aussichtsbalkon", "balkon", 2}); p.spots.push_back({"torwacht", "treppe", {-10.9f, 3.4f, 0}, 0, Act::Look, false}); p.spots.push_back({"ausblick", "balkon", w({1.9f, 1.2f, zl}), 0, Act::Look, false});
	K.rng = k.rng;
}
} // namespace aether::zwerg
