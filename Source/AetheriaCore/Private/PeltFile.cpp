// Haeute auf Vorrat. Das Verschmelzen der Muskeln (growPelt) kostet je Koerper bis zu einer Sekunde. Beim Bau der Browserfassung wird jede Haut einmal gezogen und gepackt,
// im Spiel schlaegt growPelt hier zuerst nach. Spalten statt Zeilen, Unterschiede statt Werte: so bleibt nach dem Packen wenig uebrig.
// Schluessel ist der Koerperbau selbst samt Stichproben von Farbe und Strich. Aendert sich eine Zahl im Bau, passt der Vorrat nicht mehr und die Haut waechst wie bisher.
#include "Aether/Larder.h"
#include "Aether/Pelt.h"
#include <algorithm>
#include <cstring>
#include <map>
#include <mutex>

namespace aether {
namespace {
constexpr uint32_t kMagic = 0x31545041; // "APT1"
struct Shelf { std::mutex lock; bool keep = false, once = false; std::map<uint64_t, std::string> all; bool any() const { return keep || !all.empty(); } };
Shelf& shelf() { static Shelf s; return s; }

struct Hash { uint64_t h = 14695981039346656037ull; void raw(const void* p, size_t n) { const auto* b = static_cast<const uint8_t*>(p); for (size_t i = 0; i < n; ++i) h = (h ^ b[i]) * 1099511628211ull; } void f(float x) { x += 0.f; raw(&x, 4); } void i(int x) { raw(&x, 4); } void v(V3 p) { f(p.x); f(p.y); f(p.z); } };

struct Out {
	std::string b; void u8(uint32_t x) { b.push_back(char(uint8_t(x))); } void u32(uint32_t x) { for (int k = 0; k < 4; ++k) u8(x >> (8 * k)); } void f(float x) { uint32_t q; std::memcpy(&q, &x, 4); u32(q); }
	// eine Spalte Gleitkommazahlen: Grenzen, dann gerundet auf 8 oder 16 Bit
	template<class G> void col(size_t n, int bytes, G&& at) {
		float lo = 1e30f, hi = -1e30f; for (size_t i = 0; i < n; ++i) { const float x = at(i); lo = std::min(lo, x); hi = std::max(hi, x); } if (!n) lo = hi = 0; f(lo); f(hi); if (!(hi > lo)) return; // ueberall gleich
		const float top = bytes == 1 ? 255.f : 65535.f, k = top / (hi - lo); std::vector<uint32_t> q(n); for (size_t i = 0; i < n; ++i) q[i] = uint32_t(std::clamp((at(i) - lo) * k + .5f, 0.f, top));
		for (int part = bytes - 1; part >= 0; --part) { uint32_t was = 0; for (size_t i = 0; i < n; ++i) { const uint32_t d = (q[i] - was) & (bytes == 1 ? 255u : 65535u); u8(d >> (8 * part)); was = q[i]; } }
	}
	template<class G> void whole(size_t n, int bytes, G&& at) { for (int part = bytes - 1; part >= 0; --part) { uint32_t was = 0; for (size_t i = 0; i < n; ++i) { const uint32_t x = at(i), d = x - was, z = d << 1 ^ (d >> 31 ? 0xffffffffu : 0u); u8(z >> (8 * part)); was = x; } } } // ganze Zahlen, Vorzeichen im letzten Bit
};
struct In {
	const uint8_t* p; const uint8_t* e; bool ok = true; uint32_t u8() { if (p >= e) { ok = false; return 0; } return *p++; } uint32_t u32() { uint32_t x = 0; for (int k = 0; k < 4; ++k) x |= u8() << (8 * k); return x; } float f() { const uint32_t q = u32(); float x; std::memcpy(&x, &q, 4); return x; }
	template<class S> void col(size_t n, int bytes, S&& set) {
		const float lo = f(), hi = f(); if (!(hi > lo)) { for (size_t i = 0; i < n; ++i) set(i, lo); return; } if (size_t(e - p) < n * size_t(bytes)) { ok = false; return; }
		const float k = (hi - lo) / (bytes == 1 ? 255.f : 65535.f); uint32_t was = 0; for (size_t i = 0; i < n; ++i) { was = bytes == 1 ? (was + p[i]) & 255u : (was + (uint32_t(p[i]) << 8 | p[n + i])) & 65535u; set(i, lo + float(was) * k); } p += n * size_t(bytes);
	}
	template<class S> void whole(size_t n, int bytes, S&& set) { if (size_t(e - p) < n * size_t(bytes)) { ok = false; return; } uint32_t was = 0; for (size_t i = 0; i < n; ++i) { uint32_t z = 0; for (int k = 0; k < bytes; ++k) z = z << 8 | p[n * size_t(k) + i]; was += z >> 1 ^ (z & 1 ? 0xffffffffu : 0u); set(i, was); } p += n * size_t(bytes); }
};
float dark(float x) { return std::sqrt(std::max(0.f, x)); }                   // Farbe als Wurzel, damit dunkle Toene fein bleiben
float* xyz(V3& v, int k) { return k == 0 ? &v.x : k == 1 ? &v.y : &v.z; } float xyz(const V3& v, int k) { return k == 0 ? v.x : k == 1 ? v.y : v.z; }
float* rgba(Col& c, int k) { return k == 0 ? &c.r : k == 1 ? &c.g : k == 2 ? &c.b : &c.a; } float rgba(const Col& c, int k) { return k == 0 ? c.r : k == 1 ? c.g : k == 2 ? c.b : c.a; }

template<class T> void putBones(Out& o, const std::vector<T>& a) { for (int k = 0; k < 4; ++k) o.whole(a.size(), 2, [&](size_t i) { return uint32_t(a[i].b.b[k]); }); for (int k = 1; k < 4; ++k) o.col(a.size(), 1, [&](size_t i) { return a[i].b.w[k]; }); }
template<class T> void getBones(In& q, std::vector<T>& a) { for (int k = 0; k < 4; ++k) q.whole(a.size(), 2, [&](size_t i, uint32_t x) { a[i].b.b[k] = uint8_t(x); }); for (int k = 1; k < 4; ++k) q.col(a.size(), 1, [&](size_t i, float x) { a[i].b.w[k] = x < 1.f / 400 ? 0 : x; }); for (T& t : a) t.b.w[0] = std::max(0.f, 1 - t.b.w[1] - t.b.w[2] - t.b.w[3]); }

std::string pack(const Pelt& P) {
	Out o; for (const Pelt::Stage& s : P.lod) {
		const auto& v = s.v; o.u32(uint32_t(v.size())); o.u32(uint32_t(s.i.size())); o.whole(s.i.size(), 3, [&](size_t i) { return s.i[i]; }); for (int k = 0; k < 3; ++k) o.col(v.size(), 2, [&](size_t i) { return xyz(v[i].p, k); }); for (int k = 0; k < 3; ++k) o.col(v.size(), 1, [&](size_t i) { return xyz(v[i].n, k); });
		putBones(o, v); o.col(v.size(), 2, [&](size_t i) { return v[i].u; }); o.col(v.size(), 2, [&](size_t i) { return v[i].v; }); for (int k = 0; k < 4; ++k) o.col(v.size(), 1, [&](size_t i) { return dark(rgba(v[i].c, k)); }); }
	const auto& t = P.tufts; o.u32(uint32_t(t.size())); for (int k = 0; k < 3; ++k) o.col(t.size(), 2, [&](size_t i) { return xyz(t[i].p, k); }); for (int k = 0; k < 3; ++k) { o.col(t.size(), 1, [&](size_t i) { return xyz(t[i].n, k); }); o.col(t.size(), 1, [&](size_t i) { return xyz(t[i].f, k); }); o.col(t.size(), 1, [&](size_t i) { return xyz(t[i].s, k); }); }
	putBones(o, t); o.col(t.size(), 1, [&](size_t i) { return t[i].len; }); o.col(t.size(), 1, [&](size_t i) { return t[i].wide; }); o.col(t.size(), 1, [&](size_t i) { return t[i].lift; }); for (int k = 0; k < 4; ++k) { o.col(t.size(), 1, [&](size_t i) { return dark(rgba(t[i].root, k)); }); o.col(t.size(), 1, [&](size_t i) { return dark(rgba(t[i].tip, k)); }); } for (const Tuft& q : t) o.u8(q.seed);
	return o.b;
}
bool unpack(const std::string& s, Pelt& P) {
	In q{reinterpret_cast<const uint8_t*>(s.data()), reinterpret_cast<const uint8_t*>(s.data()) + s.size()}; constexpr uint32_t most = 1u << 22;
	for (Pelt::Stage& g : P.lod) {
		const uint32_t nv = q.u32(), ni = q.u32(); if (!q.ok || nv > most || ni > most * 3) return false; g.v.resize(nv); g.i.resize(ni); auto& v = g.v; q.whole(ni, 3, [&](size_t i, uint32_t x) { g.i[i] = x & 0xffffffu; }); for (int k = 0; k < 3; ++k) q.col(nv, 2, [&](size_t i, float x) { *xyz(v[i].p, k) = x; }); for (int k = 0; k < 3; ++k) q.col(nv, 1, [&](size_t i, float x) { *xyz(v[i].n, k) = x; });
		getBones(q, v); q.col(nv, 2, [&](size_t i, float x) { v[i].u = x; }); q.col(nv, 2, [&](size_t i, float x) { v[i].v = x; }); for (int k = 0; k < 4; ++k) q.col(nv, 1, [&](size_t i, float x) { *rgba(v[i].c, k) = x * x; }); if (!q.ok) return false; for (PeltV& a : v) a.n = norm(a.n); for (const uint32_t i : g.i) if (i >= nv) return false;
	}
	const uint32_t n = q.u32(); if (!q.ok || n > most) return false; auto& t = P.tufts; t.resize(n); for (int k = 0; k < 3; ++k) q.col(n, 2, [&](size_t i, float x) { *xyz(t[i].p, k) = x; }); for (int k = 0; k < 3; ++k) { q.col(n, 1, [&](size_t i, float x) { *xyz(t[i].n, k) = x; }); q.col(n, 1, [&](size_t i, float x) { *xyz(t[i].f, k) = x; }); q.col(n, 1, [&](size_t i, float x) { *xyz(t[i].s, k) = x; }); }
	getBones(q, t); q.col(n, 1, [&](size_t i, float x) { t[i].len = x; }); q.col(n, 1, [&](size_t i, float x) { t[i].wide = x; }); q.col(n, 1, [&](size_t i, float x) { t[i].lift = x; }); for (int k = 0; k < 4; ++k) { q.col(n, 1, [&](size_t i, float x) { *rgba(t[i].root, k) = x * x; }); q.col(n, 1, [&](size_t i, float x) { *rgba(t[i].tip, k) = x * x; }); } for (Tuft& a : t) { a.seed = uint8_t(q.u8()); a.n = norm(a.n); a.f = norm(a.f); a.s = norm(a.s); }
	return q.ok;
}
} // namespace

uint64_t peltKey(const Anatomy& a) {
	Hash h; h.i(int(a.joint.size())); for (V3 j : a.joint) h.v(j); h.i(int(a.m.size())); for (const Muscle& m : a.m) { h.i(m.bone); h.v(m.a); h.v(m.b); for (float x : {m.ra, m.rb, m.flat, m.k, m.soft}) h.f(x); h.i(m.cut); } h.f(a.cell); h.f(a.fine); h.v(a.fineLo); h.v(a.fineHi); h.f(a.seam); for (int x : a.tri) h.i(x); h.i(a.tufts);
	for (const Muscle& m : a.m) for (const V3 n : {V3{0, 0, 1}, V3{0, .8f, -.6f}}) { const PeltSpot s{m.a + n * m.ra, n, m.bone}; if (a.paint) { const Col c = a.paint(s); for (int k = 0; k < 4; ++k) h.f(rgba(c, k)); } if (a.groom) { const PeltLook g = a.groom(s); h.v(g.flow); for (float x : {g.len, g.wide, g.dense, g.lift}) h.f(x); h.i(g.glow); } } return h.h;
}
bool peltAsk(const Anatomy& a, Pelt& out) { Shelf& s = shelf(); std::string d; { std::lock_guard<std::mutex> l(s.lock); if (s.all.empty()) return false; const auto i = s.all.find(peltKey(a)); if (i == s.all.end()) return false; if (s.once) { d = std::move(i->second); s.all.erase(i); } else d = i->second; } Pelt P; if (!unpack(d, P)) return false; P.joint = a.joint; P.m = a.m; out = std::move(P); return true; }
void peltGive(const Anatomy& a, const Pelt& p) { Shelf& s = shelf(); { std::lock_guard<std::mutex> l(s.lock); if (!s.keep) return; } std::string d = pack(p); const uint64_t k = peltKey(a); std::lock_guard<std::mutex> l(s.lock); s.all[k] = std::move(d); }
void peltOnce(bool on) { std::lock_guard<std::mutex> l(shelf().lock); shelf().once = on; }
size_t peltBytes() { Shelf& s = shelf(); std::lock_guard<std::mutex> l(s.lock); size_t n = 0; for (const auto& [k, d] : s.all) n += d.size(); return n; }
void peltKeep(bool on) { std::lock_guard<std::mutex> l(shelf().lock); shelf().keep = on; }
std::string peltFile() { Shelf& s = shelf(); std::lock_guard<std::mutex> l(s.lock); Out o; o.u32(kMagic); o.u32(uint32_t(s.all.size())); for (const auto& [k, d] : s.all) { o.u32(uint32_t(k)); o.u32(uint32_t(k >> 32)); o.u32(uint32_t(d.size())); o.b += d; } return o.b; }
int peltOpen(const uint8_t* d, size_t n) {
	In q{d, d + n}; if (q.u32() != kMagic) return 0; const uint32_t zahl = q.u32(); std::map<uint64_t, std::string> all; for (uint32_t i = 0; i < zahl; ++i) { const uint64_t k = q.u32() | uint64_t(q.u32()) << 32; const uint32_t len = q.u32(); if (!q.ok || size_t(q.e - q.p) < len) return 0; all[k] = std::string(reinterpret_cast<const char*>(q.p), len); q.p += len; }
	Shelf& s = shelf(); std::lock_guard<std::mutex> l(s.lock); for (auto& [k, v] : all) s.all[k] = std::move(v); return int(all.size());
}
void peltDrop() { Shelf& s = shelf(); std::lock_guard<std::mutex> l(s.lock); s.all.clear(); }
} // namespace aether
