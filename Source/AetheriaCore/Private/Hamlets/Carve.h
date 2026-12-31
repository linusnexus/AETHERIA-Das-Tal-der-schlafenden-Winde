// Schnitzwerk: sparsame Bauteile fuer die neuen Doerfer. Ein Dorf darf aus der Naehe nur 90 000 Dreiecke zeigen, darum tragen Umriss, Farbverlauf und Schatten die Form, nicht die Zahl der Teile.
// Alles im Rahmen des Bausatzes, Meter, +Z oben. Wandrahmen: +X entlang der Wand, +Y nach aussen.
#pragma once
#include <array>
#include "../Arch.h"
#include "Aether/Hamlet.h"
#include "Aether/Game.h"

namespace aether::carve {
struct Dry { Kit& k; bool c; explicit Dry(Kit& q) : k(q), c(q.collide) { q.collide = false; } ~Dry() { k.collide = c; } Dry(const Dry&) = delete; Dry& operator=(const Dry&) = delete; }; // nur Netz, keine Kollision
// Was zwischen Anfang und Ende dieses Blocks aus Mat::Glow entsteht, ist kein Licht, sondern Glut: Kohle (100) mit dunkler Kruste und Rissen oder ein Strom (200, u quer und v laengs in Metern). Den Stoff zeichnet AetherSurface.ush
struct Gluehend { Mesh& M; size_t b; explicit Gluehend(Kit& k) : M(k.g[Mat::Glow]), b(M.v.size()) {} ~Gluehend() { for (size_t i = b; i < M.v.size(); ++i) if (M.v[i].u < 150) M.v[i].u = 100; } Gluehend(const Gluehend&) = delete; Gluehend& operator=(const Gluehend&) = delete; };
using Line = std::function<float(float)>;

// Viereck mit Farbe je Ecke; u laeuft von a nach b (Maserung), Sichtseite: a, b, c, d gegen den Uhrzeigersinn
void face(Kit& k, Mat m, V3 a, V3 b, V3 c, V3 d, Col ca, Col cb, Col cc, Col cd);
inline void face(Kit& k, Mat m, V3 a, V3 b, V3 c, V3 d, Col q) { face(k, m, a, b, c, d, q, q, q, q); }
// Brett von a nach b, Breite w, Dicke t, up: Sichtseite. Die Rueckseite fehlt, ausser both
void board(Kit& k, Mat m, V3 a, V3 b, V3 up, float w, float t, Col c, bool both = false);
// Holz durch Punkte, Halbmesser je Punkt, weich verbunden (sub Zwischenstuecke), rough: Buckel. cut: Farbe der Schnittflaechen (a < 0: keine)
void limb(Kit& k, Mat m, const std::vector<V3>& pt, const std::vector<float>& r, int seg, Col c, float rough = .08f, int sub = 1, Col cut = {0, 0, 0, -1});
// Bein eines Hauses: Stamm mit Knie und Wurzelzehen, steht bei foot auf dem Boden
void leg(Kit& k, V3 top, V3 foot, float r, Col bark, int toes = 3, float reach = .75f);
void root(Kit& k, V3 a, V3 dir, float L, float r, Col bark, float hump = .18f, int seg = 5); // Wurzel ueber den Boden

// ---- Dach aus Moos: durchhaengender First, vorn aufgezogen, unten ausgestellt
struct Moss { Col deep = hex(0x33451f), mid = hex(0x5b7430), tip = hex(0x93a34c), old = hex(0x8a7a44); };
struct Roof { float x0, x1 /* hinten, vorn */, half /* halbe Breite an der Traufe */, eave, rise; float sag = .3f, horn = .45f, tail = .15f, flare = .42f, thick = .24f, skew = 0 /* First seitlich */; int nu = 14, nv = 8; };
V3 roofAt(const Roof& R, float u, float v);  // u 0 hinten .. 1 vorn, v -1 .. 1 quer; Oberseite ohne Moos
float roofUnder(const Roof& R, float x, float y); // Unterseite an der Stelle (x, y): bis hier reichen die Giebelwaende
void mossRoof(Kit& full, Kit& away, const Roof& R, const Moss& c, Col wood, int tufts);
// Rundes Dach: Hut mit geneigter Spitze. prof: (Halbmesser, Hoehe) von der Traufe zur Spitze, tip: wohin sich die Spitze neigt
void mossHat(Kit& full, Kit& away, const std::vector<V2>& prof, V3 tip, int seg, const Moss& c, Col wood, int tufts);
void blades(Kit& k, V3 p, V3 n, int count, float h, float spread, Col lo, Col hi, float droop = .35f); // Halme, je ein oder zwei Dreiecke
void fern(Kit& k, V3 p, float r, int fronds, Col lo, Col hi); void leaves(Kit& k, V3 p, float r, int n, Col lo, Col hi); // Farn, Laubballen aus Karten
void shroom(Kit& k, V3 p, V3 up, float h, float r, Col cap, bool glow = false);

// ---- Waende
struct Gap { float x, z, w, h; bool round = false; };      // Mitte unten; round: Augenfenster, w = h = 2 r + .16
struct WallLook { Col board = hex(0x6a5540), damp = hex(0x2f3322), in = hex(0x8a6f50); float step = .25f, T = .14f; Mat inside = Mat::Floor; };
void plankWall(Kit& w, Kit& in, float x0, float x1, float z0, const Line& top, const std::vector<Gap>& gaps, const WallLook& L);
void eye(Kit& w, Kit& in, float x, float z, float r, float T, Col frame, bool brow = true, int seg = 14); // rundes Fenster, z = Mitte
void pane(Kit& w, float x, float z, float hw, float hh, float T, Col frame, int bars = 1);              // eckiges Fenster, z = Mitte
void doorFrame(Kit& w, Kit& in, float x, float w0, float h, float T, Col frame);                      // Bogen um eine HouseDoor, w0 und h wie dort
void curveWall(Kit& w, Kit& in, float R, float a0, float a1, float z0, const Line& top, const std::vector<Gap>& gaps, const WallLook& L, float flare); // runde Wand: x der Oeffnungen ist der Winkel, Rahmen = Haus

// ---- Kleines
void lampion(Kit& k, HousePlan& p, V3 at, float s = 1, bool indoor = false, float cord = .35f, float radius = 7); // Laterne aus Pilzhaut, haengt an at
void lampPost(Kit& k, HousePlan& p, V3 foot, float yaw, float h, Col bark);                                          // Astgabel mit Lampion
void knot(Kit& k, V3 p, V3 axis, float r);                                                                          // roter Faden, dreifach geschlungen
void flight(Kit& k, V3 a, V3 b, float w, Col c, bool logs = false);                                                 // Treppe von a (unten) nach b, Kollision als Stufen
void walk(Kit& k, const std::vector<V3>& pts, float w, Col c, bool rails, float ground);                            // Steg: Bohlen, Traeger, Beine bis zum Boden, Seile
void railing(Kit& k, V3 a, V3 b, Col c, float h = .95f, bool rope = true);
// Moebel (schreiben in die Einrichtung, Kleines daraus nach Kit::klein)
Kit nah(Kit& k); // derselbe Rahmen, geschrieben wird in die Stufe fein (ohne Kollision); wer weiterzaehlt, gibt rng zurueck
void sheet(Kit& k, int nu, int nv, const std::function<V3(float u, float v)>& P, const std::function<Col(int i, int j)>& F, Mat m = Mat::Cloth, bool twoSided = false); void pillow(Kit& k, V3 p, V3 r, Col c, float yaw = 0);
void bedBox(Kit& k, V3 p, float yaw, Col wood, Col blanket, float L = 1.95f, float W = .95f); // Kopf bei -X
void table(Kit& k, V3 p, V2 half, float h, Col wood); void stool(Kit& k, V3 p, float r, float h, Col wood); void benchSeat(Kit& k, V3 a, V3 b, float w, float h, Col wood);
void shelf(Kit& k, V3 p, float yaw, float hw, float h, int n, Col wood, int goods); // goods: 0 leer, 1 Geschirr, 2 Laden, 3 Schnitzwerk, 4 Glaeser und Kraeuter
void crock(Kit& k, V3 p, float r, float h, Col c); void jar(Kit& k, V3 p, float r, float h, Col glow); void coil(Kit& k, V3 p, float r, Col c); void basket(Kit& k, V3 p, float r, float h, Col c); void sack(Kit& k, V3 p, float r, float h, Col c);
void herbs(Kit& k, V3 p, float L, Col c); void rug(Kit& k, V3 p, V2 half, float yaw, Col a, Col b);
void hearth(Kit& k, HousePlan& p, V3 at, float yaw, V2 half, float h, Col stone, bool hood); // Feuerstelle, Feuer nach +X
void pipe(Kit& k, HousePlan& p, const std::vector<V3>& pts, float r, Col clay);              // Kamin aus Tonroehren mit Hut, raucht am Ende
void curtain(Kit& k, V3 a, V3 b, float drop, Col c, int n = 6);

// ---- Plaetze und Gassen (Platzbau.cpp)
constexpr float kZiegelUv = 2000, kDachUv = 4000; // auf u gerechnet: der Shader zeichnet Pflasterziegel oder Dachziegel statt Quadern
void uvface(Kit& k, Mat m, const std::array<V3, 4>& p, const std::array<V2, 4>& t, const std::array<Col, 4>& c);
void pfeiler(Kit& k, V3 foot, float yaw, float half, float h, int lagen, Col c, float russ = .4f); void eisenband(Kit& k, V3 p, float yaw, float half, float h, Col c);
void ziegelring(Kit& k, V3 c, float Ra, float za, float Rb, float zb, int lagen, int seg, Col ton, Col belag, Col russ);
void stein(Kit& k, V3 m, Quat q, V3 h, Col f, float uv = 0); void trittplatte(Kit& k, V3 m, float yaw, float hx, float hy, Col f); /* m auf dem Boden, buendig eingelassen */ void randsteine(Kit& k, float R, int n, float hoch, Col c, const std::function<bool(V2)>& frei = {});
void mauerzug(Kit& k, const std::vector<V3>& pt, float h, float w, Col c, Col deck, float bruch = .18f, bool ziegel = true); void ziegelstapel(Kit& k, V3 p, float yaw, V3 h, Col c, int lose); void fass(Kit& k, V3 p, float r, float h, Col c, bool wasser);
void feuer(Kit& k, V3 p, float r, float h, int n); void glaskugel(Kit& k, V3 oben, float schnur, float r, Col c, float hell, Col band); void tuchbahn(Kit& k, V3 a, V3 b, float drop, Col c, Col saum);
} // namespace aether::carve
