// AETHERIA Kern-Mathematik. Einheiten: Meter, Sekunden, Radiant.
// Achsen wie Unreal: +X vorwaerts, +Y rechts, +Z oben (linkshaendig).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#ifdef AETHERIACORE_API
#include "HAL/Platform.h" // nur in Unreal: das Baumakro steht fuer DLLEXPORT oder DLLIMPORT, die erst hier erklaert sind
#else
#define AETHERIACORE_API
#endif

namespace aether {

constexpr float kPi = 3.14159265358979f;
constexpr float kTau = 6.28318530717959f;

inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
inline float sat(float v) { return clampf(v, 0.f, 1.f); }
inline float mix(float a, float b, float t) { return a + (b - a) * t; }
inline float smooth(float a, float b, float x) { const float t = sat((x - a) / (b - a)); return t * t * (3.f - 2.f * t); }
inline float sqr(float v) { return v * v; }
inline float damp(float a, float b, float lambda, float dt) { return mix(a, b, 1.f - std::exp(-lambda * dt)); }
inline float wrapPi(float a) { a = std::fmod(a + kPi, kTau); if (a < 0) a += kTau; return a - kPi; }
inline float rad(float deg) { return deg * (kPi / 180.f); }
// Glocke mit weichem Ein- und Ausklang: 0 -> 1 (bei peak) -> 0
inline float bump(float x, float a, float peak, float b) { return x < peak ? smooth(a, peak, x) : 1.f - smooth(peak, b, x); }

struct V2 { float x = 0, y = 0; };
inline V2 operator+(V2 a, V2 b) { return {a.x + b.x, a.y + b.y}; }
inline V2 operator-(V2 a, V2 b) { return {a.x - b.x, a.y - b.y}; }
inline V2 operator*(V2 a, float s) { return {a.x * s, a.y * s}; }
inline float dot(V2 a, V2 b) { return a.x * b.x + a.y * b.y; }
inline float len(V2 a) { return std::sqrt(dot(a, a)); }
inline V2 mix(V2 a, V2 b, float t) { return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t}; }

struct V3 {
	float x = 0, y = 0, z = 0;
	V3() = default;
	constexpr V3(float X, float Y, float Z) : x(X), y(Y), z(Z) {}
	V3& operator+=(V3 b) { x += b.x; y += b.y; z += b.z; return *this; }
	V3& operator-=(V3 b) { x -= b.x; y -= b.y; z -= b.z; return *this; }
	V3& operator*=(float s) { x *= s; y *= s; z *= s; return *this; }
	V2 xy() const { return {x, y}; }
};
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator-(V3 a) { return {-a.x, -a.y, -a.z}; }
inline V3 operator*(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline V3 operator*(float s, V3 a) { return a * s; }
inline V3 operator*(V3 a, V3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float len2(V3 a) { return dot(a, a); }
inline float len(V3 a) { return std::sqrt(dot(a, a)); }
inline V3 norm(V3 a, V3 fallback = {0, 0, 1}) { const float l = len(a); return l > 1e-7f ? a * (1.f / l) : fallback; }
inline V3 mix(V3 a, V3 b, float t) { return a + (b - a) * t; }
inline V3 damp(V3 a, V3 b, float lambda, float dt) { return mix(a, b, 1.f - std::exp(-lambda * dt)); }
inline V3 flat(V3 a) { return {a.x, a.y, 0}; }
inline float dist(V3 a, V3 b) { return len(a - b); }
inline float distXY(V3 a, V3 b) { return len(flat(a - b)); }
inline V3 vmin(V3 a, V3 b) { return {std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)}; }
inline V3 vmax(V3 a, V3 b) { return {std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)}; }
inline V3 clampLen(V3 a, float m) { const float l = len(a); return l > m ? a * (m / l) : a; }
inline V3 yawDir(float yaw) { return {std::cos(yaw), std::sin(yaw), 0}; }
inline float yawOf(V3 d) { return std::atan2(d.y, d.x); }

