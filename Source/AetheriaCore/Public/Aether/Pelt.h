// Haut und Fell: Knochen und Muskeln verschmelzen zu einer durchgehenden Haut, Haarbueschel folgen dem Strich.
// Gebaut wird einmal je Art. Danach bewegen nur noch die Knochen, die Dreiecke bleiben je Stufe dieselben.
#pragma once
#include "Aether/Mesh.h"
#include <functional>

namespace aether {
// Felder von Mat::Fur: uv.x = Feld * 4 + x, uv.y = Saat * 4 + y. Vertrag mit Shaders/AetherSurface.ush
enum class FurUv : uint8_t { Tuft /* Haarbueschel, y -1 Wurzel, 1 Spitze; Saat ab 8 leuchtet */, Skin /* Unterfell, uv in Metern */, Horn, Wet /* Nase, Lidrand */, Eye /* Alpha: Pupille rund, senkrecht, waagrecht; Saat 1 leuchtet */, Vane /* Feder; Saat 0 und 1 gebaendert */ };

struct Muscle { // Kapsel zwischen zwei Punkten der Ruhelage
	uint8_t bone = 0; V3 a, b; float ra = .1f, rb = .1f, flat = 1 /* Breite zu Hoehe */, k = .03f /* Rundung zum Nachbarn */, soft = .03f /* wie weit die Bewegung ausstrahlt */; bool cut = false /* nimmt weg */;
};
struct PeltSpot { V3 p, n; int bone; };                                    // Stelle in Ruhelage
struct PeltLook { V3 flow{-1, 0, 0}; float len = .02f, wide = .01f, dense = 1, lift = .25f; bool glow = false; }; // Fellstrich, Laenge, Breite und Dichte der Bueschel
struct Anatomy {
	std::vector<V3> joint; std::vector<Muscle> m; float cell = .008f, fine = .004f; V3 fineLo, fineHi; /* feiner Bereich: der Kopf */ float seam = 1e9f; /* Hoehe der Maulspalte */ int tri[3] = {9000, 2600, 800}; int tufts = 3000;
	std::function<Col(const PeltSpot&)> paint; std::function<PeltLook(const PeltSpot&)> groom;
};
struct BoneMix { uint8_t b[4] = {0, 0, 0, 0}; float w[4] = {1, 0, 0, 0}; };
struct PeltV { V3 p, n; BoneMix b; float u = 0, v = 0; Col c; };
struct Tuft { V3 p, n, f, s; BoneMix b; float len = 0, wide = 0, lift = 0; Col root, tip; uint8_t seed = 0; };

struct AETHERIACORE_API Pelt {
	struct Stage { std::vector<PeltV> v; std::vector<uint32_t> i; } lod[3]; std::vector<Tuft> tufts; std::vector<V3> joint; std::vector<Muscle> m;
	float dist(V3 p) const; V3 normal(V3 p, float e = .002f) const; V3 surface(V3 from, V3 dir, float far) const; // Hautpunkt in Richtung dir
	// pose: Lage jedes Knochens in der Welt, Z: Groesse des Tiers
	void skin(const std::vector<Xf>& pose, float Z, int stage, Mesh& out) const; void fur(const std::vector<Xf>& pose, float Z, float share, float wide, float bristle, Mesh& out, FurUv kind = FurUv::Tuft) const;
};
AETHERIACORE_API Pelt growPelt(const Anatomy& a);
} // namespace aether
