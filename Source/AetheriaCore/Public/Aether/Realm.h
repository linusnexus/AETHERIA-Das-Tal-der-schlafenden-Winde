// Drei Welten in einem Raum: Elysara ueber den Wolken, Laerchenfall, Umbrael unter dem Fels. Allein die Hoehe entscheidet, wo jemand ist;
// Spielstand und gemeinsames Spiel brauchen darum kein eigenes Feld dafuer.
#pragma once
#include "Aether/Math.h"

namespace aether {
enum class Realm : uint8_t { Valley, Sky, Deep, Count };
constexpr float kDeckZ = 236.f;    // Mitte der Wolkendecke zwischen Tal und Himmel
constexpr float kDeckHalf = 26.f;  // so dick ist der Nebel darin nach oben und unten
constexpr float kDeepZ = -60.f;    // Grenze zu Umbrael, im Schlund unter der Grotte
constexpr float kSkyR = 600.f, kDeepR = 400.f, kValleyR = 312.f; // Rand je Welt, waagrecht
inline Realm realmAt(float z) { return z > kDeckZ ? Realm::Sky : z < kDeepZ ? Realm::Deep : Realm::Valley; }
inline Realm realmAt(V3 p) { return realmAt(p.z); }
AETHERIACORE_API const char* realmName(Realm r);

// Luft an der Kamera: dieselben Zahlen fuer Vorschau und Unreal
struct Air {
	float heaven = 0, abyss = 0;   // 0..1, weich ueber die Hoehe
	float veil = 0;                // 1: mitten in der Wolkendecke
	float night = 0, over = 0;     // Nacht und Bewoelkung, wie sie die Shader bekommen
	float wind = 1;                // Staerke, mit der Gras und Laub sich wiegen
	Col sun, fog; float fogK = 0;  // Sonnen- oder Mondlicht (Farbe mal Staerke), Nebelfarbe und Dichte je Meter
};
AETHERIACORE_API Air airAt(V3 cam, V3 sunDir, float hour, float rain, float cloud, float dusk = 0); // dusk: Sonnenfinsternis ueber dem Sonnenrad
} // namespace aether
