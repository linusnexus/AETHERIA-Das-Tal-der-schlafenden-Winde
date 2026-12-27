// Karte: Blaetter, Spur (wo schon jemand war), was davon bekannt ist, eigene Marke. Das Verzeichnis der Orte steht in Region.h (mapData), gezeichnet wird in MapPaint.h.
// Fakten: spur.<blatt>.<zeile>.<haelfte> 16 Zellen als Bits, gemeinsam fuer alle Mitspielenden. p.<spieler>.marke Blatt + 1, p.<spieler>.marke.x und .y ihr Ort. Alte Staende haben beides nicht, dort zaehlen nur Orte und Gebiete
#pragma once
#include "Aether/Fern.h"
#include "Aether/MapPaint.h"

namespace aether {
struct Game; struct Facts;
// Blatt 0 Tal und Laender, 1 Elysara, 2 Umbrael, danach die Orte hinter den Portalen in der Reihenfolge von Fern
constexpr int kMapSheets = 3 + int(Fern::Count) - 1; constexpr float kTrailCell = 80.f; constexpr int kTrailCells = 32;
AETHERIACORE_API int mapSheet(V3 p); inline Fern sheetFern(int b) { return b < 3 ? Fern::Kein : Fern(b - 2); }
AETHERIACORE_API const char* sheetName(int b);
AETHERIACORE_API bool sheetOpen(const Facts& f, int b);                    // war schon jemand dort

AETHERIACORE_API bool trailMark(Facts& f, V3 p);                           // wahr: hier war noch niemand. Hinter den Portalen gibt es keine Spur, dort gilt der ganze Plan
AETHERIACORE_API bool trailAt(const Facts& f, int b, V2 p);
AETHERIACORE_API MapKnown mapKnown(const Game& g, int pl, int b);          // 0 blosses Tuch, 1 vorgezeichnet, 2 gestickt

struct MapMark { bool on = false; int sheet = 0; V3 p; };
AETHERIACORE_API MapMark mapMark(const Game& g, int pl);                   // Auftrag: {Ord::Use, "marke", Blatt, {x, y}} setzt sie, {Ord::Use, "marke.weg"} nimmt sie weg. Wer ankommt, braucht sie nicht mehr
AETHERIACORE_API float mapFloor(const Game& g, int b, float x, float y);   // Boden auf diesem Blatt, fuer Marke und Kompass. -1e9: hier ist nichts

// Hoehen eines Orts hinter einem Portal, grob, fuer den Plan. h: -1e9 ohne Boden
struct MapField { V2 lo; float cell = 4; int nx = 0, ny = 0; float lake = -1e9f; std::vector<float> h; };
AETHERIACORE_API MapField mapField(Fern f);
} // namespace aether
