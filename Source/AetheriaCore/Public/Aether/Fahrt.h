// Bewegtes Land: feste Dreiecke in eigener Ruhelage, die als Ganzes fahren und sich an Schwanz und Flossen biegen.
// Wer daraufsteht, wird in Ruhelage mitgenommen (Mover::trag). Die Biegung schiebt nur in der eigenen Hoehe und ist stueckweise gerade:
// so ist sie genau umkehrbar, und die Knochen des Bildes (WalGeo.cpp) machen dieselbe Bewegung.
#pragma once
#include "Aether/Math.h"
#include <memory>
#include <vector>

namespace aether {
struct Collision; struct Contact; struct RayHit;

constexpr int kFahrtK = 5;                                       // Stuetzstellen je Biegung
constexpr float kFahrtX[kFahrtK] = {-13.f, -19.f, -25.f, -31.f, -39.f};  // Schwanz: laengs, nach hinten
constexpr float kFahrtY[kFahrtK] = {8.6f, 13.f, 18.f, 23.f, 29.f};      // Flossen: quer, nach aussen
constexpr float kFahrtVorn = -8.f;                               // davor liegen die Flossen, dahinter der Schwanz

struct FahrtLage { Xf x; float schwanz[kFahrtK] = {}, flosse[kFahrtK] = {}; };
struct AETHERIACORE_API Fahrt {
	std::shared_ptr<const Collision> c; // leer: nichts faehrt
	FahrtLage jetzt, bald; float vor = .05f; // bald: Lage in vor Sekunden, daraus das Tempo
	V3 lo, hi;                            // Umfang in Ruhelage
	bool on() const { return c != nullptr; }
	static float hub(const FahrtLage& l, V3 r);                    // Biegung an einer Stelle der Ruhelage
	V3 innen(V3 welt) const; V3 aussen(V3 ruhe) const;            // Welt <-> Ruhelage
	V3 tempo(V3 welt) const;                                     // wie schnell faehrt diese Stelle
	bool nah(V3 welt, float m) const;                             // liegt im Umfang, um m erweitert
	void ray(V3 o, V3 d, RayHit& r, bool camera) const;            // kuerzt r wie alle andern Teile der Welt
	void capsule(V3 a, V3 b, float r, std::vector<Contact>& out) const;
	bool unter(V3 welt, float tief) const;                         // ist unter dieser Stelle etwas davon
};
} // namespace aether
