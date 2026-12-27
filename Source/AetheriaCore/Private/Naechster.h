// Der naechste von vielen Punkten: dasselbe Ergebnis wie der Durchgang durch alle (kleinster Abstand, bei Gleichstand der vordere), aber ueber ein Gitter.
#pragma once
#include "Aether/Math.h"
#include <vector>

namespace aether {
struct Naechster {
	template <class L, class F> Naechster(const L& liste, F&& ort) { // ort(Eintrag) -> V3
		std::vector<V3> q; q.reserve(liste.size()); for (const auto& e : liste) q.push_back(ort(e)); if (q.empty()) return; V3 hi = lo = q[0]; for (V3 a : q) { lo = vmin(lo, a); hi = vmax(hi, a); }
		const V3 d = hi - lo; const float gross = std::max(d.x, std::max(d.y, d.z)); z = std::max(gross / std::clamp(std::sqrt(float(q.size())) * .5f, 1.f, 40.f), 1e-6f); nx = int(d.x / z) + 1; ny = int(d.y / z) + 1; nz = int(d.z / z) + 1;
		std::vector<uint32_t> wo(q.size()); ab.assign(size_t(nx) * size_t(ny) * size_t(nz) + 1, 0); for (size_t i = 0; i < q.size(); ++i) { const V3 e = q[i] - lo; wo[i] = uint32_t((std::min(int(e.z / z), nz - 1) * ny + std::min(int(e.y / z), ny - 1)) * nx + std::min(int(e.x / z), nx - 1)); ++ab[wo[i] + 1]; }
		for (size_t i = 1; i < ab.size(); ++i) ab[i] += ab[i - 1]; std::vector<uint32_t> hin(ab.begin(), ab.end() - 1); p.resize(q.size()); nr.resize(q.size()); for (size_t i = 0; i < q.size(); ++i) { const uint32_t k = hin[wo[i]]++; p[k] = q[i]; nr[k] = uint32_t(i); }
	}
	size_t operator()(V3 q) const { // Nummer in der Liste
		uint32_t best = 0; float b = 1e9f; if (p.empty()) return 0; const auto zelle = [&](float v) { return int(std::floor(clampf(v / z, -1000.f, 1000.f))); }; const int x = zelle(q.x - lo.x), y = zelle(q.y - lo.y), w = zelle(q.z - lo.z);
		const auto fern = [](int a, int n) { return a < 0 ? -a : a >= n ? a - n + 1 : 0; }; const int r0 = std::max(fern(x, nx), std::max(fern(y, ny), fern(w, nz))), r1 = r0 + std::max(nx, std::max(ny, nz));
		for (int r = r0; r <= r1; ++r) { if (const float s = float(r - 1) * z * .999f; r > r0 && s > 0 && b < s * s) break; // weiter aussen liegt nichts Naeheres mehr
			for (int k = std::max(w - r, 0); k <= std::min(w + r, nz - 1); ++k) for (int j = std::max(y - r, 0); j <= std::min(y + r, ny - 1); ++j) { const bool rand = k == w - r || k == w + r || j == y - r || j == y + r; for (int i = rand ? std::max(x - r, 0) : x - r; i <= (rand ? std::min(x + r, nx - 1) : x + r); i += rand ? 1 : std::max(2 * r, 1)) { if (i < 0 || i >= nx) continue; const size_t c = size_t((k * ny + j) * nx + i); for (uint32_t e = ab[c]; e < ab[c + 1]; ++e) if (const float l = len2(p[e] - q); l < b || (l == b && nr[e] < best)) { b = l; best = nr[e]; } } } }
		return best;
	}
private:
	V3 lo; float z = 1; int nx = 1, ny = 1, nz = 1; std::vector<uint32_t> ab, nr; std::vector<V3> p;
};
} // namespace aether
