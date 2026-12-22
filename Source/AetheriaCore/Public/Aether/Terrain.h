#pragma once
#include "Aether/Mesh.h"

namespace aether {

struct PolyPt { V3 p; float w; };              // w = halbe Breite
struct Polyline { std::string id; std::vector<PolyPt> pts; };
struct PolyHit { float d = 1e9f; V3 p; float w = 1; V3 dir; float s = 0; };

struct AETHERIACORE_API Terrain {
	static constexpr int N = 512;
	static constexpr float kCell = 1.25f, kHalf = 320.f;
	std::vector<float> h;            // (N+1)^2
	std::vector<V3> nrm;
	std::vector<Col> mask;           // r Fels, g Pfad, b Schnee, a Umgebungsverdeckung
	std::vector<Polyline> streams, trails;
	Polyline canalLine;

	void generate();
	float at(int ix, int iy) const { return h[size_t(iy) * (N + 1) + size_t(ix)]; }
	float height(float x, float y) const;   // exakt auf den Dreiecken des Netzes
	V3 normal(float x, float y) const;
	static bool inVolume(float x, float y);
	bool cellVisible(int cx, int cy) const; // false: Zelle gehoert ganz dem Volumen
	void chunk(int cx, int cy, int size, Mesh& out) const;
	// 3D-Volumen: Felswand, Ueberhang, Grotte, Wassertunnel
	void volume(Geo& out) const;
	float density(V3 p) const;       // > 0 Luft, < 0 Fels
	static PolyHit nearest(const Polyline& l, float x, float y);
	float rawHeight(float x, float y) const;
	V2 valleyAxis(float x) const;
private:
	std::vector<V2> axisTab;
	float heightFn(float x, float y, Col* m) const;
};

} // namespace aether
