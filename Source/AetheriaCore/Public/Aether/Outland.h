// Land um das Tal: acht Gebiete, jedes mit eigener Geologie, als reine Funktion von (x, y). Bis zum alten Inselrand (263 bis 306 m) gilt weiter Terrain.
#pragma once
#include "Aether/Mesh.h"

namespace aether {
enum class Land : uint8_t { Tal, Nebel, Kueste, Gras, Dorn, Glas, Frost, Asche, Uhr, Count };
constexpr size_t kLands = size_t(Land::Count);
constexpr float kLandR = 1230, kLandTile = 160, kLandCell = 2.5f; constexpr int kLandTiles = 16; // 16 x 16 Kacheln, Ecke bei -1280; die inneren 4 x 4 sind das alte Tal
constexpr float kLandHalf = kLandTile * float(kLandTiles) * .5f, kSeaZ = 9.f;                      // Spiegel des Westmeers; alles Land liegt darueber
struct LandDef { const char* id; const char* name; V2 mid; float base; int lo, hi; const char* village; };
AETHERIACORE_API const LandDef& landDef(Land l);

AETHERIACORE_API float outland(float x, float y);                     // Hoehe ausserhalb, schliesst stetig an heightFn an; jenseits von landEdge der Abbruch ins Wolkenmeer
AETHERIACORE_API float landHeight(float x, float y);                  // dieselbe Hoehe auf den Dreiecken des feinsten Netzes (Zelle 2.5 m, Diagonale wie im Tal): das ist der Boden, auf dem man steht
AETHERIACORE_API void landGrid(int ix, int iy, float* h);             // 65 x 65 Hoehen einer Kachel, zeilenweise nach +y; Rand gleich dem Nachbarn
AETHERIACORE_API float landEdge(float ang);                           // Halbmesser des Weltrands in dieser Richtung
AETHERIACORE_API void landMix(float x, float y, float w[kLands]);     // Gewichte, Summe 1
AETHERIACORE_API Land landAt(float x, float y);                       // groesstes Gewicht

struct LandSite { const char* id; const char* kind; /* dorf arena lager riss tor rast stein wasser */ V2 p; float r; float z; Land land; float yaw; /* zum Weg hin */ float saum = 0; /* so weit ueber r hinaus glaettet er das Gelaende, 0: wie bei seiner Art ueblich */ float hang = 0; /* so steil darf es dahinter steigen und fallen, 0: ueblich */ };
AETHERIACORE_API const std::vector<LandSite>& landSites();            // eingeebnete Plaetze, Hoehe schon eingerechnet. Kennung der Arenen = Kennung des Hueters
AETHERIACORE_API const LandSite* landSite(const std::string& id);
struct LandWay { std::vector<V2> pts; float w; };                     // w = halbe Breite; Hoehe ueber landHeight
AETHERIACORE_API const std::vector<LandWay>& landWays();              // Wege zwischen Toren, Doerfern, Arenen
struct LandRiver { const char* id; std::vector<V3> pts; std::vector<float> w; }; // z = Wasserspiegel, faellt immer; w = halbe Breite
AETHERIACORE_API const std::vector<LandRiver>& landRivers();

AETHERIACORE_API float seaAt(float x, float y);                       // Wasserspiegel (Meer, Seen, Fluesse) oder -1e9
AETHERIACORE_API float lavaAt(float x, float y);                      // Spiegel der Glut in den Aschelanden oder -1e9
AETHERIACORE_API float glutAt(float x, float y);                      // 1 mitten in einer gluehenden Spalte der Aschelande .. 0 daneben: wer darin steht, verbrennt
AETHERIACORE_API float dornAt(float x, float y);                      // 1 im Dornicht des Dornenwalds .. 0 daneben: es sticht
AETHERIACORE_API float scherbAt(float x, float y);                    // 1 auf einem Kamm aus stehenden Scherben im Glasgrat .. 0 daneben: er schneidet
AETHERIACORE_API float spaltAt(float x, float y);                     // 1 ueber einer offenen Gletscherspalte der Frostgipfel .. 0 daneben: der Schnee darueber traegt nicht
AETHERIACORE_API Col landTint(float x, float y, float z, V3 n);       // Bodenfarbe (linear), a = 1 Fels .. 0 weicher Boden
AETHERIACORE_API float landWet(float x, float y);                     // 0 trocken .. 1 am und im Wasser
AETHERIACORE_API void landTile(int ix, int iy, int lod, Geo& out);    // Gelaende einer Kachel (lod 0: 2.5 m, 1: 5 m, 2: 10 m, 3: 40 m) mit Schuerze gegen Ritzen; Wasser liegt in Mat::Water
} // namespace aether
