// Kollision gegen exakt die sichtbaren Dreiecke (plus bewegliche Quader).
#pragma once
#include "Aether/Fahrt.h"
#include "Aether/Fern.h"
#include "Aether/Mesh.h"
#include <memory>
#include <unordered_map>

namespace aether {
struct Terrain; struct Outer;
struct RayHit { bool hit = false; float t = 1e9f; V3 p, n; uint8_t mat = 0, flags = 0; };
struct Contact { V3 n; float depth = 0; V3 p; uint8_t mat = 0, flags = 0; };
struct DynBox { V3 c, h; Quat q; bool on = true; uint8_t mat = uint8_t(Mat::Planks), flags = kTriThin; const std::vector<V2>* rim = nullptr; /* gewoelbter Umriss statt des Rechtecks, gegen den Uhrzeigersinn; muss bestehen bleiben */ };

struct AETHERIACORE_API Collision {
	void build(const Terrain* t, std::vector<Tri> tris);
	void addTris(const std::vector<Tri>& t);          // Spielerbauten, Wurzeln, Eis
	void removeFrom(size_t first);                     // entfernt alles ab Index first
	size_t count() const { return tris.size(); } const std::vector<Tri>& all() const { return tris; }
	RayHit ray(V3 o, V3 d, float maxT, bool camera = false, bool fest = false /* draussen ohne Pflanzen: spart ihren Bau, siehe Outer::ray */) const;
	// Kapsel (Segment a-b, Radius r) gegen die Welt
	void capsule(V3 a, V3 b, float r, std::vector<Contact>& out) const;
	bool overlaps(V3 lo, V3 hi, V3 a, V3 b, float r) const;
	std::vector<DynBox> boxes;
	std::shared_ptr<const Outer> outer; // Land ausserhalb +-320 m, unveraenderlich, von allen Kopien geteilt (Outer.h). Leer: draussen gibt es nur Boden
	std::shared_ptr<const Collision> ort[kFernOrte]; // Orte hinter den Portalen, Platz nach Fern: jeder hat seine eigene, sie kommt und geht mit den Leuten dort (FernBau.h)
	Fahrt fahrt;                      // der Himmelswal, falls er da ist (Wal.h)
	V2 mitte;                         // Mitte der Gitter, vor build setzen: Orte weit ab vom Ursprung
	uint32_t rev = 0;                 // zaehlt mit, wenn sich feste Dreiecke aendern
	static bool outside(const Tri& t); // gehoert (auch) zum Land um das Tal
private:
	const Terrain* terr = nullptr;
	std::vector<Tri> tris;
	// Je Welt ein eigenes Gitter: was uebereinander liegt, kostet einander nichts
	struct Layer { float z0, z1, cell, half; int n; std::vector<std::vector<uint32_t>> grid; int at(float v) const { return std::clamp(int((v + half) / cell), 0, n - 1); } };
	// von unten nach oben: Leere, Spiegeltal, Tiefe mit Kristallabgrund und Stadt, Tal, Himmel, Sturmreich
	static constexpr int kTal = 3; Layer lay[6] = {{-1e9f, -1700.f, 8.f, 704.f, 176, {}}, {-1700.f, -900.f, 4.f, 424.f, 212, {}}, {-900.f, -60.f, 4.f, 852.f, 426, {}}, {-60.f, 230.f, 2.f, 340.f, 340, {}}, {230.f, 700.f, 4.f, 640.f, 320, {}}, {700.f, 1e9f, 4.f, 440.f, 220, {}}};
	std::unordered_map<uint32_t, std::vector<uint32_t>> far; static constexpr float kFar = 4.f; static uint32_t farKey(int x, int y) { return uint32_t(x + 32768) << 16 | uint32_t(y + 32768); } // was nach dem Aufbau draussen dazukommt: Zellen von 4 m
	void insert(uint32_t i);
	template <class F> void terrainTris(float x0, float y0, float x1, float y1, F&& f) const;
};
AETHERIACORE_API V3 closestOnTri(V3 p, const V3& a, const V3& b, const V3& c);
} // namespace aether
