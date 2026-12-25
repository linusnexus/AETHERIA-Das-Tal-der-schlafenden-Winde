// Kleine Helfer, die sich Haltung, Loesung, Schritte und Netz der Figur teilen.
#pragma once
#include "Aether/Figure.h"
#include <cstring>

namespace aether::fig {

inline Quat E(V3 r, float s = 1) { return qYaw(r.z * s) * qPitch(r.y) * qRoll(r.x * s); }
// Glied zeigt entlang -Z, Vorderseite +X
inline Quat limbQ(V3 dir, V3 front) { const V3 Z = -norm(dir, {0, 0, -1}); V3 X = front - Z * dot(front, Z); X = norm(X, norm(cross(V3{0, 1, 0}, Z), {1, 0, 0})); return lookQuat(X, Z); }
// Zweigelenk: a, b Laengen; liefert Mittelgelenk und begrenztes Ende. soft: ab diesem Anteil der Reichweite federt das Glied aus, statt ploetzlich gerade zu stehen
inline void twoBone(V3 s, V3& t, float a, float b, V3 pole, V3& mid, float soft = 1) {
	V3 d = t - s; float L = len(d); const V3 dir = norm(d, {0, 0, -1}); const float mx = (a + b) * .998f, mn = std::fabs(a - b) + .04f; if (soft < 1) { const float k = mx * soft, r = mx - k; if (L > k) L = k + r * (1 - std::exp(-(L - k) / r)); } if (L > mx) L = mx; if (L < mn) L = mn; t = s + dir * L;
	const float ca = clampf((a * a + L * L - b * b) / (2 * a * L), -1, 1); V3 p = pole - dir * dot(pole, dir); p = norm(p, norm(cross(dir, V3{0, 1, 0}))); mid = s + dir * (a * ca) + p * (a * std::sqrt(std::max(0.f, 1 - ca * ca)));
}
inline V3 rotVec(Quat q) { if (q.w < 0) q = {-q.x, -q.y, -q.z, -q.w}; const V3 v{q.x, q.y, q.z}; const float s = len(v); return s < 1e-6f ? v * 2.f : v * (2 * std::atan2(s, q.w) / s); } // Achse mal Winkel, hoechstens pi
inline Quat rotOf(V3 v) { const float a = len(v); return a < 1e-6f ? Quat{} : Quat::axis(v * (1 / a), a); }
inline float fr(float x) { return x - std::floor(x); }

constexpr size_t kPoseN = sizeof(Pose) / sizeof(float); static_assert(sizeof(Pose) % sizeof(float) == 0);
struct PF { float f[kPoseN]; };
inline PF toF(const Pose& p) { PF r; std::memcpy(&r, &p, sizeof(Pose)); return r; }
inline Pose fromF(const PF& r) { Pose p; std::memcpy(static_cast<void*>(&p), &r, sizeof(Pose)); return p; }
inline Pose mixP(const Pose& a, const Pose& b, float k) { PF x = toF(a); const PF y = toF(b); for (size_t i = 0; i < kPoseN; ++i) x.f[i] = mix(x.f[i], y.f[i], k); return fromF(x); }
inline void curlAll(Pose& P, int i, float c, float th = -1) { for (int k = 0; k < 5; ++k) P.curl[i][k] = c; P.curl[i][4] = th < 0 ? c * .6f : th; }
Pose stand();

// Steigung an einer Stuetzstelle: glatt durch, an Umkehrpunkten null (kein Ueberschwingen)
inline float slope(float d0, float d1, float h0, float h1) { if (d0 * d1 <= 0) return 0; const float w0 = 2 * h1 + h0, w1 = h1 + 2 * h0; return (w0 + w1) / (w0 / d0 + w1 / d1); }
inline float hermite(float a, float b, float ma, float mb, float h, float u) { const float u2 = u * u, u3 = u2 * u; return a * (2 * u3 - 3 * u2 + 1) + ma * h * (u3 - 2 * u2 + u) + b * (3 * u2 - 2 * u3) + mb * h * (u3 - u2); }
// Zahlenreihe an n Stellen glatt lesen. at(i): Stelle, val(i, c): Wert c dort
template <class At, class Val> void smoothKeys(int n, float t, int count, float* out, At&& at, Val&& val) {
	int i = 0; while (i + 2 < n && t >= at(i + 1)) ++i; const float t0 = at(i), h = std::max(1e-4f, at(i + 1) - t0), u = sat((t - t0) / h); const bool l = i > 0, r = i + 2 < n; const float hl = l ? std::max(1e-4f, t0 - at(i - 1)) : 1, hr = r ? std::max(1e-4f, at(i + 2) - at(i + 1)) : 1;
	for (int c = 0; c < count; ++c) { const float a = val(i, c), b = val(i + 1, c), d = (b - a) / h; const float ma = l ? slope((a - val(i - 1, c)) / hl, d, hl, h) : 0.f, mb = r ? slope(d, (val(i + 2, c) - b) / hr, h, hr) : 0.f; out[c] = hermite(a, b, ma, mb, h, u); }
}
struct PoseKey { float t; Pose p; };
inline Pose playPose(const std::vector<PoseKey>& k, float t) { if (t <= k.front().t) return k.front().p; if (t >= k.back().t) return k.back().p; PF r; smoothKeys(int(k.size()), t, int(kPoseN), r.f, [&](int i) { return k[size_t(i)].t; }, [&](int i, int c) { float f; std::memcpy(&f, reinterpret_cast<const char*>(&k[size_t(i)].p) + size_t(c) * sizeof(float), sizeof f); return f; }); return fromF(r); }

// Ausklang einer Abweichung x0 mit Anfangstempo v0 in T Sekunden: Schwung bleibt erhalten, am Ende stehen Ort, Tempo und Beschleunigung auf null
inline float settle(float x0, float v0, float t, float T) {
	if (t >= T) return 0; if (x0 == 0 && v0 == 0) return 0; const float s = x0 < 0 ? -1.f : 1.f; x0 *= s; v0 *= s; v0 = std::min(v0, 3.f * x0 / T); if (v0 < 0) T = std::min(T, -5 * x0 / v0); if (T < 1e-4f || t >= T) return 0;
	const float T2 = T * T, a0 = std::max(0.f, (-8 * v0 * T - 20 * x0) / T2), A = -(a0 * T2 + 6 * v0 * T + 12 * x0) / (2 * T2 * T2 * T), B = (3 * a0 * T2 + 16 * v0 * T + 30 * x0) / (2 * T2 * T2), C = -(3 * a0 * T2 + 12 * v0 * T + 20 * x0) / (2 * T2 * T);
	return s * ((((A * t + B) * t + C) * t + a0 * .5f) * t * t + v0 * t + x0);
}
} // namespace aether::fig
