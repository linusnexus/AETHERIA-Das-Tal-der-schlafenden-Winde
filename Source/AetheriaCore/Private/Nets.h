// Surface Nets ueber ein Dichtefeld (> 0 Luft, < 0 Fels). Rechnet nur Bloecke nahe der Oberflaeche und auf allen Kernen.
// Das Feld muss ungefaehr ein Abstand sein: |d(a) - d(b)| <= lip * |a - b|, sonst gehen Bloecke verloren.
#pragma once
#include "Aether/Mesh.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <coroutine>
#include <functional>
#include <thread>
#include <utility>

namespace aether {

template <class F> void eachCore(size_t n, F&& f) {
#if defined(__EMSCRIPTEN__) && !defined(__EMSCRIPTEN_PTHREADS__)
	for (size_t i = 0; i < n; ++i) f(i);
#else
	std::atomic<size_t> next{0}; auto run = [&] { for (size_t j; (j = next++) < n;) f(j); }; const unsigned k = std::max(1u, std::min(8u, std::thread::hardware_concurrency())); std::vector<std::thread> th; for (unsigned i = 1; i < k && i < n; ++i) th.emplace_back(run); run(); for (auto& t : th) t.join();
#endif
}

// Arbeit, die nach jedem Stueck anhaelt (co_yield). weiter() rechnet eines, true: es kommt noch etwas
struct Haeppchen {
	struct promise_type { Haeppchen get_return_object() { return Haeppchen(std::coroutine_handle<promise_type>::from_promise(*this)); } std::suspend_always initial_suspend() noexcept { return {}; } std::suspend_always final_suspend() noexcept { return {}; } std::suspend_always yield_value(int) noexcept { return {}; } void return_void() {} void unhandled_exception() noexcept {} };
	explicit Haeppchen(std::coroutine_handle<promise_type> x) : h(x) {} Haeppchen(Haeppchen&& o) noexcept : h(std::exchange(o.h, nullptr)) {} Haeppchen& operator=(Haeppchen&& o) noexcept { std::swap(h, o.h); return *this; } ~Haeppchen() { if (h) h.destroy(); }
	bool weiter() { h.resume(); return !h.done(); }
private:
	std::coroutine_handle<promise_type> h;
};

struct NetSpec { V3 lo, hi; float cell = 1.25f, lip = 2.f; };
// density(V3) -> float; paint(V3 p, V3 n) -> Col. Schreibt Netz und Kollision nach g[mat].
// stueck: so viele Bloecke je Haeppchen. g muss bis zum Ende leben, alles andere nimmt die Arbeit an sich.
template <class D, class P> Haeppchen netsStueck(Geo& g, Mat mat, const NetSpec s, D density, P paint, size_t stueck) {
	constexpr int B = 12; const float c = s.cell; const V3 e = s.hi - s.lo; const int bx = int(std::ceil(e.x / (c * B))), by = int(std::ceil(e.y / (c * B))), bz = int(std::ceil(e.z / (c * B))); const size_t N = size_t(bx) * size_t(by) * size_t(bz);
	struct Feld { std::vector<float> d; std::vector<int32_t> v; std::vector<Vertex> own; std::vector<uint32_t> idx; bool neg = false; size_t base = 0; }; std::vector<Feld> bl(N); auto bid = [&](int x, int y, int z) { return (size_t(z) * size_t(by) + size_t(y)) * size_t(bx) + size_t(x); }; auto at = [&](int x, int y, int z) { return s.lo + V3{float(x), float(y), float(z)} * c; };
	const float half = c * B * .5f, reach = half * 1.7321f * s.lip + c;
	for (size_t ab = 0; ab < N; ab += std::min(stueck, N - ab)) { eachCore(std::min(stueck, N - ab), [&](size_t i0) { const size_t i = ab + i0; const int x = int(i % size_t(bx)), y = int(i / size_t(bx) % size_t(by)), z = int(i / size_t(bx) / size_t(by)); Feld& b = bl[i]; const float m = density(at(x * B, y * B, z * B) + V3{half, half, half}); b.neg = m < 0; if (std::fabs(m) > reach) return;
		b.d.resize(size_t(B) * B * B); constexpr int U = 4, G = B / U; const float h4 = c * U * .5f, r4 = h4 * 1.7321f * s.lip * 2.0f + c; std::array<uint8_t, size_t(G) * G * G> far{}; // Teilwuerfel weit weg von der Oberflaeche brauchen nur ein Vorzeichen
		for (int q = 0; q < G * G * G; ++q) { const int u = q % G, v = q / G % G, w = q / G / G; const float mid = density(at(x * B + u * U, y * B + v * U, z * B + w * U) + V3{h4, h4, h4}); if (std::fabs(mid) <= r4) continue; far[size_t(q)] = 1; for (int k = 0; k < U * U * U; ++k) b.d[size_t(((w * U + k / U / U) * B + v * U + k / U % U) * B + u * U + k % U)] = mid; }
		for (int j = 0; j < B; ++j) for (int l = 0; l < B; ++l) for (int k = 0; k < B; ++k) if (!far[size_t((k / U * G + j / U) * G + l / U)]) b.d[size_t((k * B + j) * B + l)] = density(at(x * B + l, y * B + j, z * B + k)); }); co_yield 0; } // Hoehen zuinnerst: das Feld merkt sich, was am Grundriss haengt
	auto val = [&](int x, int y, int z) { x = std::clamp(x, 0, bx * B - 1); y = std::clamp(y, 0, by * B - 1); z = std::clamp(z, 0, bz * B - 1); /* am Rand bleibt das Netz offen */ const Feld& b = bl[bid(x / B, y / B, z / B)]; return b.d.empty() ? (b.neg ? -50.f : 50.f) : b.d[size_t((z % B * B + y % B) * B + x % B)]; };
	constexpr int W = B + 1; struct Rand { float d[W * W * W]; float at(int x, int y, int z) const { return d[(z * W + y) * W + x]; } }; // ein Block samt der ersten Lage seiner Nachbarn: erspart je Ecke das Suchen im richtigen Block
	auto rand = [&](Rand& r, const Feld& b, int X, int Y, int Z) { for (int k = 0; k <= B; ++k) for (int j = 0; j <= B; ++j) { float* o = r.d + (k * W + j) * W; int l = 0; if (k < B && j < B) { std::copy_n(&b.d[size_t((k * B + j) * B)], B, o); l = B; } for (; l <= B; ++l) o[l] = val(X + l, Y + j, Z + k); } };
	auto grad = [&](V3 p) { const float h = c * .5f; return norm(V3{density(p + V3{h, 0, 0}) - density(p - V3{h, 0, 0}), density(p + V3{0, h, 0}) - density(p - V3{0, h, 0}), density(p + V3{0, 0, h}) - density(p - V3{0, 0, h})}, {0, 0, 1}); };
	static const int E[12][2] = {{0, 1}, {2, 3}, {4, 5}, {6, 7}, {0, 2}, {1, 3}, {4, 6}, {5, 7}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
	for (size_t ab = 0; ab < N; ab += std::min(stueck, N - ab)) { eachCore(std::min(stueck, N - ab), [&](size_t i0) { const size_t i = ab + i0; Feld& b = bl[i]; if (b.d.empty()) return; const int X = int(i % size_t(bx)) * B, Y = int(i / size_t(bx) % size_t(by)) * B, Z = int(i / size_t(bx) / size_t(by)) * B; b.v.assign(size_t(B) * B * B, -1); Rand r; rand(r, b, X, Y, Z);
		for (int k = 0; k < B * B * B; ++k) { const int l = k % B, j = k / B % B, tz = k / B / B, x = X + l, y = Y + j, z = Z + tz; float v[8]; int mk = 0; for (int q = 0; q < 8; ++q) { v[q] = r.at(l + (q & 1), j + ((q >> 1) & 1), tz + (q >> 2)); if (v[q] < 0) mk |= 1 << q; } if (mk == 0 || mk == 255) continue;
			V3 m; int n = 0; for (const auto& ed : E) { const float a = v[ed[0]], d = v[ed[1]]; if ((a < 0) == (d < 0)) continue; const float t = a / (a - d); auto q = [](int w) { return V3{float(w & 1), float((w >> 1) & 1), float(w >> 2)}; }; m += mix(q(ed[0]), q(ed[1]), t); ++n; }
			m *= 1.f / float(n); const V3 p = at(x, y, z) + m * c, nn = grad(p); b.v[size_t(k)] = int32_t(b.own.size()); b.own.push_back({p, nn, p.x, p.y, paint(p, nn)}); } }); co_yield 0; }
	Mesh& M = g[mat]; size_t total = M.v.size(); for (Feld& b : bl) { b.base = total; total += b.own.size(); } M.v.reserve(total); for (Feld& b : bl) { M.v.insert(M.v.end(), b.own.begin(), b.own.end()); std::vector<Vertex>().swap(b.own); }
	auto vi = [&](int x, int y, int z) -> int64_t { if (x < 0 || y < 0 || z < 0) return -1; const Feld& b = bl[bid(x / B, y / B, z / B)]; if (b.v.empty()) return -1; const int32_t q = b.v[size_t((z % B * B + y % B) * B + x % B)]; return q < 0 ? -1 : int64_t(b.base) + q; };
	for (size_t ab = 0; ab < N; ab += std::min(stueck, N - ab)) { eachCore(std::min(stueck, N - ab), [&](size_t i0) { const size_t i = ab + i0; Feld& b = bl[i]; if (b.d.empty()) return; const int X = int(i % size_t(bx)) * B, Y = int(i / size_t(bx) % size_t(by)) * B, Z = int(i / size_t(bx) / size_t(by)) * B;
		auto Q = [&](int64_t a, int64_t d, int64_t f, int64_t h, bool flip) { if (a < 0 || d < 0 || f < 0 || h < 0) return; const uint32_t q[4] = {uint32_t(a), uint32_t(d), uint32_t(f), uint32_t(h)}; if (flip) for (int k : {3, 2, 1, 3, 1, 0}) b.idx.push_back(q[k]); else for (int k : {0, 1, 2, 0, 2, 3}) b.idx.push_back(q[k]); };
		Rand r; rand(r, b, X, Y, Z);
		for (int k = 0; k < B * B * B; ++k) { const int l = k % B, j = k / B % B, tz = k / B / B, x = X + l, y = Y + j, z = Z + tz; const bool in = b.d[size_t(k)] < 0;
			if (in != (r.at(l + 1, j, tz) < 0)) Q(vi(x, y - 1, z - 1), vi(x, y, z - 1), vi(x, y, z), vi(x, y - 1, z), !in);
			if (in != (r.at(l, j + 1, tz) < 0)) Q(vi(x - 1, y, z - 1), vi(x - 1, y, z), vi(x, y, z), vi(x, y, z - 1), !in);
			if (in != (r.at(l, j, tz + 1) < 0)) Q(vi(x - 1, y - 1, z), vi(x, y - 1, z), vi(x, y, z), vi(x - 1, y, z), !in); } }); co_yield 0; }
	for (Feld& b : bl) { for (size_t k = 0; k + 2 < b.idx.size(); k += 3) { const V3 p = M.v[b.idx[k]].p, q = M.v[b.idx[k + 1]].p, r = M.v[b.idx[k + 2]].p; if (len2(cross(q - p, r - p)) < 1e-9f) continue; M.tri(b.idx[k], b.idx[k + 1], b.idx[k + 2]); g.col.push_back({p, q, r, uint8_t(mat), 0}); } }
}
template <class D, class P> void nets(Geo& g, Mat mat, const NetSpec& s, D&& density, P&& paint) { // am Stueck
	auto h = netsStueck(g, mat, s, [&density](V3 p) { return density(p); }, [&paint](V3 p, V3 n) { return paint(p, n); }, ~size_t(0)); while (h.weiter()) {}
}

} // namespace aether
