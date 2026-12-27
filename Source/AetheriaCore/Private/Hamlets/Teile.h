// Bauteile einzelner Doerfer, die auch die Bitten (Private/Errands) und das Bild brauchen
#pragma once
#include "Aether/Mesh.h"

namespace aether {
// Siebenwimpel: Papierdrache (Kopf nach +X, gebaut fuer L = 3), Band im Wind in Richtung d, Spitze des Mastes i im Rahmen des Dorfs
void papierdrache(Kit& k, V3 p, float yaw, float L, bool hell); void windband(Kit& k, V3 a, V3 d, float L, float w, float phase); V3 mastSpitze(int i);
constexpr V3 kAchterMast{3.5f, 6.95f, 0}; constexpr float kAchterHoch = 12.1f; // hier steht der achte Mast, sobald Flurins Bitte erfuellt ist
// Winterruh: Drehkoerper, Haufen und Leiste aus Schnee
void schneeform(Kit& k, V3 p, const std::vector<V2>& prof, int seg); void schneehaufen(Kit& k, V3 p, float rx, float ry, float h, float seed); void schneeleiste(Kit& k, V3 a, V3 b, float w, float h);
} // namespace aether
