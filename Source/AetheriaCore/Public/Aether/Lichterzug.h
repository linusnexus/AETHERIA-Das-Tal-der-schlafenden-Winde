// Hochlaub, Akt IV: alle Lichter gehen in einer Welle von unten nach oben an, dann ziehen Laternen die Treppen und Bruecken herunter zur Lichtung.
// Geschaltet vom Fakt hochlaub.licht: 0 wie immer, 1 dunkel bis auf einen Rest, 2 die Welle. Seit wann, weiss nur die Darstellung.
#pragma once
#include "Aether/Mesh.h"

namespace aether {
struct Game;
constexpr float kWelleZeit = 7.f, kWelleHoch = 76.f, kWelleWeit = 78.f, kLichtRest = .05f; // s, m ueber der Lichtung, Halbmesser, was im Dunkeln bleibt
struct AETHERIACORE_API Lichterzug {
	int stand = 0; float t = 0; // Fakt beim letzten Bild, s seit dem Wechsel
	void tick(const Game& g, float dt);
	struct Kopf { V3 mitte; /* z: bis hier hinauf brennt es, Welt */ float rest = 1; }; // liest auch der Stoff im Browser (uLichter)
	Kopf kopf() const; float an(V3 p) const; // Anteil eines Lichts an diesem Ort: 1 wie immer
	void bau(const Game& g, V3 eye, Geo& out) const; // schwebende Tropfen und Traeger, Weltkoordinaten
	std::vector<std::vector<V3>> zug; // je Baum der Weg von zuoberst bis an die Lichtung
};
} // namespace aether
