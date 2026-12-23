// Umbrael: Kristallkammer hinter der Grotte, der Schlund hinab und die grosse Hoehle darunter. Orte und Formen; der Fels ist ein Dichtefeld.
#pragma once
#include "Aether/Layout.h"
#include "Aether/Realm.h"
#include <vector>

namespace aether {
struct World; struct Facts; struct Kit; struct WaterHit; struct Updraft;
constexpr V3 kChasm{121.f, 29.5f, 28.f};             // Mitte des Schlunds; z: Boden der Kristallkammer
constexpr float kChasmHole = 4.6f, kChasmR = 12.5f;  // Halbmesser oben am Rand und weiter unten
constexpr V3 kCrystalGate{127.6f, 15.4f, 28.f};      // hier versperren Kristalle den Weg aus der Grotte
constexpr V3 kDeepCore{150.f, 60.f, -396.f}, kLanding{121.f, 29.5f, -396.f}; // Mitte der Hoehle; Landeplatz unter dem Schlund
constexpr float kDeepRX = 150.f, kDeepRY = 125.f;
constexpr V3 kBlackLake{206.f, 86.f, -401.f}; constexpr float kBlackLakeR = 36.f;
constexpr float kDeepFloor = -470.f;                 // darunter ist nichts mehr
AETHERIACORE_API float hollowField(V3 p);            // > 0 Luft, < 0 Fels, ungefaehr Meter; Kammer, Schlund und Hoehle
AETHERIACORE_API float hollowFloor(float x, float y); // Boden der grossen Hoehle, ohne Tropfsteine
AETHERIACORE_API float hollowRoof(float x, float y);
AETHERIACORE_API float hollowRim(float x, float y);   // 0 in der Mitte, 1 an der Wand
AETHERIACORE_API const std::vector<std::vector<V2>>& hollowPaths();
AETHERIACORE_API bool inChasm(V3 p);                 // im Schlund zwischen Tal und Umbrael
void buildHollow(World& w); void deepWorks(World& w, const Facts& f, Kit& k); void deepWater(V3 p, WaterHit& out); void deepDrafts(const Facts& f, std::vector<Updraft>& out);
} // namespace aether
