// Die vollstaendige, zusammenhaengende Welt: Geometrie, Kollision, Ortsverzeichnis, Wegenetz.
#pragma once
#include "Aether/Realm.h"
#include "Aether/Collision.h"
#include "Aether/Fern.h"
#include "Aether/Terrain.h"
#include <array>
#include <list>
#include <map>

namespace aether {

// Wasserflaechen: uv.x ist die Laufzeit des Wassers in s (Weg / Tempo), nicht der Weg. Der Shader zieht nur die Zeit ab, so bleibt das Muster auch nach Stunden unverzerrt. r = Gefaelle 0..1
inline float waterSpeed(float r) { return .4f + .9f * r; }
constexpr float kGondelHang = 3.7f; // Boden der Gondel unter dem Seil: am Steilstueck bleibt das Seil ueber dem Dach
V3 gondelLine(float t, float side = 0);  // Seil der Frachtgondel, 0 = Dorf, 1 = Turm; side = -1/1: Ausweiche, sobald zwei Gondeln fahren
V3 bandEnd(int tower);   // Mitte der Galerie: 0 erster Turm, 1 Laerchenturm, 2 Klangturm
struct BandPost { V3 base; float yaw, len0; V3 dir() const { return yawDir(yaw); } V3 tip() const { return base + dir() * len0; } }; // Webzunge an der Galerie
BandPost bandPost(int from, int to); // Ansatz des Himmelsbands im Turm from Richtung Turm to
V3 bellPos(int tower);   // Aufhaengung der Glocke
V3 bellGrip(int tower, int level); // Griff am Glockenseil je Geschoss
Xf clapperBed();         // hier liegt der Kloeppel der zweiten Glocke zwischen den Wurzeln
Xf bladeRack(int i);      // Klingen der Nachtwache an der Wand der Zimmerei, +X laeuft zur Spitze
V3 chimePos(int i);      // Klangsteine im Klangturm, 0 = unten
V3 introEye(float t);    // Kamerafahrt des Vorspanns ueber das Schindeldach der Weberei
enum class Ware : uint8_t { Clay, Loft, Kiln, Jug, Tile, Jar, Crop };
Xf wareSlot(Ware w, int i); // Stellplatz fuer das i-te Stueck Ware (Toepferei, Ofen, Erdkeller)
float cellarMound(const Terrain& t, float x, float y); // Rasen ueber dem Erdkeller, sonst -1e9
struct Inst { uint16_t proto = 0; Xf x; float scale = 1; Col tint; };
struct Light { V3 p; Col c; float radius = 6; float power = 1; bool nightOnly = true; bool indoor = false; }; // indoor: brennt auch am Tag, gedimmt
// Bewegliche Teile: Geometrie relativ zum Drehpunkt "rest"
struct Dyn { std::string id; Geo geo; Xf rest; };
struct Door { std::string id; int dyn = -1; V3 center; V3 half; float yaw = 0; std::string label; float openAngle = 1.75f; };

enum class PlaceKind : uint8_t { Building, Room, Entrance, View, Landmark, Peak, Lake, Cave };
struct Place { std::string id, name, building; PlaceKind kind = PlaceKind::Room; V3 p; int floor = 0; int nav = -1; bool gated = false; /* Weg erst offen, wenn etwas geloest ist, siehe navGates */ };

struct NavNode { std::string id; V3 p; std::vector<int> to; };
struct AETHERIACORE_API Nav {
	std::vector<NavNode> n; std::map<std::string, int> byId;
	int add(const std::string& id, V3 p);
	void link(int a, int b);
	void link(const std::string& a, const std::string& b);
	int find(const std::string& id) const;
	int nearest(V3 p, float zWeight = 3.f) const;
	std::vector<int> route(int a, int b) const; // A*
};

struct Seat { std::string id; V3 p; float yaw = 0; V3 up; bool wade = false; }; // p: Fusspunkt der sitzenden Figur, up: hier steht man wieder auf; wade: nach vorn geht es ins Becken
struct WaterHit { bool in = false; float z = -1e9f; V3 flow; const char* id = ""; };

// Einmal gebaut, mehrfach gesetzt: Haeuser und Geraete der neuen Doerfer, siehe Hamlet.h. Netze im Rahmen des Stuecks, Ort in der Welt = BlockSet::x. Verdeckung liegt schon in der Farbe
struct Block { std::string id; Geo full /* Huelle */, room /* Einrichtung */, fein /* Kleines, nur ganz nah */, away /* Fernstufe */; V3 mid; float r = 0; /* Kugel um alles */ };
struct BlockSet { int block = 0; Xf x; int village = -1; };
struct Sheet { std::string id; bool fall = false; Mesh m; }; // Wasserflaechen der anderen Welten; fall: fallendes oder steigendes Wasser

struct AETHERIACORE_API World {
	Terrain terrain;
	std::vector<Geo> geos;             // statische Gruppen (Gebaeude, Stege, Volumen ...)
	std::vector<Geo> chunks;           // Gelaendekacheln
	std::vector<Geo> protos;           // Vegetations-Prototypen
	std::vector<std::pair<uint32_t, Inst>> gemaeht; // Halme, die auf den Beeten der Sternblumen und an ihren Tafeln standen, mit ihrem alten Platz in grass (Samen.h). outland_tests setzt sie wieder ein
	std::vector<Inst> inst, grass;
	std::vector<Geo> mittel;           // mittlere Fassung einer Vorlage, gleiche Nummer wie in protos; fehlt oder ist leer: der Zeichner duennt selbst aus
	std::vector<Inst> beiwerk;         // neues Gruen des Tals, von Elysara und Umbrael (Flora/Beiwerk.cpp): Vorlagen «neu.…», eigene Liste, damit inst und grass bleiben, wie sie immer waren
	const std::vector<Inst>& orte(size_t proto) const { const std::string& n = protos[proto].id; return n.rfind("neu.", 0) == 0 ? beiwerk : n.find("gras") != std::string::npos ? grass : inst; } // wo die Standorte einer Vorlage stehen
	std::vector<Dyn> dyn; std::vector<Door> doors;
	std::vector<Light> lights;
	std::vector<Place> places;
	std::vector<Seat> seats; bool bath = false; // Sitzplaetze und Badebecken entstehen mit den Ausbauten
	Nav nav;
	Collision col;
	std::vector<PolyPt> canal;         // Wasserkanal vom Schuetz zum Rad
	Mesh water;                        // Baeche, Becken, See (u,v: Fliessrichtung/Laenge)
	Mesh cloudSea;                     // gemaltes Wolkenmeer um die Insel
	Mesh fall;                         // Wasserfallschleier
	std::list<Sheet> sheets; Mesh& sheet(const std::string& id, bool falls) { for (Sheet& s : sheets) if (s.id == id) return s.m; sheets.push_back({id, falls, {}}); return sheets.back().m; }

