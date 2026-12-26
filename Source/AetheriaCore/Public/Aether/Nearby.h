// Viele kurze Strahlen an einem Ort: Faecher ueber alle Dreiecke der Welt, daraus ein feines Gitter um einen Punkt. Rund fuenfzehnmal schneller als Collision::ray, dafuer nur im Umkreis gueltig.
#pragma once
#include "Aether/Collision.h"

namespace aether {
struct AETHERIACORE_API TriBins {
	static constexpr float Cell = 8; int nx = 0, ny = 0; float x0 = 0, y0 = 0; std::vector<uint32_t> first, id; const std::vector<Tri>* tris = nullptr;
	void build(const std::vector<Tri>& t); bool ready() const { return tris != nullptr; }
	template <class F> void each(V3 lo, V3 hi, F&& f) const { // Dreiecke, deren Huelle den Kasten beruehrt; grosse kommen mehrfach
		if (!tris) return; const int ax = std::max(0, int((lo.x - x0) / Cell)), bx = std::min(nx - 1, int((hi.x - x0) / Cell)), ay = std::max(0, int((lo.y - y0) / Cell)), by = std::min(ny - 1, int((hi.y - y0) / Cell));
		for (int y = ay; y <= by; ++y) for (int x = ax; x <= bx; ++x) for (uint32_t k = first[size_t(y) * size_t(nx) + size_t(x)]; k < first[size_t(y) * size_t(nx) + size_t(x) + 1]; ++k) { const Tri& t = (*tris)[id[k]]; if (std::max({t.a.z, t.b.z, t.c.z}) < lo.z || std::min({t.a.z, t.b.z, t.c.z}) > hi.z || std::max({t.a.x, t.b.x, t.c.x}) < lo.x || std::min({t.a.x, t.b.x, t.c.x}) > hi.x || std::max({t.a.y, t.b.y, t.c.y}) < lo.y || std::min({t.a.y, t.b.y, t.c.y}) > hi.y) continue; f(t); } }
};
struct AETHERIACORE_API Nearby {
	void build(const TriBins& b, const Terrain* terrain, V3 at, float reach); // reach bis 16 m
	RayHit cast(V3 o, V3 d, float maxT) const;                                // d normiert
	size_t count() const { return tri.size(); }
private:
	static constexpr int N = 32; float cell = 1; V3 lo; std::vector<Tri> tri; std::vector<uint32_t> first, id; std::vector<float> ground; float top = -1e9f; int gn = 0;
};
} // namespace aether
