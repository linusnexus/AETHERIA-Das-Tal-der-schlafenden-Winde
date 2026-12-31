// Eigene Regie: Hier meldet sich jeder Film an, der nicht von selbst geschnitten wird.
#pragma once
#include "Aether/Film.h"
#include "Aether/Saga.h"

namespace aether {
struct FilmRegie { const char* id; FilmDef (*bau)(const Game&); };            // «szene.<id>» ersetzt den Schnitt dieser Szene, alles andere steht fuer sich
// Fahrten: einzelne Einstellungen, die in den von selbst geschnittenen Film einer Szene kommen. Worte und Leute bleiben, wo sie sind, in Private/Saga/
// Saetze des Erzaehlers ab dieser Stelle laufen gleich ueber der Fahrt; text "*" nimmt den naechsten Satz mit, auch wenn ihn jemand spricht
struct FilmFahrt { const char* id; /* «szene.<id>», nach der Frage «szene.<id>:<Antwort>» oder «szene.<id>:*» */ int zeile; /* vor diesem Satz, 0: ganz am Anfang, statt der Totalen, -1: am Schluss, 100 + n: vor dem n-ten Satz, der nach jeder Antwort kommt */ const char* bezug; /* "": Rahmen des Orts der Szene, "welt": Weltmass, sonst ein Dorf wie "orks" */ V3 von, bis, ziel; float dauer, fov = 50; const char *text = "", *tat = "", *klang = ""; V3 zug{}; };
const std::vector<FilmFahrt>& filmFahrten();                                  // Fahrten.cpp
const std::vector<FilmRegie>& filmRegien();                                   // Regie.cpp
FilmDef filmAuftritt(const Game& g, const std::string& boss);                   // Auftritt.cpp: ein Hueter wacht auf
FilmDef filmAnkunft(const Game& g, const std::string& ort); const char* filmAnkunftHier(const Game& g, V3 p); // Ankuenfte.cpp: der erste Blick auf eine ferne Welt oder das Dorf eines Volks
FilmDef filmBuehne(const Game& g, const std::string& place, const std::vector<SagaCast>& cast); // Leute auf ihren Plaetzen im Rahmen des Orts, die eigene Figur dazu
void filmSchnitt(const Game& g, FilmDef& d, const std::vector<FilmWort>& W, bool auftakt); // haengt Einstellungen fuer diese Worte an
} // namespace aether
