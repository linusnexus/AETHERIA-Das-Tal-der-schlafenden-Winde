// Bauteile der drei Voelker, aus den Gemeinschaftshaeusern (Volkshaus.cpp) auch fuer ihre eigenen Doerfer. Rahmen und Einheiten wie in Carve.h.
#pragma once
#include "Carve.h"

namespace aether::volkswerk {
// ---- allgemein
void flaeche(Kit& k, Mat m, int nu, int nv, const std::function<V3(float, float)>& f, const std::function<Col(float, float, V3)>& c, int seite = 1, float uv = 1.f, int grob = 0); // glatte Flaeche ueber (u, v) in [0, 1]. Sichtseite: Kreuz aus u- und v-Richtung; seite 1 nur sie, -1 nur die Rueckseite, 0 beide. Kollision auf jedem grob-ten Punkt
void brocken(Kit& k, V3 c, V3 r, uint32_t seed, Mat m, Col f); // Stein in einer Farbe. rock() allein ist nur fuer Mat::Rock: bei jedem anderen Stoff faerbt es knallrot
V3 spline(const std::vector<V3>& p, float t); void lampe(HousePlan& p, const Kit& k, V3 at, Col c, float r, float s, bool innen);
// ---- Elfen: helles, gewachsenes Holz, Laub, Harzlicht
const Col kSilber = hex(0x9aa392), kRinde = hex(0x7d8478), kHellholz = hex(0xc0a880), kInnen = hex(0xb8a888), kLicht = hex(0xb9f0d2);
void tropfen(Kit& k, HousePlan& p, V3 at, float schnur, float s, bool innen, float r, float kraft = .9f, Col licht = hex(0xc8f2cf)); // Harztropfen, der leuchtet, haengt an at
struct Blattdach { std::vector<V3> prof; /* (Halbmesser, 0, Hoehe) von der Traufe zur Spitze */ float R; V3 at(float t, float a, float h = 0) const; };
void blatt(Kit& k, V3 a, V3 b, V3 s, V3 n, Col c); void blattdach(Kit& k, Kit& away, const Blattdach& D, int reihen); // Schindel in Blattform; rundes Dach daraus
void spitzbogen(Kit& k, float x, float z0, float hw, float h, float y, Col c, float r = .045f); void ranke(Kit& k, const std::vector<V3>& p, float r, int blaetter, float s); void moos(Kit& k, V3 p, float r, float h);
void pfosten(Kit& k, V3 a, float h, float r, Col c); void nest(Kit& k, HousePlan& P, V3 p, float yaw, Col decke, Col rinde, bool licht); void harfe(Kit& k, V3 p, float yaw); void astregal(Kit& k, V3 p, float yaw, Col c); // geschnitzter Pfosten, Schlafnische (Kopf bei -X), Standharfe, Wandregal aus zwei Aesten
// ---- Orks: Haeute, Hauer, Pfaehle, offenes Feuer
const Col kBein = hex(0xd6c8a8), kHaut = hex(0x7d5c40), kSparren = hex(0x5c4430), kPfahl = hex(0x6b5038), kAscheO = hex(0x4a443e);
void hauer(Kit& k, const std::vector<V3>& p, float r, int sub = 3); void pelz(Kit& k, V3 p, float yaw, float s, Col c); void feuerkreis(Kit& k, HousePlan& p, V3 at, float r, bool innen); void trommel(Kit& k, V3 p, float r, float h, Col c);
// ---- Zwerge: behauener Stein, Messing, Grubenlicht
const Col kFels = hex(0x7e8288), kFelsDunkel = hex(0x5d6168), kMessing = hex(0xb08a45), kKohle = hex(0x3b3a3c), kEiche = hex(0x7a5636);
void bogenstein(Kit& k, float x, float z, float r0, float r1, float a0, float a1, int n, float y, float t, Col c); void grubenlampe(Kit& k, HousePlan& p, V3 at, float kette, bool innen, float r);
} // namespace aether::volkswerk
