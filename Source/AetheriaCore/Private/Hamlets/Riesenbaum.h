// Riesenbaeume der Elfen: Stamm mit Stuben darin, Ebenen auf den Aesten, Wendeltreppen, Kronen. Rahmen: Stammmitte, +X zeigt zur Dorfmitte, Winkel im Bogenmass gegen den Uhrzeigersinn.
#pragma once
#include "Volkswerk.h"
#include "../Flora/Grow.h"

namespace aether::elfen {
constexpr float kSteig = .62f, kStufe = .20f, kLauf = 2.0f; // Treppe: Hoehe je Meter Lauf, Stufenhoehe, Breite ab Rinde
struct Lappen { float a, weit, hoch, w = .20f; };                 // Brettwurzel: Richtung, wie weit sie vorsteht, wie hoch sie reicht, halbe Breite (rad)
struct Loch { float a, z, hw, h; int art = 2; const char* name = ""; }; // Oeffnung im Stamm. art 0 Tuer mit Blatt, 1 offener Bogen, 2 Fensterschlitz
struct Stamm {
	float r = 4, H = 60, oben = 40; uint32_t saat = 1; std::vector<Lappen> lappen; std::vector<Loch> loch;
	float R(float z) const { return r * (1 - .38f * std::pow(sat(z / (.62f * H)), 1.3f)) * (1 + .09f * std::exp(-std::max(0.f, z) / 3.f)); } // glatter Halbmesser, bis zur Krone hinauf duenner
	float ruhe(float a, float z) const;                                  // 0 an einer Oeffnung (dort ist die Rinde glatt) .. 1 frei
	float rinde(float a, float z, float* kerbe = nullptr) const;         // Halbmesser mit Furchen und Brettwurzeln
	V3 at(float a, float z, float plus = 0) const { return yawDir(a) * (R(z) + plus) + V3{0, 0, z}; }
};
struct Bauch { float a, plus, w; };  // Ausbuchtung einer Ebene: Richtung, wie weit, halbe Breite (rad)
struct Luecke { float a, hw; };      // Durchlass im Gelaender: Richtung, halbe Breite in m
struct Schacht { float a0, a1; };    // hier taucht die Treppe von unten auf
struct Ebene {
	float z = 0, Ro = 8; std::vector<Bauch> bauch; std::vector<Luecke> luecken; std::vector<Schacht> schacht; float ph = 0; bool aeste = true;
	float rand(float a) const; // Aussenkante
};
// ---- Bauteile
void rinde(Kit& k, Kit& away, const Stamm& T, Col tief, Col hell, Col moos, bool grob = false); // Stamm samt Kollision; die Oeffnungen bleiben frei
void stube(Kit& k, const Stamm& T, float z, float h, float dick, Col wand);          // Hoehlung im Stamm: Wand, Boden, Gewoelbe, Laibungen der Oeffnungen auf dieser Hoehe
void ebene(Kit& k, Kit& away, HousePlan& p, const Stamm& T, const Ebene& E, const std::string& id); // Plattform mit Gelaender, tragenden Aesten, Lichtern und Wegpunkten id0 .. id11 im Kreis (alle 30 Grad)
float laufkreis(const Stamm& T, const Ebene& E);                                     // Halbmesser des Kreises der Wegpunkte
void anRing(HousePlan& p, const std::string& id, const std::string& node, float a);  // verbindet einen Punkt bei Winkel a mit seinen beiden Nachbarn im Kreis
float wendel(Kit& k, Kit& away, HousePlan& p, const Stamm& T, float z0, float z1, float a0, const std::string& id, const std::string& unten, const std::string& oben); // Treppe um den Stamm, gibt den Winkel oben zurueck. unten, oben: Kreise der Ebenen; leer: beginnt am Boden, erster Punkt id0
float wendelEnde(const Stamm& T, float z0, float z1, float a0); Schacht wendelSchacht(const Stamm& T, float z0, float z1, float a0);
struct Ast { float a, z, L, r; };    // zusaetzlicher belaubter Ast: Richtung, Hoehe, Laenge, Groesse des Ballens
void krone(Kit& k, Kit& away, const Stamm& T, float z0, const std::vector<Ast>& dazu, float freiA, float freiW, Col tief, Col hell, Col moos, float dicht = 1); // freiA, freiW: in diese Richtung waechst kein Ast
void haus(Kit& k, const HouseArgs& a, V3 c, float yaw, float R, const std::string& id, const char* name, int floor, const std::string& ring, float ringA, int betten, uint32_t farbe, int balkon = 0); // rundes Haus mit Blattdach, Tuer nach yaw; Plaetze id.bett1, id.bett2 (ohne Betten: id.arbeit), id.tisch, id.regal, id.fenster. balkon: +1 oder -1, auf dieser Seite fuehrt der Umgang zu id.balkon
void ahnenbaum(Kit& k, Kit& away, uint32_t saat, float r, float H, Col tief, Col hell, Col moos);
void schmuck(Kit& k, Kit& nah, Kit& away, HousePlan& p, const Stamm& T, const std::vector<Ebene>& E); // Pilztreppen und Ranken (nah), Astloecher mit Licht
void laube(Kit& k, const HouseArgs& a, V3 c, float R, const std::string& id, const std::string& ring, float ringA); // offener Pavillon mit Rundbank; Plaetze id.bank0 .. 3
void laterne(Kit& k, Kit& away, HousePlan& p, V3 foot, float yaw, float h, float s, Col licht, float weit, float kraft); // Krummstab mit Harztropfen
void glut(Kit& away, V3 p, float s, Col c);                                          // Lichtpunkt der Fernstufe
void gelaender(Kit& k, const std::vector<V3>& pts, bool pfosten = true);             // geschwungenes Holzgelaender samt Kollision
void bruecke(Kit& k, V3 a, V3 b, float breit, float durch);                          // Haengebruecke als Netz
void brueckenBoden(Kit& k, Kit& away, V3 a, V3 b, float breit, float durch);         // ihre Kollision und Fernstufe
V3 brueckeAt(V3 a, V3 b, float durch, float t);
} // namespace aether::elfen
