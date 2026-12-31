// Neue Arten und ihre gemeinsamen Bausteine: Glocken, Bluetenkerzen, Rosetten, alte Baeume, Haengebaeume, Stubben. Die Arten der Gebiete meldet addNeu am Ende der Liste an (Neu.cpp),
// dieselben Bausteine in anderen Farben wachsen als Beiwerk im Tal, auf Elysara und in Umbrael (Beiwerk.cpp)
#pragma once
#include "Grow.h"

namespace aether::flora {
void glocke(Mesh& M, V3 c, V3 d, float L, float R, int seg, Col tief, Col hell, float sway); // Bluetenglocke: Ansatz c, Oeffnung in Richtung d; seg * 4 Dreiecke
struct Kerze { float H = 1.3f, ab = .38f; int n = 22; float R = .045f; Col lo = hex(0x6a3a72), hi = hex(0xd29ad0), blatt = hex(0x5f7f3c); int art = 0; float seite = 0; }; // Bluetenkerze: art 0 haengende Glocken, 1 offene Blueten mit Sporn, 2 dichter Kolben; seite 1: alle zu einer Seite
void kerze(Grow& w, V3 p, float lean, float yaw, const Kerze& k, Rng& r);
void schnecke(Grow& w, V3 p, float yaw, float H, float R, Col lo, Col hi, Rng& r);            // Farnwedel, der sich noch entrollt
void rosette(Mesh& M, V3 c, V3 up, float R, int n, Col mid, Col rim, float dick, bool fein);  // Hauswurz: dicke spitze Blaetter in Spiralen
void wurzeln(Grow& w, float r0, int n, float weit, const Hide& h);                            // Wurzelanlauf: Straenge laufen vom Stammfuss flach aus und tauchen in den Boden
struct Altbaum { float H = 12, r0 = .5f, gabel = .30f; int aeste = 6; float weit = 6, flach = .35f, krumm = .14f, laub = 1; Hide rinde; Leafage blatt; int karten = 420, triebe = 120; float ballen = 1.5f; int zweige = 3; bool hohl = false; };
void altbaum(Grow& w, const Altbaum& a);                                                      // knorriger Einzelbaum: dicker Stamm, waagrechte Aeste, Laub in Polstern aussen
struct Haenger { float H = 11, r0 = .42f, weit = 3.6f, lang = 5; int aeste = 6, vorhang = 26; Hide rinde; Col lo = hex(0x4c6a2c), hi = hex(0xb4c468); float breit = .62f; };
void haenger(Grow& w, const Haenger& h);                                                      // Weide, Haengebirke: Vorhaenge aus langen Ruten
struct Stubben { float R = .5f, H = .9f; Hide rinde; int pilze = 7; Col hut = hex(0xa8743c), rand = hex(0xe6cf9a), schein{0, 0, 0, 0}; bool trieb = false; Col gruen = hex(0x7fa044); };
void stubben(Grow& w, const Stubben& s);                                                      // abgesaegter oder gebrochener Stumpf mit Jahrringen, Moos und Pilzen
void seerose(Grow& w, int blaetter, Col mid, Col rim, Col heart, Col blume, Rng& r);          // flach auf dem Wasser (z 0), mit einer oder zwei Blueten
void rohrkolben(Grow& w, int n, float H, Col lo, Col hi, Rng& r);                             // Schilf mit Kolben
void addNeu(std::vector<PlantKind>& list);
} // namespace aether::flora