	std::vector<Block> blocks; std::vector<BlockSet> sets; // Doerfer der neuen Gebiete
	// Ein Ort hinter einem Portal haengt hinten an geos, protos, inst, grass, solange der Betrachter dort ist (FernBau.h). Zahlen: ab hier gehoert alles ihm. stand steigt bei jedem An- und Abhaengen
	struct Hang { Fern f = Fern::Kein; size_t geos = 0, protos = 0, inst = 0, grass = 0, lights = 0; uint32_t stand = 0; } hang; uint8_t turm = 0; // im Bau: welches Stockwerk des Turms der Winde das wird
	// Nach dem Bau: die Ecken der festen Netze (geos) nur noch gepackt halten, 28 statt 48 Byte. Danach ist geos[i].m[k].v leer und dicht[i][k] voll, die Dreiecke bleiben in m[k].i.
	// Voll bleiben Glow, Crystal und Glass (Glints, Rooms), die Vorlagen des Spiegelreichs und was spaeter dazukommt (Orte hinter den Portalen). Nur der Browser ruft das
	void packen(); using Dicht = std::array<std::vector<Ecke28>, size_t(Mat::Count)>; std::vector<Dicht> dicht; const std::vector<Ecke28>* gepackt(size_t geo, size_t mat) const { return geo < dicht.size() && !dicht[geo][mat].empty() ? &dicht[geo][mat] : nullptr; }
	const std::vector<Tri>& nahTris() const { const auto& o = col.ort[size_t(hang.f)]; return o ? o->all() : col.all(); } // feste Dreiecke, wo der Betrachter ist
	std::vector<Tri> farTris;          // feste Koerper ausserhalb des alten Tals: Haeuser, Stege (fuer die aeussere Kollision)

	void build(bool withAO = true); // alles auf einmal, was noch fehlt
	static constexpr int kParts = 10; void buildPart(int part, bool withAO = true); // dasselbe in Teilen der Reihe nach, damit ein Ladebild dazwischen weiterlaeuft
	Outer& outer();                    // feste Koerper im Land um das Tal, nur waehrend des Aufbaus fuellen (Outer.h)
	Geo& geo(const std::string& id);
	int dynIndex(const std::string& id) const;
	const Place* place(const std::string& id) const;
	WaterHit waterAt(V3 p) const;
	float ground(V3 p) const;          // Boden unter p: im Tal das Gelaende, in den anderen Welten der naechste Stein darunter (-1e9: keiner)
	float floorAt(V3 p) const;         // wie ground, aber wer im Berg steht, bekommt den Boden der Stadt unter seinen Fuessen und nicht das Gelaende ueber seinem Kopf. Fuer alle, die ihre Hoehe z kennen
	float shelter(V3 p, bool fest = false) const; // 0 = im Freien, 1 = unter Dach (Regen, Wind, Klang); fest: Pflanzen draussen zaehlen nicht
private:
	std::vector<Tri> pendingTris; std::shared_ptr<Outer> land;
	void buildVillage(); void buildSites(); void buildFlora(); void buildWater();
	friend struct Arch;
};

// Bausatz fuer Gebaeude; auch Spielerbauten benutzen ihn.
struct Opening { int wall; float pos, w, sill, h; const char* door = nullptr; bool glass = true, shutters = true; };
struct FloorSpec { float z, h; std::vector<Opening> op; bool hole = false; V3 holeLo, holeHi; Mat outer = Mat::Planks; };
struct HouseSpec {
	std::string id, name; float hx, hy; std::vector<FloorSpec> floors; float knee = 1.2f, pitch = 1.f, over = .75f;
	bool roof = true, atticHole = false; V3 atticLo, atticHi; bool hatch = false; float hatchX = 0; Col wall, trim; bool stoneBase = false; bool chimney = false; V3 chimneyAt; bool atticFloor = true;
	bool pit = false; V3 pitLo, pitHi; float vent = 0; bool bloom = true; /* Blumenkaesten */ Col tile{0, 0, 0, 0}, face{0, 0, 0, 0}, door{0, 0, 0, 0}, boards{0, 0, 0, 0}, innen{0, 0, 0, 0}; /* a > 0: Farbe von Dach und Mauer */ // eingelassenes Becken im untersten Boden; halbe Laenge einer Oeffnung am First
};
AETHERIACORE_API void buildHouse(World& w, Geo& g, V3 origin, float yaw, const HouseSpec& s, uint32_t seed);
AETHERIACORE_API HouseSpec annexSpec(int variant);

} // namespace aether
