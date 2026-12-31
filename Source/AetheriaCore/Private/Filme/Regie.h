// Eigene Regie: Hier meldet sich jeder Film an, der nicht von selbst geschnitten wird.
#pragma once
#include "Aether/Film.h"
#include "Aether/Saga.h"

namespace aether {
struct FilmRegie { const char* id; FilmDef (*bau)(const Game&); };            // «szene.<id>» ersetzt den Schnitt dieser Szene, alles andere steht fuer sich
const std::vector<FilmRegie>& filmRegien();                                   // Regie.cpp
FilmDef filmBuehne(const Game& g, const std::string& place, const std::vector<SagaCast>& cast); // Leute auf ihren Plaetzen im Rahmen des Orts, die eigene Figur dazu
void filmSchnitt(const Game& g, FilmDef& d, const std::vector<FilmWort>& W, bool auftakt); // haengt Einstellungen fuer diese Worte an
} // namespace aether
