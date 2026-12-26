#pragma once
#include "Aether/Mesh.h"

namespace aether {

struct PolyPt { V3 p; float w; };              // w = halbe Breite
struct Polyline { std::string id; std::vector<PolyPt> pts; };
struct PolyHit { float d = 1e9f; V3 p; float w = 1; V3 dir; float s = 0; };

struct AETHERIACORE_API Terrain {
	static constexpr int N = 512;
	static constexpr float kCell = 1.25f;
	static constexpr float kHalf = 320.f;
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
	bool streamNear(float x, float y) const { const int i = int((x + kHalf) / kWetCell), j = int((y + kHalf) / kWetCell); return wetMap.empty() || i < 0 || j < 0 || i >= kWetN || j >= kWetN || wetMap[size_t(j * kWetN + i)]; } // false: hier fliesst sicher kein Bach
	uint32_t waysAt(float x, float y) const { const int i = int((x + kHalf) / kWetCell), j = int((y + kHalf) / kWetCell); return wayMap.empty() || i < 0 || j < 0 || i >= kWetN || j >= kWetN ? ~0u : wayMap[size_t(j * kWetN + i)]; } // Bit k: Weg k koennte hier naeher sein als kWayReach ab seinem Rand; ab kStreamBit die Baeche, kCanalBit der Holzkanal
	static constexpr int kStreamBit = 24, kCanalBit = 31; static constexpr float kWayReach = 4.f;
	float rawHeight(float x, float y) const;
	V2 valleyAxis(float x) const;
	static float natural(float x, float y); // Talform ohne Rand, Plaetze, Wege, Wasser; gilt auch ausserhalb, das neue Land setzt daran an
	static float rim(float ang);            // Halbmesser des alten Inselrands: bis rim - 6 ist jede Hoehe die alte
	Terrain rimmed() const;                 // dasselbe Gelaende mit dem alten Abbruch zwischen r 248 und 288: darauf sind die alten Pflanzen gewuerfelt
	struct RimCell { uint32_t k; float h; V3 n; Col m; }; std::vector<RimCell> rimCells; // nur waehrend des Weltbaus gefuellt
private:
	std::vector<V2> axisTab; static constexpr int kWetN = 128; static constexpr float kWetCell = 5.f; std::vector<uint8_t> wetMap; void markStreams(); std::vector<uint32_t> wayMap; void markWays();
	float heightFn(float x, float y, Col* m, float* old) const;
};

} // namespace aether
