// Pflanzen, Felsen und Bodenleben im Land um das Tal: Arten mit ihren Gestalten und die Regel, was wo waechst.
// Reine Funktionen ohne Zustand: gleiche Kachel, gleiches Ergebnis. Das alte Tal behaelt seine eigenen Pflanzen (World::buildFlora).
// Arten anmelden und Gestalten bauen: Private/Flora/<Gebiet>.cpp, Werkzeug dazu in Private/Flora/Grow.h
#pragma once
#include "Aether/Mesh.h"

namespace aether {
enum class Land : uint8_t; // Outland.h

enum class PlantLayer : uint8_t { Tree, Shrub, Rock, Mark /* Wahrzeichen, hoechstens eines je Kachel */, Herb /* Farn, Blumen, Kleinkram */, Turf /* Grasteppich, nur aus turfTile */, Count };
struct PlantKind {
	const char* id; Land land; int variants;     // "nebel.moostanne"; Gestalten 0 .. variants - 1
	float r, h;                                  // Halbmesser und Hoehe der ganzen Gestalt bei Groesse 1
	bool solid;                                  // haelt auf: stem > 0 als Zylinder, sonst mit den Dreiecken aus Geo::col
	bool sway;                                   // geht im Wind
	float far;                                   // Sichtweite in m, dahinter weglassen
	float stem = 0;                              // Halbmesser des Stamms am Boden
	PlantLayer layer = PlantLayer::Herb;
	Col glow{0, 0, 0, 0};                        // Licht, das die Pflanze nachts wirft; a Staerke, 0 keines
};
struct PlantSet { std::vector<PlantKind> kinds; };                          // je Gebiet
AETHERIACORE_API const std::vector<PlantKind>& plantKinds();                // alle, feste Reihenfolge
AETHERIACORE_API const PlantSet& plantSet(Land land); AETHERIACORE_API int plantKind(const std::string& id); // Nummer in plantKinds(), -1 unbekannt

// Ursprung am Boden, +Z hoch. lod 0 nah, 1 mittel: rund ein Viertel der Dreiecke bei gleichem Umriss. Geo::col nur bei fester Gestalt ohne Stamm, in beiden Stufen gleich
AETHERIACORE_API void growPlant(int kind, int variant, int lod, Geo& out);

struct Plant { uint16_t kind = 0, variant = 0; V3 p; float yaw = 0, scale = 1; Quat lean; Col tint; };
inline Xf plantXf(const Plant& q) { return {q.p, (q.lean * qYaw(q.yaw)).normalized()}; } // dazu q.scale
// Kachel von 160 m aus Outland.h (ix, iy 0 .. kLandTiles - 1). big: Baeume, Straeucher, Felsen, Wahrzeichen; small: alles aus PlantLayer::Herb. Beide werden angehaengt
AETHERIACORE_API void plantTile(int ix, int iy, std::vector<Plant>& big, std::vector<Plant>& small);
AETHERIACORE_API float sichtRand(const Plant& p); // so weit um ihre Mitte sieht man die Pflanze am Boden, in m; 0: faellt nicht auf
constexpr float kTurfTile = 40; // Rasen: Kacheln 0 .. 63 je Richtung, nur nahe um den Betrachter
AETHERIACORE_API void turfTile(int cx, int cy, std::vector<Plant>& out);
} // namespace aether
