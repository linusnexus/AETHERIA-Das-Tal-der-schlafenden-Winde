// Werkstatt der Pflanzenbauer: Arten anmelden, dazu Staemme, Ballen, Wedel, Halme, Blueten und Steine.
// Je Gebiet eine Datei mit einer Funktion add<Gebiet>; die Reihenfolge der Gebiete und das Setzen stehen in Flora.cpp.
#pragma once
#include "Aether/Flora.h"
#include <functional>

namespace aether::flora {
// Gebiete wie in Outland.h (Flora.cpp prueft die Nummern)
constexpr Land kTal = Land(0), kNebel = Land(1), kKueste = Land(2), kGras = Land(3), kDorn = Land(4), kGlas = Land(5), kFrost = Land(6), kAsche = Land(7), kUhr = Land(8);

// ------------------------------------------------------------------ Anmelden
using GrowFn = void (*)(int variant, int lod, Geo& out);
struct Habit { // wo eine Art steht; alle Grenzen laufen weich aus
	float per = 10;                 // Stueck je Hektar, wo alles passt (eine Kachel hat 2.56 ha)
	V2 size{.85f, 1.2f};            // Groesse von, bis
	V2 slope{0, .6f};               // Steigung als Hoehe je Meter von, bis
	V2 wet{0, 1};                   // Naesse des Bodens 0 .. 1
	V2 sea{.4f, 1e9f};              // Hoehe ueber dem Wasserspiegel in m; beide negativ: steht im Wasser
	V2 wood{0, 1};                  // Dichte des Waldes: 0 Lichtung, .5 Rand, 1 Dickicht
	float patch = 0, grain = 24;    // 0 gleichmaessig .. 1 nur in Flecken; Weite der Flecken in m
	int saat = -1;                  // >= 0: Arten mit derselben Zahl teilen sich ihre Flecken: ein Kaktusfeld, ein Truemmerfeld
	float band = 1;                 // > 1: Flecken quer zum Wind gestreckt, wie Wellen
	float wave = 0;                 // Groesse schwankt in langen Wellen um diesen Anteil
	float wall = 0;                 // 1: reiht sich entlang der Fleckengrenzen auf, laengs (+X) ausgerichtet: Hecken, Mauern
	float way = 1;                  // Abstand vom Rand eines Wegs in m; negativ: draengt sich in einen Saum dieser Breite am Weg
	float lean = .15f;              // 0 senkrecht .. 1 quer zum Hang
	float wind = 0;                 // 1: alle zeigen mit dem Wind (Gestalt neigt sich nach +X), 0: jede in ihre Richtung
	float foot = 0;                 // Geroell: am Fuss von Steilwaenden um so viel mal dichter
	float kante = 0;                // an kleinen Abbruechen (Duenenkanten) um so viel mal dichter; laesst dafuer geriffelten Sand frei
	float sink = 0;                 // so tief im Boden, in m bei Groesse 1
	int group = 1;                  // so viele beisammen, die weiteren kleiner
	bool under = false;             // Unterwuchs: darf unter den Kronen stehen, haelt nur Abstand vom Fuss der anderen
	float skirt = .56f;             // Baeume: so viel des Kronenradius ist am Boden besetzt; darunter waechst nur, was under hat
	bool gefahr = false;            // steht nicht gestreut, sondern genau dort, wo der Boden sticht oder schneidet (dornAt, scherbAt)
	bool neu = false;               // spaeter dazugekommen: wird erst gesetzt, wenn alles andere steht, mit eigenem Wuerfel (Neu.cpp)
	float hue = .12f;               // Streuung der Toenung; Felsstoff vertraegt keine (dort ist die Farbe eine Maske)
};
void put(std::vector<PlantKind>& list, const PlantKind& k, GrowFn grow, const Habit& where); // haengt an die Liste an, Nummer = Platz in der gemeinsamen Liste
const Habit& habit(int kind);
void addNebel(std::vector<PlantKind>& list); void addKueste(std::vector<PlantKind>& list); void addGras(std::vector<PlantKind>& list); void addDorn(std::vector<PlantKind>& list);
void addTurf(std::vector<PlantKind>& list); void addGlas(std::vector<PlantKind>& list); void addFrost(std::vector<PlantKind>& list); void addAsche(std::vector<PlantKind>& list); void addUhr(std::vector<PlantKind>& list);

// ------------------------------------------------------------------ Ein Stueck in Arbeit
// Das Geruest wuerfelt mit r und ist in beiden Stufen gleich; Kleinkram wuerfelt mit eigenem Startwert (split), damit lod 1 denselben Umriss behaelt.
struct Grow {
	Geo& g; int lod; Rng r; uint32_t seed; uint32_t parts = 0;
	Grow(Geo& G, int l, uint32_t s) : g(G), lod(l), r(s), seed(s) {}
	bool fine() const { return lod == 0; }
	int n(int a, int b) const { return lod ? b : a; }
	Rng split() { return Rng(seed * 131u + ++parts * 7919u); }
	Mesh& operator[](Mat m) { return g[m]; }
};
inline Col tone(Col c, float k, float warm = 0) { return {c.r * k * (1 + warm), c.g * k, c.b * k * (1 - warm), c.a}; }
inline Col vary(Rng& r, Col c, float amt) { const float k = 1 + r.range(-amt, amt); return tone(c, k, r.range(-amt, amt) * .35f); }
inline Col alpha(Col c, float a) { c.a = a; return c; }
V3 sideOf(V3 d, V3 up = {0, 0, 1});                                  // waagrechte Seite zu einer Richtung
std::vector<V3> bend(const std::vector<V3>& pts, int n);              // glatte Linie durch die Punkte, n gleich lange Stuecke
std::vector<V3> arc(V3 a, V3 dir, float L, float drop, float wig, Rng& r, int n); // waechst von a in Richtung dir, faellt um drop * L, schlaengelt sich um wig * L

// ------------------------------------------------------------------ Holz
struct Hide { // Rinde: Farben, Relief, Moos
	Col lo = hex(0x4a4038), hi = hex(0x8d7c68); // Furche und Ruecken
	int ribs = 5; float rib = .12f;             // Zahl und Tiefe der Laengsrippen (Anteil des Halbmessers)
	float twist = 0;                            // Drehung der Rippen, rad je m
	float flare = 0, flareL = 1.2f;             // Wurzelanlauf am Anfang: Zuwachs und Laenge
	float bump = .08f;                          // Beulen
	Col moss = hex(0x6f8f3a); float mossTop = 0, mossLow = 0; // Moos auf Oberseiten (0 .. 1) und am Fuss (bis zu dieser Hoehe in m)
	float jag = 0;                              // > 0: abgebrochenes Ende mit Splittern (Laenge als Vielfaches des Halbmessers)
	float squash = 1;                           // < 1: flach (Hoehe zu Breite)
	Mat mat = Mat::Bark; float sway = 1;        // sway: Alpha
	const std::function<void(Vertex&, float t, float rib)>* paint = nullptr; // letzte Hand an jede Ecke
};
void limb(Grow& w, const std::vector<V3>& line, float r0, float r1, int seg, const Hide& h, float pw = 1); // Stamm, Ast, Wurzel: Halbmesser r0 nach r1 (pw < 1: verjuengt sich frueh)
void thorn(Grow& w, V3 p, V3 dir, float L, float r, Col lo, Col hi, Mat m = Mat::Bark);                    // Stachel, leicht gekruemmt; 6 Dreiecke, mittel 3
void solidLimb(Geo& g, const std::vector<V3>& line, float r0, float r1, int seg = 6, Mat m = Mat::Bark, uint8_t flags = 0); // nur Kollision

// ------------------------------------------------------------------ Laub
void blob(Mesh& M, V3 c, V3 r, int seg, int rows, uint32_t seed, Col lo, Col hi, float dent = .3f, float sway = .1f); // Ballen als dunkler Kern
void spray(Mesh& M, V3 p, V3 dir, V3 nrm, float L, float W, Col lo, Col hi, float sway = .5f, float droop = 0, int cut = 1); // Zweig als Karte mit ausgefranstem Rand, laengs gefiedert; cut Stuecke laengs, damit er haengen kann
void leaf(Mesh& M, V3 p, V3 dir, V3 nrm, float L, float W, Col lo, Col hi, float sway = .6f, float fold = .25f, float droop = .2f, bool big = false); // ein Blatt: 2 Dreiecke, big 6
void sprig(Mesh& M, V3 p, V3 dir, V3 nrm, V3 shade, float size, int leaves, Rng& r, Col lo, Col hi, float slim = .5f, float sway = .6f); // Trieb mit einzelnen Blaettern, shade: Normale fuer das Licht
struct Ball { V3 c, r; };
struct Leafage { float locker = .16f; /* 0: Blaetter genau auf dem Ballen, 1: der Rand franst weit aus und hat Luecken */ // Belaubung einer Krone aus Ballen
	Col core = hex(0x26331f), lo = hex(0x47602c), hi = hex(0x8fa648); // Inneres, Schattenseite, Lichtseite
	float card = 1.2f, slim = .62f;  // Laenge der Zweigkarten, Breite dazu
	float leafL = .45f, leafSlim = .5f; int leaves = 5; // einzelne Blaetter am Rand
	float hang = 0;                  // 0 Zweige stehen ab .. 1 haengen
	float sway = .55f, body = .80f, flat = 0; // body: Kern als Anteil des Ballens; flat: Unterseite gekappt (0 .. 1)
	int seg = 9, rows = 6;           // Kern: Teilung nah
};
void nadelbaum(Grow& w, V3 fuss, float H, float breit, int N, Col lo, Col hi, float lee, float schnee = 0); // Fichte bis zum Boden beastet; lee: so stark kaemmt der Wind die Aeste nach +X; schnee: Last auf den Aesten 0 .. 1
void foliage(Grow& w, const std::vector<Ball>& balls, const Leafage& L, int cards, int sprigs); // verteilt Karten und Triebe nach Oberflaeche, laesst Verdecktes weg
void beard(Mesh& M, V3 p, float L, float w, Rng& r, Col lo, Col hi, int strands, V2 blow = {0, 0}); // haengende Flechte
void ribbon(Mesh& M, const std::vector<V3>& line, V3 side, const std::function<float(float)>& width, Col lo, Col hi, float sway0, float sway1, float curl = 0); // Band entlang einer Linie: Tang, Lianen, grosse Blaetter

// ------------------------------------------------------------------ Stauden, Gras, Blumen
struct Fern { float L = 1, W = .32f; float rise = 1.1f, droop = .9f; int pairs = 10; Col lo = hex(0x35502a), hi = hex(0x8db04c); float sway = .6f; bool stiff = false; }; // rise: Winkel am Ansatz, droop: Kruemmung nach unten (rad)
void frond(Grow& w, V3 p, float yaw, const Fern& f, Rng& r);          // ein Wedel mit Fiedern aus Dreiecken
void blade(Mesh& M, V3 p, float yaw, float L, float W, float lean, float bow, int seg, Col lo, Col hi, float sway = 1); // Halm: lean Neigung am Fuss, bow Neigung dazu bis zur Spitze (rad)
void stalk(Mesh& M, const std::vector<V3>& line, float r0, float r1, Col lo, Col hi, float sway0, float sway1, int seg = 3); // Stengel, der mitgeht (Laub)
void bloom(Mesh& M, V3 c, V3 up, float R, int petals, float cup, Col heart, Col rim, float sway, float wide = 1, int cut = 1); // Bluete aus Blaettern, cup 0 flach .. 1 Becher
void disc(Mesh& M, V3 c, V3 up, float R, float dome, int seg, Col mid, Col rim, float sway);

// ------------------------------------------------------------------ Stein
struct Face { V3 n; float d = 0; std::vector<V3> p; };
struct Rubble { // Farben eines eigenfarbigen Steins (Putzstoff) oder Fels
	Col lo = hex(0x4f5256), hi = hex(0x9a978f), top = hex(0xb7b2a6); // Fuss, Seiten, Oberseiten
	Mat mat = Mat::Plaster; float bevel = .05f; float ground = 0; // ground: bis hier hinauf dunkler (Boden)
	float vary = .12f; bool collide = true;
	const std::function<Col(V3 p, V3 n, Col c)>* paint = nullptr;
};
std::vector<Face> chisel(V3 half, int cuts, float depth, uint32_t seed, float flatTop = 0);  // gebrochener Block um den Ursprung: Quader, von Ebenen beschnitten
void stone(Grow& w, const std::vector<Face>& f, const Xf& at, const Rubble& s);              // Flaechen mit gebrochenen Kanten, dazu Kollision
void pebble(Grow& w, V3 c, V3 r, uint32_t seed, const Rubble& s, int seg, int rows, float dent = .18f); // rund geschliffener Stein
float waldAt(size_t land, float x, float y);                                                       // Walddichte eines Gebiets: 0 Lichtung .. 1 Dickicht
void drape(Grow& w, const std::vector<Face>& f, const Xf& at, float reach, float thick, uint32_t seed, Col lo, Col hi, int seg = 18, int rows = 5, float sway = 0); // Decke aus Moos, Schnee oder Sand, die sich ueber den Block legt und an den Raendern herunterhaengt
void crease(Mesh& M, size_t firstIndex, float cosAngle = .72f);                             // scharfe Kanten: teilt Ecken, deren Flaechen staerker abknicken

// ------------------------------------------------------------------ Kleines
void bracket(Grow& w, V3 p, V3 out, float R, Col top, Col rim, Col glow, float thick = .28f);     // Pilzkonsole an einem Stamm, Unterseite leuchtet
void shroom(Grow& w, V3 p, V3 up, float R, float H, Col stem, Col cap, Col rim, Col glow, float dome = .6f); // Hutpilz, Lamellen leuchten

// ------------------------------------------------------------------ Zusammengesetztes
V3 along(const std::vector<V3>& line, float t);                      // Punkt auf einer Linie, t 0 .. 1 nach Stuecken
struct Bough { // Geaest, das sich gabelt
	int gens = 3, kids = 2;          // Stufen der Gabelung, Aeste je Gabel
	float shrink = .72f, thin = .62f; // Laenge und Dicke der naechsten Stufe
	float spread = .7f, rise = .15f; // Gabelwinkel (rad), Zug nach oben
	float wig = .10f, drop = 0;      // Schlaengeln, Durchhang
	V3 pull;                         // Zug in eine Richtung (Wind, Licht)
	float level = 0;                 // 1: alles in die Waagrechte gedrueckt
};
struct Tip { V3 p, d; float r; };
void boughs(Grow& w, V3 p, V3 dir, float len, float r, const Bough& b, const Hide& h, std::vector<Tip>& tips, int gen = 0);
void cane(Grow& w, const std::vector<V3>& line, float r0, float r1, int seg, const Hide& h, float thorns, float thornL, Col tlo, Col thi, float pw = 1); // Ranke mit Stacheln, thorns je Meter
void petal(Mesh& M, V3 c, V3 up, V3 out, float R, float W, float e0, float e1, float roll, Col heart, Col rim, float sway, int cu, int cv); // gewoelbtes Blatt: e0, e1 Steigung am Grund und am Rand (rad), roll: Rand schlaegt um
void rose(Grow& w, V3 c, V3 up, float R, float open, Col heart, Col rim, Col green, float sway); // gefuellte Rosenbluete, open 0 Knospe .. 1 weit offen; nah rund 260 Dreiecke, mittel 40
void berry(Mesh& M, V3 c, float r, Col lo, Col hi, float sway);       // 8 Dreiecke
void umbel(Grow& w, V3 p, V3 up, float R, int rays, Col ray, Col flower, float sway); // Dolde
void jagLeaf(Mesh& M, V3 p, V3 dir, V3 nrm, float L, float W, int teeth, Col lo, Col hi, float sway, float droop = .2f, float spike = .6f); // gebuchtetes, spitzes Blatt
void roundLeaf(Mesh& M, V3 c, V3 up, V3 front, float R, int seg, Col mid, Col rim, float sway, float dome = -.10f, float wave = .06f); // rundes Blatt mit Kerbe am Stiel
struct Tuft { int n = 12, seg = 3; float L = 1, W = .02f, spread = .2f, lean = .12f, bow = .7f, wind = 0; Col lo = hex(0x2c3a1c), hi = hex(0x7d8a44); float sway = 1; }; // wind: 0 rundum .. 1 alle nach +X
void tuft(Grow& w, V3 p, const Tuft& t, Rng& r);                      // Halmbueschel; mittel ein Drittel der Halme, dafuer breiter
struct Layer { float r, h; Col c; };                                  // eine Gesteinsschicht: Halbmesser, Dicke, Farbe
void strata(Grow& w, V3 base, const std::vector<Layer>& L, int seg, uint32_t seed, float dent, V2 oval = {1, 1}, V2 lean = {0, 0}, int colSeg = 9, Mat m = Mat::Plaster); // geschichteter Fels: weiche Lagen springen zurueck, harte stehen vor
void solidDisc(Geo& g, V3 c, float R, float thick, int seg, Mat m, V2 oval = {1, 1}); // Kollision: flacher Teller, Oberseite bei c
} // namespace aether::flora
