// Haeuser und Stuecke der Schmiedefeste. Tuer oder Eingang immer bei +X, erster Wegpunkt «vor».
#pragma once
#include "OrkTeile.h"

namespace aether::ork {
void rippenhalle(Kit& k, const HouseArgs& a);    // Festhalle in einem Drachengerippe, man geht durch das Maul hinein
void wohnburg(Kit& k, const HouseArgs& a);       // runde Mauer aus Basaltsaeulen, Dach aus Haeuten
void wohnturm(Kit& k, const HouseArgs& a);       // groesser, mit Treppe aussen und Dachterrasse
void beutezelt(Kit& k, const HouseArgs& a);      // Laden
void gastzelt(Kit& k, const HouseArgs& a);       // Rast
void freischmiede(Kit& k, const HouseArgs& a);   // Esse, Ambosse, Hammerwerk mit Tretrad, daneben die Kammer des Schmieds
void torhaus(Kit& k, const HouseArgs& a); void palisadeA(Kit& k, const HouseArgs& a); void palisadeB(Kit& k, const HouseArgs& a); void auslass(Kit& k, const HouseArgs& a);
void grube(Kit& k, const HouseArgs& a); void schlot(Kit& k, const HouseArgs& a); void trommelplatz(Kit& k, const HouseArgs& a); void trophaeenpfahl(Kit& k, const HouseArgs& a); void feuerpfahl(Kit& k, const HouseArgs& a);
void gerbrahmen(Kit& k, const HouseArgs& a); void vorrat(Kit& k, const HouseArgs& a); void knochenlager(Kit& k, const HouseArgs& a);
void ascheweg(Kit& k, Kit& fein, const std::vector<V3>& p, float breit, bool spuren, float hoch); void aschewege(Kit& k, const HouseArgs& a); void fahrweg(Kit& k, const HouseArgs& a); void kohlehaufen(Kit& k, const HouseArgs& a); void fassgruppe(Kit& k, const HouseArgs& a); void waffenstand(Kit& k, const HouseArgs& a); void pferch(Kit& k, const HouseArgs& a); void holzstapel(Kit& k, const HouseArgs& a); void karren(Kit& k, const HouseArgs& a); void zaun(Kit& k, const HouseArgs& a); void uebungspuppe(Kit& k, const HouseArgs& a); void trockengestell(Kit& k, const HouseArgs& a); void wegmal(Kit& k, const HouseArgs& a); void wegschale(Kit& k, const HouseArgs& a); // OrkHof.cpp
void festeplatz(Kit& k, const HouseArgs& a);     // Dorfmitte: Feuer, Wege, Lavarinne, Bruecke
constexpr float kPalR = 46.5f, kPalW = 14.f /* Grad je Stueck */;
} // namespace aether::ork
namespace aether { HamletDef hamletOrkdorf(); } // OrksBau.cpp
