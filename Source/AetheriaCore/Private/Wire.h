// Bytes fuer das Netz schreiben und lesen. Fuer Net.cpp und die schnellen Meldungen der Module.
#pragma once
#include "Aether/Math.h"
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>

namespace aether::wire {
constexpr float kSpan = 1300.f; // Reichweite der Orte im Paket: das ganze Land, auf 4 cm genau
// Der Spiegel (-1250) und die Leere (-2100) liegen tiefer, als ein Paket reicht. Unter Umbrael (-600) ist es leer, dorthin werden ihre beiden Hoehenfenster gefaltet: die alte Welt bleibt auf 4 cm genau
constexpr float kFaltS = 475.f, kFaltL = 975.f; inline bool imSpiegel(float z) { return z > -1424.f && z < -1076.f; } inline bool inLeere(float z) { return z > -2274.f && z < -1926.f; }
inline float falte(float z) { return z > -601.f ? std::max(z, -599.f) : z > -1500.f ? clampf(z, -1424.5f, -1075.5f) + kFaltS : clampf(z, -2274.5f, -1925.5f) + kFaltL; }
inline float glatt(float z) { return z > -600.f ? z : z > -950.f ? z - kFaltS : z - kFaltL; }
struct Out {
	std::string b; template <class T> Out& raw(T v) { char t[sizeof(T)]; std::memcpy(t, &v, sizeof(T)); b.append(t, sizeof(T)); return *this; }
	Out& u8(int v) { return raw(uint8_t(v)); } Out& u16(int v) { return raw(uint16_t(v)); } Out& f(float v) { return raw(v); } Out& d(double v) { return raw(v); } Out& v(V3 p) { return f(p.x).f(p.y).f(p.z); }
	Out& q(float v, float range) { return raw(int16_t(std::lround(clampf(v / range, -1, 1) * 32767.f))); } Out& qv(V3 p, float range) { return q(p.x, range).q(p.y, range).q(range == kSpan ? falte(p.z) : p.z, range); }
	Out& q8(float v, float range) { return raw(int8_t(std::lround(clampf(v / range, -1, 1) * 127.f))); }
	Out& s(const std::string& t) { const size_t n = std::min<size_t>(t.size(), 4000); u16(int(n)); b.append(t, 0, n); return *this; }
};
struct In { // liest nie ueber das Ende hinaus und laesst nur endliche Zahlen durch
	const std::string& b; size_t i = 0; bool ok = true; template <class T> T raw() { T v{}; if (!ok || i + sizeof(T) > b.size()) { ok = false; return v; } std::memcpy(&v, b.data() + i, sizeof(T)); i += sizeof(T); return v; }
	int u8() { return raw<uint8_t>(); } int u16() { return raw<uint16_t>(); } float f() { const float v = raw<float>(); if (!std::isfinite(v)) { ok = false; return 0; } return v; } double d() { const double v = raw<double>(); if (!std::isfinite(v)) { ok = false; return 0; } return v; } V3 v() { const float x = f(), y = f(), z = f(); return {x, y, z}; }
	float q(float range) { return float(raw<int16_t>()) / 32767.f * range; } V3 qv(float r) { const float x = q(r), y = q(r), z = q(r); return {x, y, r == kSpan ? glatt(z) : z}; } std::string s() { const size_t n = size_t(u16()); if (!ok || i + n > b.size()) { ok = false; return {}; } i += n; return b.substr(i - n, n); }
	float q8(float range) { return float(raw<int8_t>()) / 127.f * range; }
	bool end() const { return ok && i == b.size(); }
};
bool inWorld(V3 p); // Net.cpp: Grenzen der Welt, wie sie das Netz glaubt
} // namespace aether::wire
