// Stadt im Berg: gemeinsame Masse und Steinmetzarbeit. Rahmen des Dorfs: Ursprung in der Mitte des Vorplatzes, +X nach Westen ins Freie, der Berg liegt bei -X.
// Leitform ist der Kappenbogen: zwei senkrechte Seiten, zwei Schraegen, ein flacher Sturz. Er kehrt an Toren, Stuben, Bruecken und Lampen wieder.
#pragma once
#include "Carve.h"
#include "Aether/Berg.h"

namespace aether::zwerg {
constexpr V3 kUp{0, 0, 1}; constexpr float H90 = kPi * .5f;
constexpr float kF = .6f;                                             // Boden der Stadt ueber dem Vorplatz
constexpr float kTorX = -17.f;                                        // Schauseite des Torbaus
constexpr float kHalleX = -32.f, kHalleL = 26.f, kHalleW = 13.f;      // Saeulenhalle: Stirnwand, Laenge, halbe Breite
constexpr float kGal = 8.2f, kStirn = 11.4f, kBalkon = 14.2f;         // Seitengalerie, Galerie ueber dem Tor, Balkon: Hoehen ueber dem Boden
extern const Col kGrau, kDunkel, kHell, kMess, kEisen, kGlut, kHolz;
inline Col lampenfarbe() { return hex(0xffb867); }

struct Bogen { float b, zs, H; float kappe = .42f; // halbe Breite, Hoehe der Senkrechten, Scheitel, Anteil des flachen Sturzes
	std::vector<V2> punkte(float d = 0) const { const float c = b * kappe; return {{b + d, 0}, {b + d, zs + d * .4f}, {c + d * .4f, H + d}, {-c - d * .4f, H + d}, {-b - d, zs + d * .4f}, {-b - d, 0}}; } }; // d: weiter aussen, fuer Rahmen
// Wand in der Ebene x = 0, Sichtseite +X (seite -1: -X), y0 .. y1, z0 .. z1, mit Bogenoeffnung bei ym (Bogen steht auf z0). Kollision je nach Bausatz
void wand(Kit& k, Mat m, float y0, float y1, float z0, float z1, Col c, float seite = 1, const Bogen* B = nullptr, float ym = 0, float x = 0);
void leibung(Kit& k, Mat m, const Bogen& B, float ym, float z0, float x0, float x1, Col c);   // Innenseite einer Oeffnung oder eines Gangs von x0 bis x1
void rahmen(Kit& k, Mat m, const Bogen& B, float ym, float z0, float x, float breit, float vor, Col c, float innen = 0, float seite = 1); // Rahmen um den Bogen, steht um vor aus der Wand
void tafel(Kit& k, Mat m, float y0, float y1, float z0, float z1, float vor, float fase, Col c, float x = 0); // gehobene Platte mit schraegen Kanten, Sichtseite +X
void tafelfeld(Kit& k, Mat m, float y0, float y1, float z0, float z1, float mass, float vor, Col c, const Bogen* B = nullptr, float ym = 0); // Quaderwerk ueber eine Wand, Oeffnung bleibt frei
void saeule(Kit& k, V3 fuss, float r, float h, Col c, float band);    // achteckig, Sockel, Messingband auf Hoehe band, Kapitell
void bruestung(Kit& k, V3 a, V3 b, Col c, float h = 1.05f);          // Steinbruestung mit Sechseckfeldern und Messinglauf, Kollision
void platten(Kit& k, float x0, float x1, float y0, float y1, float z, float mass, Col c); // Bodenplatten, nur Netz
void bergleuchte(Kit& k, HousePlan& p, V3 at, float kette, float s, float r, float kraft = 1); // haengende Leuchte: Sechseckring aus Messing mit Glutsteinen
void wandleuchte(Kit& k, HousePlan& p, V3 at, V3 aus, float s, float r, bool innen, float kraft = 1); // Kaefig am Arm
void feuerschale(Kit& k, HousePlan& p, V3 fuss, float s, bool innen);

// Stuecke der Stadt, je Datei eines
void tor(Kit& k, const HouseArgs& a); void halle(Kit& k, const HouseArgs& a);
} // namespace aether::zwerg
