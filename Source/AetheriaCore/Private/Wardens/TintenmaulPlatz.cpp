// Tintenmaul: Kampfplatz. Steht erst, wenn Tintenmaul.cpp einen Satz liefert (platz() fragt danach)
#include "Baukasten.h"
#include "../ArchivBau.h"

namespace aether {
using namespace tinte;
static void lampe(World& w, V3 p, float r, float k, Col c) { w.lights.push_back({p, c, r, k, false}); }
namespace {
void ertrinkender(Kit& k, float g, int art) { // eine halbe Figur, die aus der Tinte will: Kopf ohne Gesicht, Schultern, greifende Arme
	const Col t = hex(0x0d1430), h = hex(0x1c2a5c); k.lathe(Mat::Glass, {0, 0, -.2f}, {{1.5f * g, 0}, {1.1f * g, .2f * g}, {.62f * g, .5f * g}, {.52f * g, 1.0f * g}}, 14, t); k.path(Mat::Glass, {{0, 0, .4f * g}, {.1f * g, 0, 1.3f * g}, {.32f * g, 0, 2.1f * g}}, .56f * g, 12, t, .44f * g); k.sphere(Mat::Glass, {.62f * g, 0, 2.95f * g}, {.40f * g, .33f * g, .46f * g}, 13, t * 1.2f); k.sphere(Mat::Leather, {.95f * g, 0, 2.82f * g}, {.10f * g, .14f * g, .20f * g}, 9, hex(0x020204)); k.path(Mat::Glass, {{.38f * g, 0, 2.2f * g}, {.56f * g, 0, 2.6f * g}}, .2f * g, 8, t);
	for (float s : {-1.f, 1.f}) { const bool hoch = (art & 1) == (s > 0); const V3 a{.32f * g, s * .55f * g, 2.15f * g}, b = hoch ? V3{.9f * g, s * 1.05f * g, 2.9f * g} : V3{1.0f * g, s * .9f * g, 1.2f * g}, c = hoch ? V3{1.5f * g, s * .8f * g, 4.1f * g} : V3{1.7f * g, s * .7f * g, .25f * g}; k.path(Mat::Glass, {a, b, c}, .21f * g, 9, t, .12f * g); for (int i = 0; i < 4; ++i) { const V3 d = norm((c - b) + V3{.3f, .35f * (float(i) - 1.5f), -.25f} * g); k.path(Mat::Glass, {c, c + d * (.32f * g), c + d * (.55f * g) + V3{.1f, 0, -.16f} * g}, .055f * g, 6, h, .012f * g); } for (int i = 0; i < 3; ++i) { const V3 p = mix(b, c, .2f + .3f * float(i)); k.path(Mat::Glass, {p, p - tinte::kUp * (.5f * g), p - tinte::kUp * (.9f + .25f * float(i)) * g}, .05f * g, 5, t, .01f * g); } } }
}
bool tintenmaulArena(ArenaDef& a) { return bau::platz(a, "tintenmaul", bau::Ort::Tintenmeer); }
void tintenmaulPlatz(World& w) {
	bau::platzBau(w, "tintenmaul", bau::Ort::Tintenmeer); if (!arenaOf("tintenmaul")) return; Kit k(w.geo("archiv.tintenplatz"), Xf{kArchivTinte, {}}, 9801); Rng& r = k.rng; k.collide = false; const Col t = hex(0x0a1024);
	for (const auto& [x, y, z] : std::initializer_list<V3>{{10, 9, 15}, {11, -8, 11}, {8, 1, 23}}) lampe(w, kArchivTinte + V3{x, y, z}, 24, 3.2f, hex(0x9cc4ff)); lampe(w, kArchivTinte + V3{-13, 9, 14}, 20, 1.5f, hex(0xffe4b8)); // kalte Kante von hinten, warm von vorn: so steht sie schon von weitem vor der Wand
	for (int i = 0; i < 15; ++i) { const float a0 = kTau * float(i) / 15 + r.range(-.12f, .12f); float d = r.range(3.f, 11.f), a = a0; std::vector<V3> p; for (int j = 0; j < 12 && d < 40; ++j) { p.push_back(yawDir(a) * d + tinte::kUp * -.03f); d += r.range(2.2f, 4.f); a += r.range(-.14f, .14f); } if (p.size() > 2) { k.path(Mat::Glass, p, r.range(.10f, .16f), 7, t, .07f); for (size_t j = 1; j < p.size(); j += 2) k.sphere(Mat::Glass, p[j], {r.range(.5f, 1.3f), r.range(.4f, 1.1f), .06f}, 11, t * 1.3f); } } // Rinnsale, die zur Mitte laufen
	for (int i = 0; i < 19; ++i) { const float a = kTau * (float(i) + .35f) / 19; if (std::cos(a) < -.76f) continue; const V3 o = yawDir(a) * (40.6f + 1.2f * float(i % 2)); Kit q = k.sub(o, a + kPi + r.range(-.4f, .4f)); q.collide = true; // am Rand: Ertrinkende, Federn, gesprungene Faesser, versunkene Folianten
		if (i % 4 == 0) { ertrinkender(q, 1.5f + .35f * float(i % 3), i / 4); q.colBox({.2f, 0, 1.6f}, {.8f, .9f, 1.6f}, Mat::Glass); } else if (i % 4 == 1) { feder(q, {0, 0, -1.f}, {-2.2f, 1.f, 12.5f + float(i % 3)}, {.3f, 1, 0}, 1.7f, .13f, hex(i % 8 == 1 ? 0xd8dcea : 0x26325c), kGold, 30); for (int j = 0; j < 5; ++j) q.sphere(Mat::Glass, yawDir(float(j) * 1.3f) * .6f, {.6f, .5f, .18f}, 9, t); q.colBox({-.2f, 0, 2}, {.3f, .3f, 2.f}, Mat::Brass); }
		else if (i % 4 == 2) { q.collide = false; q.lathe(Mat::Glass, {0, 0, -.3f}, {{1.7f, 0}, {1.9f, .4f}, {1.85f, 1.9f}, {1.2f, 2.5f}, {.95f, 2.9f}, {1.1f, 3.3f}, {.9f, 3.35f}}, 18, hex(0x33507c)); q.lathe(Mat::Brass, {0, 0, 2.7f}, {{1.1f, 0}, {1.25f, .1f}, {1.1f, .22f}}, 18, kGold * .8f); for (int j = 0; j < 7; ++j) { const V3 u = yawDir(float(j) * .9f); q.path(Mat::Glass, {u * .9f + tinte::kUp * 3.05f, u * 1.25f + tinte::kUp * 2.6f, u * 1.95f + tinte::kUp * r.range(.6f, 1.7f), u * 2.1f}, .16f, 7, t, .05f); } q.colBox({0, 0, 1.6f}, {1.7f, 1.7f, 1.7f}, Mat::Glass); }
		else { buch(q, {0, 0, .55f}, .2f, {2.3f, 1.7f, .8f}, deckel(r.next())); buch(q, {.3f, .3f, 1.75f}, .9f, {1.7f, 1.3f, .45f}, deckel(r.next())); q.collide = false; kerzen(q, {.2f, .1f, 2.2f}, 9, 1.4f); if (i % 8 == 3) lampe(w, kArchivTinte + o + tinte::kUp * 4.f, 13, 1.2f, kKerze); } }
	for (int i = 0; i < 5; ++i) lampe(w, kArchivTinte + yawDir(kTau * float(i) / 5 + .5f) * 30.f + tinte::kUp * 5.f, 20, .75f, kBlau);
}
} // namespace aether
