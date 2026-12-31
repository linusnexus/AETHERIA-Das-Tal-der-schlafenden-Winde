// Steinmetzarbeit der Stadt im Berg: Waende mit Kappenbogen, Rahmen, Quaderwerk, Saeulen, Bruestungen, Leuchten
#include "Zwerg.h"

namespace aether::zwerg {
using namespace carve;
const Col kGrau = hex(0x676e79, 0), kDunkel = hex(0x4a5059, 0), kHell = hex(0x8f9499, 0), kMess = hex(0xb08a45), kEisen = hex(0x3b3937), kGlut = hex(0xffae52), kHolz = hex(0x6f5236);

void behauen(Geo& g) { for (Vertex& v : g[Mat::Stone].v) if (v.c.a < .5f) { v.u += v.c.a < -.5f ? kFelsUv + 1000 : kFelsUv; v.c.a = 1; } }
void wand(Kit& k, Mat m, float y0, float y1, float z0, float z1, Col c, float seite, const Bogen* B, float ym, float x) {
	const auto q = [&](V2 a, V2 b, V2 d, V2 e) { const V3 A{x, a.x, a.y}, C{x, b.x, b.y}, D{x, d.x, d.y}, E{x, e.x, e.y}; if (seite > 0) k.quad(m, A, C, D, E, c); else k.quad(m, C, A, E, D, c); };
	if (!B) { q({y0, z0}, {y1, z0}, {y1, z1}, {y0, z1}); return; } const float c0 = B->b * B->kappe, zs = z0 + B->zs, zh = z0 + B->H;
	if (ym - B->b > y0) q({y0, z0}, {ym - B->b, z0}, {ym - B->b, z1}, {y0, z1}); if (ym + B->b < y1) q({ym + B->b, z0}, {y1, z0}, {y1, z1}, {ym + B->b, z1});
	q({ym - B->b, zs}, {ym - c0, zh}, {ym - c0, z1}, {ym - B->b, z1}); q({ym - c0, zh}, {ym + c0, zh}, {ym + c0, z1}, {ym - c0, z1}); q({ym + c0, zh}, {ym + B->b, zs}, {ym + B->b, z1}, {ym + c0, z1});
}
void leibung(Kit& k, Mat m, const Bogen& B, float ym, float z0, float x0, float x1, Col c) {
	if (x0 > x1) std::swap(x0, x1); const std::vector<V2> P = B.punkte(); static const float ton[] = {.92f, .80f, .70f, .80f, .92f};
	for (size_t i = 0; i + 1 < P.size(); ++i) { const V2 a = P[i], b = P[i + 1]; k.quad(m, {x0, ym + a.x, z0 + a.y}, {x1, ym + a.x, z0 + a.y}, {x1, ym + b.x, z0 + b.y}, {x0, ym + b.x, z0 + b.y}, c * ton[i]); }
}
void gang(Kit& k, Mat m, const Bogen& B, V3 a, V3 qa, V3 b, V3 qb, Col c, bool boden) {
	const std::vector<V2> P = B.punkte(); static const float ton[] = {.92f, .80f, .70f, .80f, .92f}; const auto A = [&](V2 p) { return a + qa * p.x + kUp * p.y; }; const auto C = [&](V2 p) { return b + qb * p.x + kUp * p.y; }; // von a (naeher am Betrachter) nach b, q zeigt nach links
	for (size_t i = 0; i + 1 < P.size(); ++i) k.quad(m, A(P[i]), C(P[i]), C(P[i + 1]), A(P[i + 1]), c * ton[i]); if (boden) { k.quad(m, A({-B.b, 0}), C({-B.b, 0}), C({B.b, 0}), A({B.b, 0}), c * .95f); }
}
void rahmen(Kit& k, Mat m, const Bogen& B, float ym, float z0, float x, float breit, float vor, Col c, float innen, float seite) {
	const std::vector<V2> A = B.punkte(innen), C = B.punkte(innen + breit); const float x1 = x + seite * vor; const auto P = [&](V2 p, float X) { return V3{X, ym + p.x, z0 + p.y}; };
	for (size_t i = 0; i + 1 < A.size(); ++i) { const Col f = k.vary(c, .05f); const auto q = [&](V3 a, V3 b, V3 d, V3 e, Col g) { if (seite > 0) k.quad(m, a, b, d, e, g); else k.quad(m, b, a, e, d, g); };
		q(P(C[i + 1], x1), P(A[i + 1], x1), P(A[i], x1), P(C[i], x1), f); q(P(C[i], x), P(C[i + 1], x), P(C[i + 1], x1), P(C[i], x1), f * (i == 2 ? 1.15f : .9f)); q(P(A[i + 1], x), P(A[i], x), P(A[i], x1), P(A[i + 1], x1), f * .72f); }
}
void tafel(Kit& k, Mat m, float y0, float y1, float z0, float z1, float vor, float fase, Col c, float x) {
	const float f = std::min(fase, .4f * std::min(y1 - y0, z1 - z0)), X = x + vor; const V3 a{x, y0, z0}, b{x, y1, z0}, d{x, y1, z1}, e{x, y0, z1}, A{X, y0 + f, z0 + f}, B{X, y1 - f, z0 + f}, D{X, y1 - f, z1 - f}, E{X, y0 + f, z1 - f};
	k.quad(m, A, B, D, E, c); k.quad(m, a, b, B, A, c * .78f); k.quad(m, b, d, D, B, c * .92f); k.quad(m, d, e, E, D, c * 1.10f); k.quad(m, e, a, A, E, c * .92f);
}
void tafelfeld(Kit& k, Mat m, float y0, float y1, float z0, float z1, float mass, float vor, Col c, const Bogen* B, float ym) {
	const Dry dry(k); const int nz = std::max(1, int((z1 - z0) / mass * 1.6f + .5f)); const float dz = (z1 - z0) / float(nz);
	for (int j = 0; j < nz; ++j) { const float za = z0 + dz * float(j), zb = za + dz; const int ny = std::max(1, int((y1 - y0) / mass + .5f)); const float dy = (y1 - y0) / float(ny); const int v = j & 1;
		for (int i = 0; i < ny + v; ++i) { float a = y0 + dy * (float(i) - .5f * float(v)), b = a + dy; a = std::max(a, y0); b = std::min(b, y1); if (b - a < .15f) continue;
			if (B && zb > z0 - .01f && za < B->H + .7f) { const float t = za < B->zs + .2f ? B->b : mix(B->b, B->b * B->kappe, sat((za - B->zs) / std::max(.1f, B->H - B->zs))); const float r = t + .62f; if (a < ym + r && b > ym - r) { if (a < ym - r - .3f) b = ym - r; else if (b > ym + r + .3f) a = ym + r; else continue; if (b - a < .25f) continue; } }
			tafel(k, m, a + .025f, b - .025f, za + .025f, zb - .025f, vor * k.rng.range(.55f, 1.f), .07f, k.vary(c * k.rng.range(.88f, 1.08f), .05f)); } }
}
void saeule(Kit& k, V3 p, float r, float h, Col c, float band) {
	const Quat q = qYaw(kPi / 8); { const Dry dry(k); k.lathe(Mat::Stone, p, {{r * 1.62f, 0}, {r * 1.62f, .55f}, {r * 1.36f, .85f}, {r * 1.36f, 1.25f}, {r * 1.08f, 1.55f}}, 8, c * .9f, q); k.lathe(Mat::Stone, p, {{r * 1.04f, 1.5f}, {r, band - .5f}}, 8, c, q); k.lathe(Mat::Stone, p, {{r * .92f, band + .4f}, {r * .88f, h - 1.9f}}, 8, c * 1.03f, q);
		k.lathe(Mat::Brass, p, {{r, band - .5f}, {r * 1.14f, band - .42f}, {r * 1.14f, band - .22f}, {r * 1.02f, band - .16f}, {r * 1.02f, band + .08f}, {r * 1.14f, band + .14f}, {r * 1.14f, band + .34f}, {r * .92f, band + .42f}}, 8, kMess, q); k.lathe(Mat::Stone, p, {{r * .88f, h - 1.9f}, {r * 1.16f, h - 1.7f}, {r * 1.16f, h - 1.4f}, {r * 1.7f, h - .55f}, {r * 1.7f, h}}, 8, c * 1.05f, q);
		for (int i = 0; i < 8; ++i) { const float a = kTau * float(i) / 8; Kit f = k.sub(p + yawDir(a) * (r * .93f), a); f.collide = false; const float w = r * .24f; f.quad(Mat::Stone, {.02f, -w, 1.9f}, {.02f, w, 1.9f}, {-.03f, w, band - .9f}, {-.03f, -w, band - .9f}, c * .72f); } } // vertiefte Bahnen
	k.colBox(p + kUp * (h * .5f), {r * .95f, r * .95f, h * .5f}, Mat::Stone); k.colBox(p + kUp * .6f, {r * 1.4f, r * 1.4f, .6f}, Mat::Stone, qYaw(kPi * .25f)); }
void bruestung(Kit& k, V3 a, V3 b, Col c, float h) {
	const float L = len(b - a); if (L < .05f) return; const V3 u = (b - a) * (1 / L); const Quat q = lookQuat(u), lot = lookQuat(norm(flat(u), {1, 0, 0})); const int n = std::max(1, int(L / 1.8f + .5f)); const float s = L / float(n);
	{ const Dry dry(k); k.beam(Mat::Stone, a + kUp * .10f, b + kUp * .10f, .30f, .20f, c * .9f, .03f); k.beam(Mat::Stone, a + kUp * (h - .10f), b + kUp * (h - .10f), .30f, .14f, c * 1.08f, .03f); k.beam(Mat::Brass, a + kUp * (h - .01f), b + kUp * (h - .01f), .10f, .05f, kMess, .015f);
		for (int i = 0; i <= n; ++i) k.box(Mat::Stone, a + u * (s * float(i)) + kUp * (h * .5f + .02f), {.13f, .17f, h * .5f + .02f}, k.vary(c, .05f), 0, lot);
		const V3 v = norm(cross(kUp, u)); const auto steg = [&](V3 A, V3 B) { const V3 d = norm(B - A), o = norm(cross(v, d)) * .06f, t = v * .05f; const Col g = c * .95f; k.quad(Mat::Stone, A - o + t, B - o + t, B + o + t, A + o + t, g); k.quad(Mat::Stone, B - o - t, A - o - t, A + o - t, B + o - t, g); k.quad(Mat::Stone, A + o + t, B + o + t, B + o - t, A + o - t, g * 1.1f); k.quad(Mat::Stone, A - o - t, B - o - t, B - o + t, A - o + t, g * .8f); };
		for (int i = 0; i < n; ++i) { const V3 m = a + u * (s * (float(i) + .5f)) + kUp * (h * .5f - .02f); const float w = s * .5f - .13f, z = h * .5f - .17f; for (const float e : {-1.f, 1.f}) for (const float o : {-1.f, 1.f}) steg(m + u * (e * w) + kUp * (o * z), m + u * (e * w * .30f)); k.box(Mat::Brass, m, {.09f, .07f, .09f}, kMess * .95f, 0, q * Quat::axis({0, 1, 0}, kPi * .25f)); } }
	if (k.collide) { const uint8_t f = k.flags; k.flags = uint8_t(f | kTriNoClimb); k.colBox((a + b) * .5f + kUp * (h * .5f), {L * .5f, .15f, h * .5f}, Mat::Stone, q); k.flags = f; }
}
void platten(Kit& k, float x0, float x1, float y0, float y1, float z, float mass, Col c) {
	const Dry dry(k); const int nx = std::max(1, int((x1 - x0) / mass + .5f)), ny = std::max(1, int((y1 - y0) / mass + .5f)); const float dx = (x1 - x0) / float(nx), dy = (y1 - y0) / float(ny);
	for (int j = 0; j < ny; ++j) for (int i = 0; i < nx; ++i) { const float a = x0 + dx * float(i) + .012f, b = a + dx - .024f, e = y0 + dy * float(j) + .012f, f = e + dy - .024f; const float h = z + k.rng.range(.004f, .012f); k.quad(Mat::Stone, {a, e, h}, {b, e, h}, {b, f, h}, {a, f, h}, k.vary(c * ((i + j) & 1 ? .93f : 1.04f), .06f)); }
}
void bergleuchte(Kit& k, HousePlan& p, V3 at, float kette, float s, float r, float kraft) {
	const Dry dry(k); const V3 c = at - kUp * (kette + .5f * s); k.tube(Mat::Iron, at, c + kUp * (.55f * s), .022f, .022f, 4, kEisen, false); k.lathe(Mat::Brass, c + kUp * (.30f * s), {{.42f * s, 0}, {.46f * s, .05f * s}, {.16f * s, .20f * s}, {.05f * s, .30f * s}, {0, .31f * s}}, 6, kMess); k.lathe(Mat::Brass, c - kUp * (.42f * s), {{0, 0}, {.12f * s, .02f * s}, {.42f * s, .12f * s}, {.42f * s, .17f * s}, {.34f * s, .17f * s}}, 6, kMess);
	k.lathe(Mat::Glow, c - kUp * (.27f * s), {{.30f * s, 0}, {.34f * s, .26f * s}, {.30f * s, .55f * s}}, 6, kGlut * .55f); for (int i = 0; i < 6; ++i) { const V3 d = yawDir(kTau * float(i) / 6) * (.385f * s); k.box(Mat::Brass, c + d, {.025f * s, .025f * s, .32f * s}, kMess * .9f); }
	k.lathe(Mat::Brass, c - kUp * (.05f * s), {{.80f * s, 0}, {.86f * s, .03f * s}, {.86f * s, .09f * s}, {.80f * s, .12f * s}, {.76f * s, .06f * s}, {.80f * s, 0}}, 6, kMess); for (int i = 0; i < 6; ++i) { const V3 d = yawDir(kTau * float(i) / 6); k.beam(Mat::Brass, c + d * (.40f * s), c + d * (.80f * s), .03f * s, .05f * s, kMess * .85f, 0); k.box(Mat::Glow, c + d * (.81f * s) + kUp * (.15f * s), {.05f * s, .05f * s, .07f * s}, kGlut * .5f); }
	p.lamps.push_back({k.xf.at(c), lampenfarbe(), r, kraft, false, true});
}
void wandleuchte(Kit& k, HousePlan& p, V3 at, V3 aus, float s, float r, bool innen, float kraft) {
	const Dry dry(k); const V3 c = at + aus * (.55f * s); k.beam(Mat::Iron, at + kUp * (.34f * s), c + kUp * (.34f * s), .05f * s, .06f * s, kEisen, 0); k.beam(Mat::Iron, at - kUp * (.05f * s), c + kUp * (.30f * s), .035f * s, .05f * s, kEisen, 0); k.box(Mat::Iron, at + aus * .02f + kUp * (.14f * s), {.04f, .09f * s, .30f * s}, kEisen, .01f, qYaw(yawOf(aus)));
	k.lathe(Mat::Brass, c - kUp * (.30f * s), {{0, 0}, {.17f * s, .04f * s}, {.17f * s, .08f * s}}, 6, kMess); k.lathe(Mat::Glow, c - kUp * (.22f * s), {{.11f * s, 0}, {.14f * s, .16f * s}, {.11f * s, .36f * s}}, 6, kGlut * .55f); k.lathe(Mat::Brass, c + kUp * (.13f * s), {{.17f * s, 0}, {.19f * s, .03f * s}, {.06f * s, .14f * s}, {0, .20f * s}}, 6, kMess);
	for (int i = 0; i < 6; ++i) { const V3 d = yawDir(kTau * float(i) / 6) * (.15f * s); k.box(Mat::Brass, c + d - kUp * (.04f * s), {.014f * s, .014f * s, .20f * s}, kMess * .9f); } p.lamps.push_back({k.xf.at(c), lampenfarbe(), r, kraft, !innen, innen});
}
void feuerschale(Kit& k, HousePlan& p, V3 f, float s, bool innen) {
	k.lathe(Mat::Stone, f, {{.62f * s, 0}, {.62f * s, .18f * s}, {.34f * s, .30f * s}, {.28f * s, .95f * s}, {.46f * s, 1.12f * s}}, 8, kDunkel, qYaw(kPi / 8)); const Dry dry(k); k.lathe(Mat::Brass, f + kUp * (1.05f * s), {{.30f * s, 0}, {.78f * s, .28f * s}, {.86f * s, .46f * s}, {.80f * s, .48f * s}, {.62f * s, .32f * s}}, 12, kMess); k.lathe(Mat::Glow, f + kUp * (1.36f * s), {{.70f * s, 0}, {.42f * s, .14f * s}, {0, .22f * s}}, 9, hex(0xff8a34) * .55f);
	for (int i = 0; i < 9; ++i) k.sphere(Mat::Leather, f + yawDir(float(i) * 2.4f) * (s * (.12f + .06f * float(i % 6))) + kUp * (1.46f * s), V3{.13f, .11f, .09f} * s, 5, hex(0x2c2624)); p.lamps.push_back({k.xf.at(f + kUp * (1.95f * s)), hex(0xff9a48), 11.f * s, 1.3f, !innen, innen}); p.hearths.push_back(k.xf.at(f + kUp * (1.5f * s)));
}
} // namespace aether::zwerg
