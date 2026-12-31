// Gemeinschaftshaeuser der drei zugezogenen Voelker: je eines in Heimholz (Elfen), Siebenwimpel (Orks) und Winterruh (Zwerge), mit fuenf Betten und eigenem Baustil. Tuer bei +X, dahin fuehrt auch der Weg.
#pragma once
#include "Aether/Hamlet.h"
#include "Aether/Body.h"

namespace aether {
void stammhaus(Kit& k, const HouseArgs& a);  // Elfen: lebende Staemme im Kreis tragen ein Dach aus Blaettern
void hauerhalle(Kit& k, const HouseArgs& a); // Orks: lange Halle aus Haeuten unter Bogen aus Stosszaehnen, davor das Feuer
void steinhalle(Kit& k, const HouseArgs& a); // Zwerge: Gewoelbe unter einem Huegel, runde Tuer, Esse
// Zug zum Haus: haengt es hinten an ein Dorf an. at: Mitte, deg: dahin zeigt die Tuer, joint: Wegpunkt des Dorfs, weg: Laenge des Wegs vor der Tuer
void volkshaus(HamletDef& d, const HouseKind& art, const char* id, const char* name, V2 at, float deg, const char* joint, float weg);
struct Zuzug { const char* name; Volk volk; const char *tracht /* Garnitur wie dressIn */, *haar, *bart /* leer: ohne oder gewuerfelt */; }; const Zuzug* zuzug(const std::string& name); // nullptr: wer schon immer hier wohnt
std::vector<Zuzug> trachtElfendorf(); std::vector<Zuzug> trachtOrkdorf(); std::vector<Zuzug> trachtZwergenstadt(); // Volk, Kleider, Haar und Bart der Leute in den Doerfern der Voelker (Folk/Elfen.cpp, Orks.cpp, Zwerge.cpp)
std::vector<FolkDef> folkElfen(); std::vector<FolkDef> folkOrks(); std::vector<FolkDef> folkZwerge();
} // namespace aether
