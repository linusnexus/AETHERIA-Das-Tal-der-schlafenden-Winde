// Formen fuer Pflanzen, Eis und Felsen: Aeste mit Rippen, geschnittene Vielflaechner, Blaetter, Schneelast, gewachsene Koerper.
// Alles haengt Dreiecke an ein Geo an, im Raum des Kit. Kollision entsteht nur durch solid(). Zufall immer in derselben Reihenfolge, egal welche Stufe:
// die mittlere Stufe hat weniger Dreiecke, aber denselben Wuchs.
#pragma once
#include "Aether/Mesh.h"
#include <functional>

namespace aether::sculpt {
using Pts = std::vector<V3>;
using Tone = std::function<Col(V3 p, V3 n)>; // Farbe nach Ort und Normale, im Raum der Pflanze; a: Verdeckung oder was der Stoff daraus macht

inline Col al(Col c, float a) { c.a = a; return c; }
inline Tone paint(Col c) { return [c](V3, V3) { return c; }; }
inline V3 onBall(Rng& r) { const float z = r.range(-1, 1), a = r.range(0, kTau), s = std::sqrt(std::max(0.f, 1 - z * z)); return {std::cos(a) * s, std::sin(a) * s, z}; }
V3 across(V3 d);                                            // Querrichtung zu d, moeglichst waagrecht
inline float shade(V3 p, V3 n, float foot = .5f) { return clampf((.50f + .50f * smooth(-.9f, .5f, n.z)) * (.55f + .45f * smooth(-.05f, foot, p.z)), .28f, 1); } // geschaetzte Verdeckung: unten und auf Unterseiten dunkler

// ---- Linien
Pts wander(Rng& r, V3 p, V3 d, float L, int n, float jit, V3 pull); // waechst von p aus in Richtung d, von pull gezogen; n Abschnitte
inline Kit bench(Geo& g, uint32_t seed) { Kit k(g, {}, seed); k.collide = false; return k; }
Pts thin(const Pts& p, int step);                           // jeder step-te Punkt, Enden bleiben
V3 along(const Pts& p, float t, V3* d = nullptr);           // Punkt bei Anteil t der Abschnitte

// ---- Aeste
struct Limb {
	float r0 = .2f, r1 = .05f, slim = 1;                    // Halbmesser am Anfang und Ende; slim < 1 verjuengt sich frueh
	int seg = 8; float root = 0;                            // Wurzelanlauf als Anteil von r0
	float flute = 0; int ribs = 5; float twist = 0, lump = 0; // Rippen, Drall (rad), Beulen als Anteil des Halbmessers
	float jag = 0;                                          // > 0: abgebrochen, Splitter so lang (m)
	bool hoop = false;                                      // Zeichnung laeuft quer (Birke) statt laengs
	uint32_t seed = 1; std::vector<float> rad;              // rad: Halbmesser je Punkt statt r0, r1
	std::function<float(float t, float a)> dent;            // Faktor auf den Halbmesser: Risse, Kehlen
};
void limb(Kit& k, Mat m, const Pts& p, const Limb& o, const Tone& tone);

// ---- Vielflaechner aus Schnitten: Kristall, Basalt, Schiefer, Eisbloecke
struct Poly {
	std::vector<Pts> f;                                     // ebene Vielecke, gegen den Uhrzeigersinn von aussen
	static Poly box(V3 lo, V3 hi); static Poly prism(int n, float r, float z0, float z1, float turn = 0, float squash = 1);
	float reach(V3 n) const;                                // groesster Abstand in Richtung n
	V3 mid() const; Poly& move(const Xf& x); Poly& bend(const std::function<V3(V3)>& w); // bend: Punkte verschieben, Flaechen werden dabei leicht windschief
	Poly& cut(V3 n, float d);                               // behaelt dot(n, p) <= d
	Poly& chip(Rng& r, int n, float depth, float up = -1);  // n zufaellige Bruchflaechen, je Tiefe 0 .. depth; Richtungen mit z >= up
	Poly& chamfer(Rng& r, float w, float rnd = .5f);        // bricht alle Kanten
};
void put(Kit& k, Mat m, const Poly& p, const Tone& tone, V3 grain = {0, 0, 1}, float fine = 0); // fine > 0: Kanten hoechstens so lang, damit Farben verlaufen
void solid(Kit& k, Mat m, const Poly& p, uint8_t flags = 0);
void shard(Kit& k, Mat m, V3 p, V3 d, float L, float r, int seg, Col lo, Col hi, float shoulder = .72f, float turn = 0); // Nadel mit schraeger Spitze: seg * 3 Dreiecke, Kanten hell (Kristall)
Poly shardBody(V3 p, V3 d, float L, float r, int seg = 4);  // dazu die Kollision

// ---- Laub, Halme, Bluetenblaetter (Mat::Foliage, Mat::Grass; beidseitig)
void card(Mesh& M, V3 c, V3 ux, V3 uy, V3 n, Col lo, Col hi); // gefranste Karte: c Mitte der Unterkante
struct Blade { V3 p, d; float h, lean, w; Col lo, hi; int n = 3; float droop = .15f, mob = 1; };
void blade(Mesh& M, const Blade& b);                        // Halm fuer Mat::Grass
struct Leaf { V3 p, d, up; float L, W; Col lo, hi; int n = 4; float curl = 0, fold = .15f, belly = .45f, m0 = 0, m1 = .5f, blunt = 1; bool both = false; }; // curl: Biegung nach up (rad); blunt > 1 rundere Spitze; both: beide Seiten bauen (Stoffe ohne Rueckseite)
void leaf(Mesh& M, const Leaf& q);
void disc(Mesh& M, V3 c, V3 n, float r, int sides, Col mid, Col rim, float turn = 0); // Scheibe mit hellem Rand
void strand(Mesh& M, const Pts& p, float w0, float w1, Col c, float m0, float m1);    // flacher Faden oder Stengel, zwei gekreuzte Baender
void ribbon(Mesh& M, const Pts& p, V3 side, const std::function<float(float)>& w, Col lo, Col hi, float m0, float m1, V3 light = {0, 0, 1}); // Band entlang einer Linie, w: halbe Breite
void star(Mesh& M, V3 c, V3 n, float r, int petals, float cup, Col heart, Col tip, float mob, float turn = 0); // kleine Bluete, 2 Dreiecke je Blatt
void clump(Kit& k, V3 c, V3 r, Col in, Col out, int cards, float size, float mob, uint32_t seed); // Laubballen: dunkler Kern, darauf gefranste Karten mit Normalen aus der Mitte

// ---- Schnee und Eis
void pillow(Kit& k, Mat m, const Pts& p, float w, float h, int seg, const Tone& tone, uint32_t seed); // Last auf einem Ast: unten flach, oben rund, an den Enden auslaufend
void icicle(Kit& k, Mat m, V3 p, float L, float r, int seg, int rings, Col c, uint32_t seed);
struct Veil { float L = 1, w = .1f, flare = 0, pitch = .25f, ragged = .5f; int rows = 4, sub = 4; bool closed = false; std::function<float(float s)> drop; }; // L Laenge, w halbe Dicke, pitch Breite einer Falte, drop Laenge ueber die Linie (Faktor)
void veil(Kit& k, Mat m, const Pts& line, const Veil& o, Col lo, Col hi, uint32_t seed); // Vorhang aus Eis oder erstarrtem Tropfen an einer Linie: Falten, jede laeuft in einen Zapfen aus; closed: Ring gegen den Uhrzeigersinn, flare nach aussen
Pts ring(V3 c, float r, int n, float squash = 1, float turn = 0);
void cover(Kit& k, Mat m, const Poly& p, float thick, float reach, int seg, int rows, const Tone& tone, uint32_t seed, float ledge = .12f); // Schnee, Sand oder Asche oben auf einem Vielflaechner; reach: Anteil des Umrisses, ledge: ab dieser Neigung (n.z) bleibt etwas liegen
void mound(Kit& k, Mat m, V3 c, V3 r, int seg, int rows, const Tone& tone, uint32_t seed, float rough = .22f, float tuck = .12f); // Haufen oder Haube: Halbkugel mit unruhigem Rand

// ---- Gewachsene Koerper aus einem Abstandsfeld (< 0 innen)
Mesh skin(V3 lo, V3 hi, float cell, const std::function<float(V3)>& d); // nur Orte und Dreiecke
void simplify(Mesh& M, size_t triangles);                   // faltet Kanten zusammen, wo es am wenigsten auffaellt
void dress(Kit& k, Mat m, const Mesh& raw, const Tone& tone, float crease = .55f, float uv = 1); // Normalen mit harten Kanten (crease: Kosinus), Farben, Zeichnung
void solid(Kit& k, Mat m, const Mesh& raw, uint8_t flags = 0);
float capsule(V3 p, V3 a, V3 b, float ra, float rb);        // Abstand zu einem Stab mit zwei Halbmessern
Mesh dome(int seg, int rows, const std::function<V3(float ang, float t)>& at); // Haube: t 0 Rand .. 1 Mitte; fuer Polster, Pfuetzen, Wehen
inline float blend(float a, float b, float k) { const float h = sat(.5f + .5f * (b - a) / k); return mix(b, a, h) - k * h * (1 - h); } // weiche Vereinigung
} // namespace aether::sculpt
