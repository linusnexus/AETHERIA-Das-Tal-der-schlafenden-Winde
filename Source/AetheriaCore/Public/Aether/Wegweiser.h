// Wegweiser: fuehrt ueber Strassen und Pfade zum Ziel, fuer Minikarte, Karte und das Zeichen am Wegrand. Querfeldein geht es nur, wo kein Weg ist oder der Umweg zu gross waere
#pragma once
#include "Aether/Math.h"
#include <string>
#include <vector>

namespace aether {
struct Game; struct World; struct Facts;
struct Wegzug { std::vector<V2> p; /* von der Figur bis zum Ziel */ std::vector<uint8_t> quer; /* quer[i]: von p[i] nach p[i + 1] liegt kein Weg */ float lang = 0; bool an() const { return p.size() > 1; } };
AETHERIACORE_API Wegzug wegweiser(const World& w, const Facts& f, V3 von, V3 bis); // leer, wenn beide nicht auf demselben Blatt liegen. Gebiete hinter dem Sturm meidet er
AETHERIACORE_API V2 wegVoraus(const Wegzug& z, float m);                           // Punkt so viele Meter weiter auf dem Zug
AETHERIACORE_API float wegBoden(const World& w, V3 bei, V2 p);                        // Boden dort, auf dem Blatt, auf dem jemand bei «bei» steht; ohne Boden dessen Hoehe
struct Wohin { const char* art = ""; /* marke, gesuch, ziel; leer: nichts auf diesem Blatt */ V3 p; std::string name; };
AETHERIACORE_API Wohin wohin(const Game& g, int pl);                               // die eigene Marke zuerst, dann das verfolgte Gesuch, sonst die Geschichte
AETHERIACORE_API const Wegzug& wegJetzt(const Game& g, int pl, Wohin* ziel = nullptr); // der laufende Zug, neu gesucht nach vier Metern oder mit neuem Ziel
} // namespace aether
