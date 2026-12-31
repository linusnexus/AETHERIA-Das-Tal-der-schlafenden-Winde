// Die Stadt der Zwerge liegt unter dem Gelaende der Frostlande. Hier steht, wo der Boden des Landes offen ist und welche Punkte im Berg liegen.
// Alles andere (Hallen, Galerien, Bruecken) ist gewoehnlicher Bau mit eigener Kollision und steht in Private/Hamlets/Zwerg*.cpp.
// Diese Fragen laufen je Bild sehr oft: zuerst ein Kasten, dann erst das Genaue. Ausserhalb des Kastens aendert sich nichts.
#pragma once
#include "Aether/Outland.h"

namespace aether {
struct World;
constexpr V2 kBergVor{-312.f, 1034.f}; constexpr float kBergR = 16.f; // Mitte und Halbmesser des Vorplatzes, zugleich der Platz «dorf.zwerge» in Outland.cpp. Rahmen der Stadt: +X nach Westen zum Zugang, der Berg liegt bei -X
constexpr float kBergX0 = -331.f, kBergX1 = -198.f, kBergY0 = 978.f, kBergY1 = 1090.f; // Kasten um Vorplatz und Stadt
// Zellen des 2.5-m-Netzes, die offen sind: Tor und Balkon. Sie liegen ganz im Grundriss des Torbaus.
constexpr int kLochI = 393, kLochJ = 923, kLochNI = 6, kLochNJ = 5; // x -297.5 .. -282.5, y 1027.5 .. 1040
constexpr bool bergLoch(int i, int j) { return unsigned(i - kLochI) < unsigned(kLochNI) && unsigned(j - kLochJ) < unsigned(kLochNJ); }
constexpr bool bergKasten(float x, float y) { return x > kBergX0 && x < kBergX1 && y > kBergY0 && y < kBergY1; }
constexpr float kLochX0 = float(kLochI) * kLandCell - kLandHalf, kLochX1 = kLochX0 + float(kLochNI) * kLandCell, kLochY0 = float(kLochJ) * kLandCell - kLandHalf, kLochY1 = kLochY0 + float(kLochNJ) * kLandCell;
AETHERIACORE_API bool bergTief(V3 p);   // im Kasten: unter der Decke des Bergs oder im Torbau
constexpr V2 kSchachtMitte{kBergVor.x + 76.f, kBergVor.y}; constexpr float kSchachtBecken = 11.8f, kSchachtSpiegel = -17.5f; // grosser Schacht: Halbmesser des Beckens, Wasserspiegel ueber dem Vorplatz (dieselben Masse in Hamlets/Zwerg.h, geprueft in ZwergSchacht.cpp)
AETHERIACORE_API float bergSpiegel(); // Wasserspiegel des unterirdischen Flusses in Weltkoordinaten
AETHERIACORE_API float bodenBei(const World& w, V3 p); // wie World::ground, aber wer im Berg steht, bekommt den Boden der Stadt unter seinen Fuessen und nicht das Gelaende ueber seinem Kopf. Fuer alle, die ihre Hoehe z kennen
inline bool bergInnen(V3 p) { return bergKasten(p.x, p.y) && bergTief(p); }
inline float bergAnteil(V3 p) { return bergInnen(p) ? smooth(kLochX0 + 3.f, kLochX0 + 19.f, p.x) : 0.f; } // 0 im Freien und im Tor, 1 ab der Saeulenhalle: so weit gelten Himmel, Wetter und Tageszeit nicht mehr
// Das Tor im Berg: zwei Steinfluegel, die seitlich in die Wand laufen. 1 offen (immer, ausser ein Film stellt es), 0 zu. Der Spalt misst 8 m mal diesen Wert; ab gut einem halben Meter passt eine Figur hindurch
AETHERIACORE_API float& bergTor(); struct Game; struct DynBox; void bergMoves(World& w, const Xf& at); bool bergLage(const Game& g, V3 auge, const std::string& id, Xf& l); void bergBoxen(const Game& g, std::vector<DynBox>& B); // Fluegel, Wasserrad, Fingerhut (Hamlets/ZwergeBau.cpp), gerufen aus Fahrwerk.cpp
} // namespace aether
