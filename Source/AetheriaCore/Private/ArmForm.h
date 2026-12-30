// Formen fuer Waffen: geschliffenes Blatt, Ringe, Wicklung, Quaste. Geteilt von ArmBody.cpp, ArmBodyNeu.cpp (Arten) und RelicBody.cpp (Boss-Waffen).
#pragma once
#include "Aether/Combat.h"
#include "Aether/Figure.h"
#include "Aether/Mesh.h"

namespace aether {
inline namespace armform {
const Col kSteel = hex(0xaebdc8), kEdge = hex(0xe8f0f3), kDark = hex(0x4b545d), kBrass = hex(0xd0a050), kGrip = hex(0x43301f), kOak = hex(0x6d4c30), kAsh = hex(0x9b7a52), kHorn = hex(0xd9c9a5), kStone = hex(0x5f6670), kCord = hex(0xc8402c);
struct St { V3 p, m; float a, b, t; }; // Ort, Richtung der Schneide in der Flaeche, Breite dorthin und dagegen, halbe Dicke
inline void forged(Kit& k, const std::vector<St>& s, float bevel = .4f, Col flat = kSteel, Col edge = kEdge, float backEdge = 1, Mat mat = Mat::Iron) { // geschliffenes Blatt: Schneide, Flaeche, Ruecken, je Seite mit eigener Normale
	Mesh& M = k.g[mat]; auto put = [&](V3 p, V3 n, float u, float v, Col c) { M.add({k.xf.at(p), k.xf.dir(norm(n)), u, v, c}); };
	for (float y : {-1.f, 1.f}) for (int strip = 0; strip < 3; ++strip) { const uint32_t o = uint32_t(M.v.size()); for (size_t i = 0; i < s.size(); ++i) { const St& q = s[i]; const float sh = strip == 1 ? 0.f : strip == 0 ? .8f : -.8f * backEdge; const float z0 = strip == 0 ? q.a : strip == 1 ? q.a * (1 - bevel) : -q.b * (1 - bevel), z1 = strip == 0 ? q.a * (1 - bevel) : strip == 1 ? -q.b * (1 - bevel) : -q.b; const float y0 = strip == 0 ? 0 : q.t, y1 = strip == 2 ? q.t * (1 - backEdge) : q.t; const V3 n = V3{0, y, 0} * (strip == 1 ? 1.f : .6f) + q.m * sh; const Col c = strip == 1 ? flat : strip == 2 && backEdge < .5f ? flat * .8f : edge; put(q.p + q.m * z0 + V3{0, y * y0, 0}, n, float(i) * .1f, z0 * 6, c); put(q.p + q.m * z1 + V3{0, y * y1, 0}, n, float(i) * .1f, z1 * 6, c);
			if (i) { const uint32_t a = o + uint32_t(i) * 2; if (y > 0) M.quad(a - 2, a, a + 1, a - 1); else M.quad(a - 2, a - 1, a + 1, a); } } }
}
inline std::vector<St> line(float x0, float x1, int n, float (*w)(float), float t, float back = 1) { std::vector<St> s; for (int i = 0; i <= n; ++i) { const float q = float(i) / float(n), h = w(q); s.push_back({{mix(x0, x1, q), 0, 0}, {0, 0, 1}, h, h * back, t * std::min(1.f, h / .016f)}); } return s; }
inline void ringX(Kit& k, float x, float r, float w, Mat m, Col c) { k.lathe(m, {x, 0, 0}, {{r * .96f, -w}, {r * 1.08f, -w * .5f}, {r * 1.08f, w * .5f}, {r * .96f, w}}, 16, c, lookQuat({0, 0, 1}, {1, 0, 0})); }
inline void wrap(Kit& k, float x0, float x1, float r, float turns, Mat m, Col c, float wire = .0018f) { std::vector<V3> p; const int n = int(turns * 9); for (int i = 0; i <= n; ++i) { const float t = float(i) / float(n), a = t * kTau * turns; p.push_back({mix(x0, x1, t), std::cos(a) * r, std::sin(a) * r}); } k.path(m, p, wire, 4, c); }
inline void tassel(Kit& k, V3 at, float s) { k.path(Mat::Rope, {at, at + V3{-.03f, .012f, -.02f} * s, at + V3{-.075f, .02f, -.026f} * s}, .0032f, 5, kCord); k.lathe(Mat::Rope, at + V3{-.075f, .02f, -.026f} * s, {{.004f, 0}, {.0085f, .010f}, {.011f, .06f * s}, {.0f, .066f * s}}, 8, kCord, lookQuat({0, 0, 1}, {-1, 0, 0})); }
inline V3 crescent(float t, float R, float sweepA) { const float a = t * sweepA; return {std::cos(a) * R, 0, std::sin(a) * R}; }
inline void wing(Kit& k, V3 at, V3 out, float L, float r, int feathers) { std::vector<V3> p; for (int i = 0; i <= 7; ++i) { const float t = float(i) / 7; p.push_back(at + out * (L * t) + V3{L * .5f * t * t, 0, 0}); } k.path(Mat::Brass, p, r, 8, kBrass, r * .4f); for (int i = 0; i < feathers; ++i) { const V3 q = p[size_t(2 + i)]; k.path(Mat::Brass, {q, q + V3{L * .2f, 0, 0} + out * (L * .08f), q + V3{L * .34f, 0, 0} + out * (L * .26f)}, r * .45f, 6, kBrass, r * .15f); } }
} // namespace armform
} // namespace aether
