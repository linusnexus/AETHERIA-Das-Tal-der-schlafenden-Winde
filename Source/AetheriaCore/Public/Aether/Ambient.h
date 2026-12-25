// Streulicht: 16 x 16 x 8 Zellen zu 8 m um das Auge, je Zelle sechs Farben (+X -X +Y -Y +Z -Z), dazu sechs Farben je Raum.
// Die Strahlen laufen durch eine grobe Wuerfelwelt (1 m): ein Punkt kostet Mikrosekunden, darum wird laufend nachgerechnet und alles folgt Sonne, Wetter und Lampen.
#pragma once
#include "Aether/Rooms.h"

namespace aether {
struct Inst; struct Air;
struct AmbientSky { V3 zenith, side, under /* Licht von unten, wo kein Boden ist */, sun /* Farbe mal Staerke */, sunDir{0, 0, 1} /* zur Sonne oder zum Mond */; bool ground = true; float deep = 0; };
AETHERIACORE_API AmbientSky ambientSky(const Air& a, V3 sunDir);
struct AmbientLamp { V3 p; float r = 6; V3 c; const Prism* wall = nullptr; float tight = 7; /* Abfall wie lampFall */ };
struct Cube { V3 c[6]; V3 at(V3 n) const { const V3 s{n.x * n.x, n.y * n.y, n.z * n.z}; return c[n.x < 0] * s.x + c[2 + (n.y < 0)] * s.y + c[4 + (n.z < 0)] * s.z; } }; // wie streulicht() in lampen.glsl

struct AETHERIACORE_API Ambient {
	static constexpr int NX = 16, NZ = 8, Layers = 6 * (NZ + 1), Rays = 48; static constexpr float Cell = 8;
	std::vector<uint32_t> tex; uint32_t rev = 0;    // RGB9E5, 16 x 16 x 54: je Farbe acht Lagen und die erste noch einmal
	Cube open;                                      // im Freien, ohne Hindernis
	struct RoomGlow { Cube now, want; bool ready = false; float ao = .5f; }; std::vector<RoomGlow> room;
	int builtBricks = 0, doneCells = 0;             // in diesem Bild
	void build(const World& w, const TriBins& bins, const Rooms& rooms, V3 eye, const AmbientSky& s, const std::vector<AmbientLamp>& lamps, float dt, bool cut);
	Cube at(V3 p) const;                            // weich zwischen den Zellen, ohne Raeume; fuer Tests und den Klang
	float lift(const Cube& c) const;                // 1..1.9: im Dunkeln passt sich das Auge an, die Texturen tragen es schon
	void reset() { *this = Ambient{}; } V3 mid() const { return centre; } float settled() const; // Anteil der Zellen, die schon gerechnet sind
private:
	static constexpr int BX = 12, BZ = 6, BN = BX * BX * BZ, B = 16; // Wuerfelwelt: 12 x 12 x 6 Steine zu 16 m
	struct Brick { int x = 1 << 28, y = 0, z = 0; bool any = false; }; std::vector<Brick> brick; std::vector<uint8_t> vox;
	struct Node { int x = 1 << 28, y = 0, z = 0; uint8_t state = 0; /* 0 neu, 1 gerechnet, 2 im Fels */ bool placed = false; V3 p; Cube want, now; }; std::vector<Node> node;
	struct Shade { uint32_t key = ~0u, when = 0; float v = 0; }; std::vector<Shade> shade; uint32_t tick = 0;
	struct Surfel { V3 p, n, d; uint8_t mat = 0; bool leaves = false; float far = 0; }; std::vector<std::vector<Surfel>> surf; std::vector<float> roomAge; std::vector<Prism> roomWas; size_t trisWas = ~size_t(0), instWas = 0; uint32_t deepRev = 0;
	V3 centre; int gx = 1 << 28, gy = 0, gz = 0, next = 0, slab = 0; std::vector<V3> dirs; std::vector<uint32_t> treeFirst, treeId; std::vector<V3> crownLo, crownHi; Nearby near;
	struct Look { const World& w; const AmbientSky& s; const std::vector<AmbientLamp>& lamps; const Rooms& rooms; };
	uint8_t voxel(int x, int y, int z) const; bool fill(const World& w, const TriBins& b, Brick& q); void trees(const World& w);
	struct Trace { bool hit = false; float t = 0; V3 p, n; uint8_t mat = 0; float clear = 1; V3 leaf; }; Trace trace(V3 o, V3 d, float reach) const;
	V3 sky(const Look& k, V3 d) const; float sunAt(const Look& k, V3 p, V3 n); V3 lit(const Look& k, V3 p, V3 n, uint8_t mat, const std::vector<int>& near, V3 bounce); V3 radiance(const Look& k, V3 o, V3 d, const std::vector<int>& near);
	void place(Node& n); void solve(const Look& k, Node& n); void solveRoom(const Look& k, const TriBins& bins, size_t r); void write(int z0, int z1);
};
AETHERIACORE_API uint32_t rgb9e5(V3 c);
} // namespace aether
