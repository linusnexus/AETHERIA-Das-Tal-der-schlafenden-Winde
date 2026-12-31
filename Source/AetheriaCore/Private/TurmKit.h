// Bausteine des Turms der Winde, aussen (TurmAussen.cpp) und innen (TurmBau.cpp): Ringstuecke, Zahnraeder, Bogenfelder
#pragma once
#include "Arch.h"

namespace aether::turmkit {
struct Ton { Mat wand, sims; Col w0, w1, zier, holz, boden0, boden1; Mat bodenM; };
inline V3 pol(float r, float a, float z = 0) { return {std::cos(a) * r, std::sin(a) * r, z}; }

// Ringstueck mit gebrochener Kante: Platten im Boden, Simse, Kraenze
inline void stueck(Kit& k, Mat m, float r0, float r1, float a, float h, float z, float dick, Col c, float fase = .05f) {
	const int n = std::max(1, int(std::ceil(h * 2 * r1 / 1.6f))); const float f = std::min(fase, dick * .4f), z1 = z - f, z2 = z - dick; const float i0 = r0 + f, i1 = r1 - f, hi = h - f / std::max(1.f, (r0 + r1) * .5f);
	for (int i = 0; i < n; ++i) { const float t0 = float(i) / float(n) * 2 - 1, t1 = float(i + 1) / float(n) * 2 - 1, A = a + hi * t0, B = a + hi * t1, A2 = a + h * t0, B2 = a + h * t1; k.quad(m, pol(i0, A, z), pol(i1, A, z), pol(i1, B, z), pol(i0, B, z), c);
		k.quad(m, pol(i1, A, z), pol(r1, A2, z1), pol(r1, B2, z1), pol(i1, B, z), c * 1.12f); k.quad(m, pol(r1, A2, z1), pol(r1, A2, z2), pol(r1, B2, z2), pol(r1, B2, z1), c * .8f); if (r0 > .2f) { k.quad(m, pol(i0, B, z), pol(r0, B2, z1), pol(r0, A2, z1), pol(i0, A, z), c * 1.12f); k.quad(m, pol(r0, B2, z1), pol(r0, B2, z2), pol(r0, A2, z2), pol(r0, A2, z1), c * .7f); } k.quad(m, pol(r0, B2, z2), pol(r1, B2, z2), pol(r1, A2, z2), pol(r0, A2, z2), c * .55f); }
	for (float s : {-1.f, 1.f}) { const float A = a + h * s, A1 = a + hi * s; if (s < 0) { k.quad(m, pol(r0, A, z2), pol(r1, A, z2), pol(r1, A, z1), pol(r0, A, z1), c * .75f); k.quad(m, pol(r0, A, z1), pol(r1, A, z1), pol(i1, A1, z), pol(i0, A1, z), c * 1.1f); } else { k.quad(m, pol(r1, A, z2), pol(r0, A, z2), pol(r0, A, z1), pol(r1, A, z1), c * .75f); k.quad(m, pol(r1, A, z1), pol(r0, A, z1), pol(i0, A1, z), pol(i1, A1, z), c * 1.1f); } }
}
inline void rad(Kit& k, V3 c, Quat q, float R, float dick, int zaehne, Mat m, Col col, int speichen = 6) { // Zahnrad, Achse z
	const float r0 = R * .80f, d = dick * .5f, b = std::min(.06f, d * .4f); k.lathe(m, c, {{r0, -d}, {r0 + b, -d - .001f}, {R - b, -d}, {R, -d + b}, {R, d - b}, {R - b, d}, {r0 + b, d}, {r0, d - .001f}, {r0, -d}}, std::max(20, zaehne), col, q); k.lathe(m, c, {{0, -d * 1.5f}, {R * .17f, -d * 1.5f}, {R * .19f, -d}, {R * .19f, d}, {R * .17f, d * 1.5f}, {R * .06f, d * 1.7f}, {0, d * 1.7f}}, 16, col * 1.08f, q);
	for (int i = 0; i < speichen; ++i) { const float a = kTau * float(i) / float(speichen); k.box(m, c + rot(q, pol(R * .49f, a)), {R * .34f, R * .05f, d * .7f}, col * .92f, .03f, q * qYaw(a)); } const float zh = kPi * R / float(zaehne) * .52f, zl = std::max(.14f, zh * .9f); for (int i = 0; i < zaehne; ++i) { const float a = kTau * float(i) / float(zaehne); k.box(m, c + rot(q, pol(R + zl * .75f, a)), {zl, zh, d * .92f}, col, zh * .35f, q * qYaw(a)); }
}
// Bogenfeld: halbe Breite b, Kaempfer bei zs, Halbkreis darueber, bis H aufgefuellt. Rahmen des Feldes: +x hinaus, y laengs
inline void bogen(Kit& k, const Ton& T, float w, float b, float zb, float zs, float H, float tief, Col c, Col zier) {
	const int n = 14; for (float s : {-1.f, 1.f}) { const float m = (w + b) * .5f; k.box(T.wand, {0, s * m, (zb + zs) * .5f}, {tief, (w - b) * .5f, (zs - zb) * .5f}, k.vary(c, .05f), .03f); k.box(T.sims, {-.06f, s * (b + .22f), zs - .02f}, {tief + .16f, .42f, .16f}, k.vary(zier, .05f), .04f); }
	for (int i = 0; i < n; ++i) { const float a0 = kPi * float(i) / n, a1 = kPi * float(i + 1) / n; const V2 p{b * std::cos(a0), zs + b * std::sin(a0)}, q{b * std::cos(a1), zs + b * std::sin(a1)}; const auto rand = [&](float a) { const float C = std::cos(a), S = std::sin(a), t = std::min(w / std::max(1e-4f, std::fabs(C)), (H - zs) / std::max(1e-4f, S)); return V2{C * t, zs + S * t}; }; const V2 u0 = rand(a0), u1 = rand(a1); const Col f = k.vary(c, .05f); if ((std::fabs(u0.x) > w - .001f) != (std::fabs(u1.x) > w - .001f)) { const float e = u0.x > 0 ? w : -w; const V3 A{-tief, u0.x, u0.y}, B{-tief, u1.x, u1.y}, E{-tief, e, H}, x{2 * tief, 0, 0}; k.quad(T.wand, A, B, E, E, f); k.quad(T.wand, B + x, A + x, E + x, E + x, f); } // Zwickel bis in die Ecke
		k.quad(T.wand, {-tief, p.x, p.y}, {-tief, q.x, q.y}, {-tief, u1.x, u1.y}, {-tief, u0.x, u0.y}, f); k.quad(T.wand, {tief, q.x, q.y}, {tief, p.x, p.y}, {tief, u0.x, u0.y}, {tief, u1.x, u1.y}, f); k.quad(T.wand, {-tief, p.x, p.y}, {tief, p.x, p.y}, {tief, q.x, q.y}, {-tief, q.x, q.y}, f * .8f);
		const float am = (a0 + a1) * .5f; k.box(T.sims, {-tief - .02f, std::cos(am) * (b + .24f), zs + std::sin(am) * (b + .24f)}, {.12f, .24f, kPi * (b + .24f) / float(n) * .5f - .012f}, k.vary(i == n / 2 || i == n / 2 - 1 ? zier * 1.12f : zier, .06f), .03f, Quat::axis({1, 0, 0}, am)); }
}
} // namespace aether::turmkit
