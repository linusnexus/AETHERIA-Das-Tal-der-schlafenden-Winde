// Die Landkarte als Stickerei: Kacheln, gezeichnet aus der echten Hoehenfunktion. Reine Rechnung ohne Spielstand; im Browser laeuft sie in einem eigenen Faden.
// Blatt: oben ist +X (dort geht die Sonne auf), rechts +Y. Rechts vom Blick nach +X liegt +Y, darum dreht sich der Pfeil auf der Karte wie die Figur im Bild.
#pragma once
#include "Aether/Outland.h"

namespace aether {
enum class MapLeaf : uint8_t { Land, Sky, Deep, Sturm, Kristall, Stadt, Spiegel, Leere, Gerippe, Archiv, Mond, Count }; // Tal und Laender, Elysara, Umbrael; ab Sturm Plaene der Orte hinter den Portalen, ihre Hoehen kommen ueber mapPlan. Gleiches Mass, gleiche Lage
constexpr float kMapHalf = 1280.f; constexpr int kMapPx = 256, kMapZooms = 7; // Stufe z: 2^z mal 2^z Kacheln, ein Bildpunkt sind 10 / 2^z Meter
constexpr float kMapCell = 40.f; constexpr int kMapCells = 64;                // Raster des Erkundeten, Zelle = Zeile * kMapCells + Spalte auf dem Blatt
inline V2 mapUv(V2 p) { return {p.y + kMapHalf, kMapHalf - p.x}; }           // Meter auf dem Blatt, u nach rechts, v nach unten
inline V2 mapXy(V2 uv) { return {kMapHalf - uv.y, uv.x - kMapHalf}; }
inline int mapCellAt(V2 p) { const V2 q = mapUv(p); return std::clamp(int(q.y / kMapCell), 0, kMapCells - 1) * kMapCells + std::clamp(int(q.x / kMapCell), 0, kMapCells - 1); }
struct MapKnown { std::vector<uint8_t> cell; }; // leer: alles gestickt. Sonst kMapCells^2 Werte: 0 blosses Tuch, 1 vorgezeichnet, 2 gestickt

AETHERIACORE_API void mapPlan(MapLeaf s, V2 lo, float cell, int nx, int ny, float lake /* Wasserspiegel oder -1e9 */, std::vector<float> h /* zeilenweise nach +y, -1e9 ohne Boden */); // vor der ersten Kachel eines Plans
// rgba: kMapPx * kMapPx * 4 Bytes, nicht vormultipliziert. Durchsichtig heisst: hier schaut das Tuch hervor
AETHERIACORE_API void mapTile(MapLeaf s, int z, int tx, int ty, const MapKnown* known, uint8_t* rgba);
AETHERIACORE_API std::vector<std::vector<V2>> mapOutline(MapLeaf s, int land); // Umriss eines Flickens, geschlossen und geglaettet, in Welt-Koordinaten. land: Nummer aus Land; beim Himmel die Insel, in der Tiefe 0
AETHERIACORE_API float mapGround(float x, float y);                          // Bodenhoehe, wie die Karte sie sieht (ohne Bauten)
AETHERIACORE_API float mapWater(float x, float y);                           // Wasserspiegel oder -1e9
} // namespace aether
