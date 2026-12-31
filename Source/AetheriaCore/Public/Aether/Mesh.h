// Geometriebaukasten: sichtbare Flaechen und Kollision entstehen gemeinsam.
#pragma once
#include "Aether/Math.h"

namespace aether {

// Reihenfolge ist Vertrag mit Shaders/AetherSurface.ush (Parameter SurfaceType).
enum class Mat : uint8_t {
	Terrain, Rock, Planks, Timber, Plaster, Stone, Shingle, Floor, Brass, Iron, Cloth, Log, Rope, Glass, Paper,
	Water, Foliage, Grass, Bark, Skin, Hair, Eye, Glow, Vfx, Leather, Cloud, Glaze, Marble, Crystal, Fur, Count
};
AETHERIACORE_API const char* matName(Mat m);

struct Vertex { V3 p; V3 n; float u = 0, v = 0; Col c; };
// Dieselbe Ecke, wie sie die Grafikkarte im Browser bekommt: Ort und Tafel genau, Normale und Farbe in Bytes
struct Ecke28 { V3 p; float u = 0, v = 0; int8_t n[4] = {}; uint8_t c[4] = {}; };
static_assert(sizeof(Ecke28) == 28);
inline uint8_t eckeByte(float x) { return uint8_t(clampf(x * 255 + .5f, 0, 255)); }
inline Ecke28 ecke28(const Vertex& q) { const auto farbe = [](float x) { return eckeByte(std::sqrt(x) * .8f); }; return {q.p, q.u, q.v, {int8_t(q.n.x * 127), int8_t(q.n.y * 127), int8_t(q.n.z * 127), 0}, {farbe(q.c.r), farbe(q.c.g), farbe(q.c.b), eckeByte(q.c.a)}}; }
struct Mesh {
	std::vector<Vertex> v;
	std::vector<uint32_t> i;
	bool empty() const { return i.empty(); }
	void clear() { v.clear(); i.clear(); }
	uint32_t add(const Vertex& q) { v.push_back(q); return uint32_t(v.size() - 1); }
	void tri(uint32_t a, uint32_t b, uint32_t c) { i.push_back(a); i.push_back(b); i.push_back(c); }
	void quad(uint32_t a, uint32_t b, uint32_t c, uint32_t d) { tri(a, b, c); tri(a, c, d); }
	AETHERIACORE_API void append(const Mesh& o, const Xf& x = {}, float scale = 1.f);
	AETHERIACORE_API void smoothNormals(bool weld = true);
};

enum TriFlag : uint8_t { kTriNone = 0, kTriNoClimb = 1, kTriLadder = 2, kTriThin = 4 /* Kamera ignoriert */, kTriMoving = 8 /* faehrt oder vergeht: kein sicherer Rueckkehrpunkt */, kTriFahrt = 16 /* bewegtes Land (Fahrt.h): nimmt mit, wer daraufsteht */ };
struct Tri { V3 a, b, c; uint8_t mat = 0; uint8_t flags = 0; };

struct Geo {
	std::string id;
	Mesh m[size_t(Mat::Count)];
	std::vector<Tri> col;
	Mesh& operator[](Mat k) { return m[size_t(k)]; }
	const Mesh& operator[](Mat k) const { return m[size_t(k)]; }
	AETHERIACORE_API size_t triangles() const;
};

// Schreibt in ein Geo, relativ zu einer Transformation.
struct AETHERIACORE_API Kit {
	Geo& g; Xf xf; Rng rng; uint8_t flags = 0; bool collide = true; Geo* klein = nullptr; /* hierher schreiben Bauteile, was nur ganz nah zu sehen sein muss (HouseArgs::fein) */
	Kit(Geo& G, Xf X, uint32_t seed) : g(G), xf(X), rng(seed) {}
	float kante = 0; // Fasen bis zu dieser Breite fallen weg: aus Gehweite sieht man sie nicht, sie kosten aber das Vierfache
	Kit sub(V3 p, float yaw = 0) const { Kit k = *this; k.xf = xf * Xf{p, qYaw(yaw)}; return k; }

	void colTri(V3 a, V3 b, V3 c, Mat m);
	void colBox(V3 c, V3 half, Mat m, Quat q = {});
	// Quader; bevel > 0 bricht die Kanten. UV: u laeuft entlang der laengsten Achse (Maserung).
	void box(Mat m, V3 c, V3 half, Col col = {}, float bevel = 0.f, Quat q = {});
	void boxMinMax(Mat m, V3 lo, V3 hi, Col col = {}, float bevel = 0.f) { box(m, (lo + hi) * .5f, (hi - lo) * .5f, col, bevel); }
	// Balken von a nach b mit Querschnitt w x h
	void beam(Mat m, V3 a, V3 b, float w, float h, Col col = {}, float bevel = .015f, V3 up = {0, 0, 1});
	// Rohr/Seil/Stamm: Radius r0 -> r1
	void tube(Mat m, V3 a, V3 b, float r0, float r1, int seg, Col col = {}, bool caps = true);
	void path(Mat m, const std::vector<V3>& pts, float r, int seg, Col col = {}, float r1 = -1); // durchgehende Huelle entlang der Punkte, r1: Radius am Ende
	void quad(Mat m, V3 a, V3 b, V3 c, V3 d, Col col = {}, bool twoSided = false);
	void triFace(Mat m, V3 a, V3 b, V3 c, Col col = {});
	void sphere(Mat m, V3 c, V3 r, int seg, Col col = {});
	// Drehkoerper um lokale Z-Achse: Profil (r, z)
	void lathe(Mat m, V3 c, const std::vector<V2>& prof, int seg, Col col = {}, Quat q = {}, int colSeg = 0); // colSeg > 0: Kollision folgt der Form (Ringe, Kuppeln, runde Stufen), sonst nur ein Kasten
	// Haengendes Seil mit Durchhang
	void rope(V3 a, V3 b, float sag, float r, Col col, int n = 10);
	Col vary(Col c, float amt) { const float k = 1.f + rng.range(-amt, amt); return {c.r * k, c.g * k * (1 + rng.range(-amt, amt) * .15f), c.b * k * (1 + rng.range(-amt, amt) * .25f), c.a}; }
};

} // namespace aether
