// Teile fuer die Wahrzeichen der Doerfer: Marktbude, Fahne, Laternenseil, Strohballen. Rahmen des Dorfs, z = 0 Boden.
#pragma once
#include "Leben.h"

namespace aether { void blumen(Kit& k, V3 p, float hx, float hy, float h, int n, uint32_t seed, V3 vorn); }
namespace aether::leben::merk {
using namespace carve;
constexpr V3 kUp{0, 0, 1};
inline Col tuch(uint32_t c) { Col f = hex(c); f.a = 0; return f; }
inline Col licht(uint32_t c, float a) { Col f = hex(c); f.a = a; return f; }
inline V3 pol(float grad, float r) { return yawDir(rad(grad)) * r; }
inline void sperre(Kit& k, V3 p, V3 h, Mat m = Mat::Planks) { const bool c = k.collide; k.collide = true; k.colBox(p, h, m); k.collide = c; }
inline void kugel(Kit& k, V3 p, float r, float hoch, Col c) { k.lathe(Mat::Crystal, p, {{r * .25f, -r * hoch}, {r * .82f, -r * hoch * .6f}, {r, 0}, {r * .80f, r * hoch * .62f}, {r * .25f, r * hoch}}, 8, c); } // Papierlaterne oder Boje
struct Bude { Col holz, c1, c2, brett; float w = 1.15f; }; // halbe Breite des Tischs
inline void bude(Kit& k, const HouseArgs& a, V3 p, float grad, const Bude& b, const std::function<void(Kit&)>& ware) { // Kundschaft bei +X. Vier Pfosten, Tisch mit Schuerze, gestreiftes Tuch mit Zipfeln
	Kit q = k.sub(p, rad(grad)); q.rng = k.rng; sperre(q, {.35f, 0, .43f}, {.36f, b.w, .43f}); for (float x : {-1.0f, .85f}) for (float s : {-1.f, 1.f}) { const V3 f{x, s * (b.w + .16f), 0}; const float h = x < 0 ? 2.72f : 2.28f; q.beam(Mat::Timber, f - kUp * .2f, f + kUp * h, .09f, .09f, q.vary(b.holz, .08f)); sperre(q, f + kUp * 1.f, {.06f, .06f, 1.f}); }
	const Dry d(q); for (int i = 0; i < 3; ++i) q.box(Mat::Planks, {.12f + .23f * float(i), 0, .84f}, {.112f, b.w, .022f}, q.vary(b.brett, .1f)); for (int i = 0; i < 6; ++i) q.box(Mat::Planks, {.66f, -b.w + b.w * (float(i) + .5f) / 3, .46f}, {.014f, b.w / 6 - .008f, .34f}, q.vary(b.brett * .85f, .12f)); q.beam(Mat::Timber, {.85f, -b.w - .3f, 2.25f}, {.85f, b.w + .3f, 2.25f}, .07f, .07f, b.holz); q.beam(Mat::Timber, {-1.0f, -b.w - .3f, 2.69f}, {-1.0f, b.w + .3f, 2.69f}, .07f, .07f, b.holz);
	const int n = 7; const float W = b.w + .38f; for (int i = 0; i < n; ++i) { const float y0 = -W + 2 * W * float(i) / n, y1 = y0 + 2 * W / n, m = (y0 + y1) * .5f; const Col c = i % 2 ? b.c2 : b.c1; const V3 A{-1.25f, y0, 2.80f}, B{-1.25f, y1, 2.80f}, C{0, y1, 2.47f}, D{0, y0, 2.47f}, E{1.22f, y1, 2.26f}, F{1.22f, y0, 2.26f}; q.quad(Mat::Cloth, A, D, C, B, c, true); q.quad(Mat::Cloth, D, F, E, C, c, true); q.triFace(Mat::Cloth, F, V3{1.25f, m, 1.98f}, E, c * .92f); q.triFace(Mat::Cloth, E, V3{1.25f, m, 1.98f}, F, c * .7f); }
	k.rng = q.rng; Kit r = a.room.sub(p, rad(grad)); { const Dry e(r); ware(r); } a.room.rng = r.rng; Kit f = a.away.sub(p, rad(grad)); f.box(Mat::Cloth, {0, 0, 2.5f}, {1.25f, W, .06f}, b.c1); f.box(Mat::Planks, {.35f, 0, .43f}, {.36f, b.w, .43f}, b.brett);
}
inline void steige(Kit& k, V3 p, float w, float l, Col holz) { for (float y : {-1.f, 1.f}) k.box(Mat::Planks, p + V3{0, y * l, .06f}, {w, .010f, .06f}, k.vary(holz, .1f)); for (float x : {-1.f, 1.f}) k.box(Mat::Planks, p + V3{x * w, 0, .06f}, {.010f, l, .06f}, k.vary(holz, .1f)); k.box(Mat::Planks, p + kUp * .01f, {w, l, .010f}, holz * .7f); } // flache Kiste
inline void banner(Kit& k, V3 p, float grad, float h, Col c, Col saum, Col holz) { // hohe schmale Fahne an einem Mast
	k.tube(Mat::Timber, p - kUp * .2f, p + kUp * h, .055f, .035f, 5, holz); const V3 t = yawDir(rad(grad)); k.beam(Mat::Timber, p + kUp * (h - .25f) - t * .06f, p + kUp * (h - .25f) + t * .78f, .035f, .035f, holz); tuchbahn(k, p + kUp * (h - .27f) + t * .08f, p + kUp * (h - .27f) + t * .74f, h * .52f, c, saum); }
inline void tonnen(Kit& k, V3 p, float grad, Col c) { const V3 u = yawDir(rad(grad)); fass(k, p, .30f, .80f, c, false); fass(k, p + u * .66f, .28f, .74f, c * .92f, true); }
inline void lichterseil(Kit& k, V3 a, V3 b, float durch, int n, float r, float hoch, std::initializer_list<uint32_t> c, float hell, Col seil) { // Seil mit Laternen, die an kurzen Schnueren haengen
	k.rope(a, b, durch, .014f, seil, 8); int i = 0; for (int j = 0; j < n; ++j) { const float t = (float(j) + 1) / float(n + 1); const V3 p = mix(a, b, t) - kUp * (durch * 4 * t * (1 - t)); const float s = r * k.rng.range(.82f, 1.15f); k.tube(Mat::Rope, p, p - kUp * .14f, .007f, .007f, 3, seil, false); const Col q = licht(*(c.begin() + (i++ % int(c.size()))), hell); kugel(k, p - kUp * (.14f + s * hoch), s, hoch, k.vary(q, .06f)); } }
inline void ballen(Kit& k, V3 p, float grad, float r, float l, Col c) { const V3 u = yawDir(rad(grad)) * l; k.tube(Mat::Grass, p - u + kUp * r, p + u + kUp * r, r, r, 12, c); for (float s : {-1.f, 1.f}) { std::vector<V3> w; const V3 v{-u.y / l, u.x / l, 0}; for (int i = 0; i <= 12; ++i) { const float a = 1.1f * float(i), q = r * (.92f - .07f * float(i)); w.push_back(p + u * (s * 1.01f) + kUp * (r + std::sin(a) * q) + v * (std::cos(a) * q)); } k.path(Mat::Rope, w, .014f, 3, c * .7f); } sperre(k, p + kUp * r, {std::max(l, r) * .8f, std::max(l, r) * .8f, r}, Mat::Planks); }
} // namespace aether::leben::merk
