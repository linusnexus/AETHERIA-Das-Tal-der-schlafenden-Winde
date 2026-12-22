// Kollision gegen exakt die sichtbaren Dreiecke (plus bewegliche Quader).
#pragma once
#include "Aether/Mesh.h"

namespace aether {
struct Terrain;
struct RayHit { bool hit = false; float t = 1e9f; V3 p, n; uint8_t mat = 0, flags = 0; };
struct Contact { V3 n; float depth = 0; V3 p; uint8_t mat = 0, flags = 0; };
struct DynBox { V3 c, h; Quat q; bool on = true; uint8_t mat = uint8_t(Mat::Planks), flags = kTriThin; };

struct AETHERIACORE_API Collision {
	void build(const Terrain* t, std::vector<Tri> tris);
	void addTris(const std::vector<Tri>& t);          // Spielerbauten, Wurzeln, Eis
	void removeFrom(size_t first);                     // entfernt alles ab Index first
	size_t count() const { return tris.size(); }
	RayHit ray(V3 o, V3 d, float maxT, bool camera = false) const;
	// Kapsel (Segment a-b, Radius r) gegen die Welt
	void capsule(V3 a, V3 b, float r, std::vector<Contact>& out) const;
	bool overlaps(V3 lo, V3 hi, V3 a, V3 b, float r) const;
	std::vector<DynBox> boxes;
private:
	const Terrain* terr = nullptr;
	std::vector<Tri> tris;
	static constexpr float kCell = 2.f, kHalf = 340.f; static constexpr int kN = 340;
	std::vector<std::vector<uint32_t>> grid;
	void insert(uint32_t i);
	template <class F> void terrainTris(float x0, float y0, float x1, float y1, F&& f) const;
};
AETHERIACORE_API V3 closestOnTri(V3 p, const V3& a, const V3& b, const V3& c);
} // namespace aether
