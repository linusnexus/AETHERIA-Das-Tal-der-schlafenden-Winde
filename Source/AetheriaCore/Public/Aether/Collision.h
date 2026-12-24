// Kollision gegen exakt die sichtbaren Dreiecke (plus bewegliche Quader).
#pragma once
#include "Aether/Mesh.h"

namespace aether {
struct Terrain;
struct RayHit { bool hit = false; float t = 1e9f; V3 p, n; uint8_t mat = 0, flags = 0; };
struct Contact { V3 n; float depth = 0; V3 p; uint8_t mat = 0, flags = 0; };
struct DynBox { V3 c, h; Quat q; bool on = true; uint8_t mat = uint8_t(Mat::Planks), flags = kTriThin; const std::vector<V2>* rim = nullptr; /* gewoelbter Umriss statt des Rechtecks, gegen den Uhrzeigersinn; muss bestehen bleiben */ };

struct AETHERIACORE_API Collision {
	void build(const Terrain* t, std::vector<Tri> tris);
	void addTris(const std::vector<Tri>& t);          // Spielerbauten, Wurzeln, Eis
	void removeFrom(size_t first);                     // entfernt alles ab Index first
	size_t count() const { return tris.size(); } const std::vector<Tri>& all() const { return tris; }
	RayHit ray(V3 o, V3 d, float maxT, bool camera = false) const;
	// Kapsel (Segment a-b, Radius r) gegen die Welt
	void capsule(V3 a, V3 b, float r, std::vector<Contact>& out) const;
	bool overlaps(V3 lo, V3 hi, V3 a, V3 b, float r) const;
	std::vector<DynBox> boxes;
private:
	const Terrain* terr = nullptr;
	std::vector<Tri> tris;
	// Je Welt ein eigenes Gitter: was uebereinander liegt, kostet einander nichts
	struct Layer { float z0, z1, cell, half; int n; std::vector<std::vector<uint32_t>> grid; int at(float v) const { return std::clamp(int((v + half) / cell), 0, n - 1); } };
	Layer lay[3] = {{-1e9f, -60.f, 4.f, 400.f, 200, {}}, {-60.f, 230.f, 2.f, 340.f, 340, {}}, {230.f, 1e9f, 4.f, 640.f, 320, {}}};
	void insert(uint32_t i);
	template <class F> void terrainTris(float x0, float y0, float x1, float y1, F&& f) const;
};
AETHERIACORE_API V3 closestOnTri(V3 p, const V3& a, const V3& b, const V3& c);
} // namespace aether