struct Quat {
	float x = 0, y = 0, z = 0, w = 1;
	static Quat axis(V3 a, float ang) { a = norm(a); const float s = std::sin(ang * .5f); return {a.x * s, a.y * s, a.z * s, std::cos(ang * .5f)}; }
	// Kuerzeste Drehung von a nach b (beide normiert)
	static Quat between(V3 a, V3 b) {
		const float d = dot(a, b);
		if (d < -0.9999f) { V3 ax = cross({1, 0, 0}, a); if (len2(ax) < 1e-5f) ax = cross({0, 1, 0}, a); return axis(ax, kPi); }
		const V3 c = cross(a, b); Quat q{c.x, c.y, c.z, 1.f + d}; return q.normalized();
	}
	Quat normalized() const { const float l = std::sqrt(x * x + y * y + z * z + w * w); return l > 1e-9f ? Quat{x / l, y / l, z / l, w / l} : Quat{}; }
	Quat inv() const { return {-x, -y, -z, w}; }
};
inline Quat operator*(Quat a, Quat b) {
	return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
	        a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
inline V3 rot(Quat q, V3 v) { const V3 u{q.x, q.y, q.z}; const V3 t = cross(u, v) * 2.f; return v + t * q.w + cross(u, t); }
inline Quat slerp(Quat a, Quat b, float t) {
	float d = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
	if (d < 0) { b = {-b.x, -b.y, -b.z, -b.w}; d = -d; }
	float s0 = 1 - t, s1 = t;
	if (d < 0.9995f) { const float th = std::acos(d), s = std::sin(th); s0 = std::sin((1 - t) * th) / s; s1 = std::sin(t * th) / s; }
	return Quat{a.x * s0 + b.x * s1, a.y * s0 + b.y * s1, a.z * s0 + b.z * s1, a.w * s0 + b.w * s1}.normalized();
}
// Algebraische Drehungen um die Achsen (rechte-Hand-Formel): yaw dreht +X nach +Y.
inline Quat qYaw(float a) { return Quat::axis({0, 0, 1}, a); }
// pitch > 0: +X kippt nach oben (+Z)
inline Quat qPitch(float a) { return Quat::axis({0, 1, 0}, -a); }
// roll > 0: rechte Seite (+Y) kippt nach unten
inline Quat qRoll(float a) { return Quat::axis({1, 0, 0}, -a); }
// Drehung, deren +X nach f und deren +Z moeglichst nach up zeigt
inline Quat lookQuat(V3 f, V3 up = {0, 0, 1}) {
	const V3 X = norm(f, {1, 0, 0}); V3 Y = cross(up, X); if (len2(Y) < 1e-6f) Y = cross({1, 0, 0}, X); if (len2(Y) < 1e-6f) Y = {0, 1, 0}; Y = norm(Y); const V3 Z = cross(X, Y);
	const float m00 = X.x, m10 = X.y, m20 = X.z, m01 = Y.x, m11 = Y.y, m21 = Y.z, m02 = Z.x, m12 = Z.y, m22 = Z.z;
	const float tr = m00 + m11 + m22; Quat q;
	if (tr > 0) { const float s = std::sqrt(tr + 1.f) * 2; q = {(m21 - m12) / s, (m02 - m20) / s, (m10 - m01) / s, .25f * s}; }
	else if (m00 > m11 && m00 > m22) { const float s = std::sqrt(1.f + m00 - m11 - m22) * 2; q = {.25f * s, (m01 + m10) / s, (m02 + m20) / s, (m21 - m12) / s}; }
	else if (m11 > m22) { const float s = std::sqrt(1.f + m11 - m00 - m22) * 2; q = {(m01 + m10) / s, .25f * s, (m12 + m21) / s, (m02 - m20) / s}; }
	else { const float s = std::sqrt(1.f + m22 - m00 - m11) * 2; q = {(m02 + m20) / s, (m12 + m21) / s, .25f * s, (m10 - m01) / s}; }
	return q.normalized();
}

struct Xf { // starre Transformation
	V3 p; Quat q;
	V3 at(V3 l) const { return p + rot(q, l); }
	V3 dir(V3 l) const { return rot(q, l); }
	V3 toLocal(V3 w) const { return rot(q.inv(), w - p); }
};
inline Xf operator*(const Xf& a, const Xf& b) { return {a.at(b.p), (a.q * b.q).normalized()}; }

struct Col { float r = 1, g = 1, b = 1, a = 1; };
inline Col operator*(Col c, float s) { return {c.r * s, c.g * s, c.b * s, c.a}; }
inline Col mix(Col a, Col b, float t) { return {mix(a.r, b.r, t), mix(a.g, b.g, t), mix(a.b, b.b, t), mix(a.a, b.a, t)}; }
// sRGB-Hexwert nach linear
inline Col hex(uint32_t h, float a = 1.f) {
	auto f = [](uint32_t c) { const float v = float(c) / 255.f; return v <= .04045f ? v / 12.92f : std::pow((v + .055f) / 1.055f, 2.4f); };
	return {f((h >> 16) & 255), f((h >> 8) & 255), f(h & 255), a};
}

struct Rng {
	uint32_t s;
	explicit Rng(uint32_t seed = 1) : s(seed * 2654435761u + 1013904223u) {}
	uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
	float f() { return float(next() >> 8) * (1.f / 16777216.f); }
	float range(float a, float b) { return a + (b - a) * f(); }
};

inline float hash2(int x, int y, uint32_t seed = 0) {
	uint32_t h = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u + seed * 2246822519u;
	h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; return float(h & 0xffffffu) / 16777216.f;
}
// Ecken einer Zelle des Rauschens: ab ist x * 374761393 + y * 668265263 + seed * 2246822519, dieselbe Rechnung wie hash2, nur vier auf einmal
inline float vcell(uint32_t ab, float u, float v) {
#if defined(__GNUC__) || defined(__clang__)
	typedef uint32_t U4 __attribute__((vector_size(16))); typedef int32_t I4 __attribute__((vector_size(16))); typedef float F4 __attribute__((vector_size(16)));
	U4 h = U4{ab, ab + 374761393u, ab + 668265263u, ab + 1043026656u}; h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; const F4 e = __builtin_convertvector((I4)(h & 0xffffffu), F4) * (1.f / 16777216.f);
	return mix(mix(e[0], e[1], u), mix(e[2], e[3], u), v);
#else
	const auto e = [&](uint32_t h) { h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; return float(h & 0xffffffu) / 16777216.f; };
	return mix(mix(e(ab), e(ab + 374761393u), u), mix(e(ab + 668265263u), e(ab + 1043026656u), u), v);
#endif
}
inline float vnoise(float x, float y, uint32_t seed = 0) { // [0,1]
	const float fx = std::floor(x), fy = std::floor(y); const int ix = int(fx), iy = int(fy);
	float u = x - fx, v = y - fy; u = u * u * u * (u * (u * 6 - 15) + 10); v = v * v * v * (v * (v * 6 - 15) + 10);
	return vcell(uint32_t(ix) * 374761393u + uint32_t(iy) * 668265263u + seed * 2246822519u, u, v);
}
inline float fbm(float x, float y, int oct, uint32_t seed = 0) { // [-1,1]
	float a = .5f, s = 0, n = 0;
	for (int i = 0; i < oct; ++i) { s += a * (vnoise(x, y, seed + uint32_t(i)) * 2 - 1); n += a; a *= .5f; const float t = x * 1.62f - y * 1.18f; y = x * 1.18f + y * 1.62f; x = t; }
	return s / n;
}
inline float vnoise3(V3 p, uint32_t seed = 0) {
	const float fz = std::floor(p.z); const int iz = int(fz); float w = p.z - fz; w = w * w * (3 - 2 * w);
	const float fx = std::floor(p.x), fy = std::floor(p.y); const int ix = int(fx), iy = int(fy); float u = p.x - fx, v = p.y - fy; u = u * u * u * (u * (u * 6 - 15) + 10); v = v * v * v * (v * (v * 6 - 15) + 10); // beide Lagen teilen den Grundriss
	const uint32_t ab = uint32_t(ix) * 374761393u + uint32_t(iy) * 668265263u; return mix(vcell(ab + (seed + uint32_t(iz) * 7919u) * 2246822519u, u, v), vcell(ab + (seed + uint32_t(iz + 1) * 7919u) * 2246822519u, u, v), w);
}

inline V3 catmull(V3 a, V3 b, V3 c, V3 d, float t) {
	const float t2 = t * t, t3 = t2 * t;
	return 0.5f * ((2.f * b) + (c - a) * t + (2.f * a - 5.f * b + 4.f * c - d) * t2 + (3.f * b - a - 3.f * c + d) * t3);
}

// Gedaempfte Feder (kritisch oder unterkritisch), implizit integriert und damit bildratenstabil
struct Spring {
	float x = 0, v = 0;
	void step(float target, float freq, float zeta, float dt) {
		const float w = kTau * freq, f = 1 + 2 * dt * zeta * w, oo = w * w, h = dt * oo, hh = dt * h, det = 1.f / (f + hh);
		const float nx = (f * x + dt * v + hh * target) * det, nv = (v + h * (target - x)) * det; x = nx; v = nv;
	}
};
struct Spring3 {
	V3 x, v;
	void step(V3 target, float freq, float zeta, float dt) {
		const float w = kTau * freq, f = 1 + 2 * dt * zeta * w, oo = w * w, h = dt * oo, hh = dt * h, det = 1.f / (f + hh);
		const V3 nx = (x * f + v * dt + target * hh) * det, nv = (v + (target - x) * h) * det; x = nx; v = nv;
	}
};

} // namespace aether
