// Hochlaub, Akt IV: alle Lichter gehen in einer Welle von unten nach oben an, dann ziehen Laternen die Treppen und Bruecken herunter zur Lichtung.
// Geschaltet vom Fakt hochlaub.licht: 0 wie immer, 1 dunkel bis auf einen Rest, 2 die Welle. Seit wann, weiss nur die Darstellung.
#pragma once
#include "Aether/Mesh.h"

namespace aether {
struct Game;
constexpr float kWelleZeit = 7.f, kWelleHoch = 76.f, kWelleWeit = 78.f, kLichtRest = .14f; // s, m ueber der Lichtung, Halbmesser, was im Dunkeln bleibt
struct AETHERIACORE_API Lichterzug {
	int stand = 0; float t = 0; // Fakt beim letzten Bild, s seit dem Wechsel
	void tick(const Game& g, float dt);
	struct Kopf { V3 mitte; /* z: bis hier hinauf brennt es, Welt */ float rest = 1; }; // liest auch der Stoff im Browser (uLichter)
	Kopf kopf() const; float an(V3 p) const; // Anteil eines Lichts an diesem Ort: 1 wie immer
	V3 mitte() const;                                // Mitte der Lichtung, Welt
	struct Traeger { V3 p; float yaw = 0, tempo = 0 /* m/s, 0: steht am Kreis */, gang = 0 /* Schrittwinkel */; int art = 0 /* 3: ein Kind */; uint32_t id = 0; };
	std::vector<Traeger> leute(const Game& g) const; // wer jetzt mit einer Laterne unterwegs ist oder am Kreis steht; gezeichnet in Hamlets/Laternenleute.cpp
	void bau(const Game& g, V3 eye, Geo& out) const; // schwebende Tropfen und das Glas der nahen Laternen, Weltkoordinaten
	std::vector<std::vector<V3>> zug; // je Baum der Weg von zuoberst bis an die Lichtung
	std::vector<Xf> glas;             // nahe Laternen dieses Bildes, setzt die Buehne
private:
	std::vector<Traeger> liste; std::vector<float> start; std::vector<int> platzAmKreis; // einmal beim Beginn der Welle: Art und Versatz, Stelle am Weg, Reihenfolge der Ankunft
};
} // namespace aether
