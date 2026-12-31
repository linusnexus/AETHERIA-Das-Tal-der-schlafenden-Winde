// Bauteile der Schmiedefeste: Drachenknochen, angekohltes Holz, Basaltsaeulen, Haeute, Eisen und Lava. Meter, +Z oben, alles im Rahmen des Bausatzes.
#pragma once
#include "Carve.h"
#include "../Flora/Sculpt.h"

namespace aether::ork {
const Col kBein = hex(0xd8cbab), kBeinAlt = hex(0xa8946c), kRuss = hex(0x1d1917), kKohle = hex(0x2f2722), kBrand = hex(0x5a4433), kPfahl = hex(0x6a4d36), kBasalt = hex(0x4b4848), kSchlacke = hex(0x3a3433), kEisen = hex(0x3d3a3c), kRost = hex(0x6e4430), kLeder = hex(0x7a563a), kLederHell = hex(0x9a7550), kLederDunkel = hex(0x54392a), kRiemen = hex(0xb59a68), kGlut = hex(0xff7a2a), kRot = hex(0xc23b2a), kErde = hex(0x4d423a);
using Flach = std::function<V3(float, float)>; using Farbe = std::function<Col(float, float, V3)>;
float spline1(const std::vector<float>& p, float t); V3 spline(const std::vector<V3>& p, float t);

// Glatte Flaeche ueber (u, v). seite 1: Sichtseite ist u x v, -1: die andere, 0: beide. grob > 0: Kollision auf jedem so vielten Punkt
void flaeche(Kit& k, Mat m, int nu, int nv, const Flach& f, const Farbe& c, int seite = 1, int grob = 0);
// Umriss (Halbmesser, Hoehe) um die Hochachse von a0 bis a1 gezogen. Die Punkte laufen aussen hoch, oben nach innen, innen hinab
void ringzug(Kit& k, Mat m, const std::vector<V2>& prof, float a0, float a1, int n, const Farbe& c, bool fest, bool enden = false);
void kreis(Kit& k, Mat m, V3 c, float r, int n, const Farbe& f, bool fest); // ebene Scheibe

// Solange es lebt, wird aus Mauerwerk (Fugen, Moos) das Gestein der Aschelande und aus Marmor Knochen: beides sind Lagen von Mat::Leather mit eigener Tafel (Shaders/AetherSurface.ush, uv.x um 100 und um 500)
struct Asche { std::vector<Geo*> g; std::vector<size_t> n; explicit Asche(std::initializer_list<Geo*> z); ~Asche(); Asche(const Asche&) = delete; Asche& operator=(const Asche&) = delete; };
// ---- Knochen
sculpt::Tone beinton(float russ = .9f); // unten verrusst bis zu dieser Hoehe
void knochen(Kit& k, const std::vector<V3>& p, const std::vector<float>& r, int seg, int teile = 3, float russ = .9f, bool gelenk = false); // gelenk: Knauf an beiden Enden
void hauer(Kit& k, const std::vector<V3>& p, float r, int seg = 7, int teile = 3, bool wickel = true); // Stosszahn, laeuft spitz aus, am Fuss mit Leder umwickelt
void wirbel(Kit& k, V3 p, V3 vorn, float s);       // Wirbel mit Dornfortsatz
void drachenschaedel(Kit& k, Kit& away, HousePlan& p); // Oberschaedel ueber dem Eingang: Hinterhaupt bei x = 0, Schnauze bei 7.4, darunter 2.4 m frei; die Kieferaeste stehen links und rechts des Wegs
void kleinschaedel(Kit& k, V3 p, float yaw, float s, bool hoerner); // Trophaee: gehoernter Tierschaedel, schaut nach yaw
// ---- Holz
void schnitzmast(Kit& k, V3 p, float h, float r); // OrkHof.cpp
void pfahl(Kit& k, V3 fuss, float h, float r, V3 neig, float kohle, bool spitz = true, int seg = 6, bool schlicht = false /* ein Ring weniger */); // kohle: Anteil der Hoehe, der schwarz gebrannt ist
void balken(Kit& k, V3 a, V3 b, float r, float kohle = .4f, int seg = 7);
void schnuerung(Kit& k, V3 p, V3 achse, float r, float breit = .16f, Col c = kRiemen); // Wicklung um einen Stoss
// ---- Stein
void saeule(Kit& k, V3 fuss, float r, float h, float yaw, Col c, V3 aus = {}, float schief = 0); // sechseckige Basaltsaeule; aus: nur Seiten, die dorthin schauen
struct Luke { float w /* Winkel */, b /* halbe Breite, m */, z0, z1; bool zahn = true; };
struct Basalt { float R = 3.6f, T = .62f; int n = 34; std::function<float(float)> hoch; std::vector<Luke> luken; Col aussen = kBasalt, innen = hex(0x8a6e54); float z0 = 0; bool sockel = true; uint32_t saat = 1; float ueber = .04f; /* so viel ragen einzelne Saeulen ueber hoch hinaus */ };
void basaltring(Kit& k, Kit& in, const Basalt& B);  // runde Mauer aus Saeulen, innen verputzt, samt Kollision
void platte(Kit& k, V3 p, float r, float yaw, Col c); // sechseckige Trittplatte, Oberkante bei p
void schlackenblock(Kit& k, V3 c, V3 r, uint32_t saat, Col f, bool fest); // kantiger Brocken
// ---- Leder und Eisen
Farbe flicken(float gross, uint32_t saat, float hell = 1); // Haut aus zusammengenaehten Stuecken
void haube(Kit& k, Kit& in, V3 c, float re, float zt, float rt, float hoch, int stangen, uint32_t saat); // Dach aus Haeuten ueber einer runden Mauer
void zelt(Kit& k, Kit& in, Kit& away, V2 halb, float zt, const std::vector<V2>& masten /* x, Hoehe */, uint32_t saat, float luft /* halbe Breite des Eingangs vorn */); // langes Zelt, Eingang bei +X
void naht(Kit& k, const std::vector<V3>& p, V3 aus, float schritt = .3f);
void fell(Kit& k, V3 p, float yaw, float s, Col c);
void trommel(Kit& k, V3 p, float r, float h, Col c, bool fest = true);
void band(Kit& k, V3 c, float r, float h, int seg = 14, V3 achse = {0, 0, 1}); // Eisenreif mit Nieten
void kette(Kit& k, V3 a, V3 b, float durch, float s = .06f);
void schild(Kit& k, V3 p, V3 aus, float r, int art); void wimpel(Kit& k, V3 a, V3 b, float durch, int n); void banner(Kit& k, V3 a, V3 b, float lang); // Banner haengt an a..b
// ---- Feuer
void feuer(Kit& k, HousePlan& p, V3 at, float r, bool innen, bool kranz = true); void glut(Kit& k, V3 p, float r, float hell); void glutbecken(Kit& k, HousePlan& p, V3 at, float hoch, bool innen);
void hornleuchte(Kit& k, HousePlan& p, V3 at, float schnur, bool innen, float radius = 7.5f);
void lava(Kit& k, HousePlan& p, const std::vector<V3>& pts, float breit, float rand); // Rinne aus Schlacke, darin der Strom; pts auf Hoehe des Spiegels
// ---- Moebel
void tafel(Kit& k, V3 a, V3 b, float breit, float hoch); void bank(Kit& k, V3 a, V3 b, float breit = .4f, float hoch = .46f); void bett(Kit& k, V3 p, float yaw, uint32_t saat); void regal(Kit& k, V3 p, float yaw, float hw, float h, int art); void fass(Kit& k, V3 p, float r, float h); void ring(Kit& k, V3 p, float r, Col c = kRiemen); /* aufgerolltes Seil */ void sitzstamm(Kit& k, V3 a, V3 b, float r); void amboss(Kit& k, V3 p, float yaw, float s); void waffenstaender(Kit& k, V3 p, float yaw, float hw); void holzstoss(Kit& k, V3 p, float yaw, int n);
// Stufen von a (unten) nach b, breite Platten auf Holmen
void stufen(Kit& k, V3 a, V3 b, float breit, bool stein);
} // namespace aether::ork
