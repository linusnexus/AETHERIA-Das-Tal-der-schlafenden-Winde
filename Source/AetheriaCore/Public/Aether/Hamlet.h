// Doerfer der acht Gebiete als Daten. Ein neues Dorf braucht zwei eigene Dateien und keine Zeile gemeinsamen Code:
//   Private/Hamlets/<Dorf>Bau.cpp  Hausarten, Geraete, Dorfmitte, Lage der Haeuser: HamletDef hamlet<Dorf>()
//   Private/Folk/<Dorf>.cpp        die Leute: std::vector<FolkDef> folk<Dorf>()
// Die Doerfer der Voelker (Elfen, Orks, Zwerge) haben dazu Private/Errands/<Volk>.cpp fuer ihre Bitten und tragen alles Weitere (Brett, Handel, Klang, Grenzen) in ihr HamletDef ein.
// Alle stehen schon in der Liste (Hamlet.cpp). Solange ein Dorf keine Haeuser hat, wird es uebersprungen. Vorbild: Heimholz.
//
// Jedes Stueck (Haus, Geraet, Dorfmitte) wird EINMAL gebaut (World::blocks) und beliebig oft gesetzt (World::sets).
// Es traegt vier Stufen: full (Huelle), room (Einrichtung, nur in der Naehe), fein (Kleines, das vom Leben im Haus erzaehlt, nur ganz nah) und away (Fernstufe). Grenzen: kHamletFein, kHamletRoom, kHamletFull.
// Ein Dorf zeigt aus der Naehe hoechstens kHamletNear eigene Dreiecke, aus der Ferne hoechstens kHamletAway, dazu hoechstens kHamletKlein fuer die Stufe fein (Tests in dorf_ost_tests, dorf_west_tests, leben_tests).
#pragma once
#include <functional>
#include "Aether/Folk.h"
#include "Aether/Outland.h"

namespace aether {
enum class Act : uint8_t; struct Spot; struct Facts; struct Look; struct Game; struct DynBox;
constexpr float kHamletFein = 24.f, kHamletRoom = 45.f, kHamletFull = 140.f, kHamletR = 55.f; // Einrichtung bis hierher, Huelle bis hierher, Halbmesser des Dorfs
constexpr size_t kHamletNear = 90000, kHamletAway = 6000, kHamletKlein = 13500;

// ------------------------------------------------------------------ Bauplan eines Stuecks
// Rahmen: Ursprung am Boden unter der Mitte, +X zeigt aus der Haustuer, z = 0 ist der Boden draussen. yaw 0 schaut nach +X.
struct HouseDoor { V3 at; /* Mitte der Schwelle, in der Wandmitte */ float yaw = 0; /* nach draussen */ float w = 1.02f, h = 2.05f; Col paint = hex(0x6b5138); const char* label = ""; bool arch = true; /* oben rund */ };
struct Flamme { V3 p; float s = 1; bool draussen = false; }; // Feuer, dessen Zungen die Buehne zeichnet (HerdActor): Ort auf der Glut, Groesse (1 rund 80 cm hoch), im Freien auch von weitem
struct HouseLamp { V3 p; Col c = hex(0xffb35c); float radius = 7, power = 1; bool nightOnly = true, indoor = false; }; // nightOnly und indoor wie Light
struct HouseNode { std::string id; V3 p; std::string from; };                                          // Wegpunkt, verbunden mit from. Der erste ("vor") haengt am Wegpunkt des Dorfs (HamletHouse::joint)
struct HouseSpot { std::string id, node; V3 p; float yaw = 0; Act act{}; bool dry = true; };           // Platz mit Taetigkeit: erst zum Wegpunkt node, dann nach p (Sitz- oder Liegehoehe). dry: unter Dach, bleibt bei Regen besetzt
struct HouseRoom { const char* name; std::string node; int floor = 0; };                              // Raum im Ortsverzeichnis
struct HouseTrade { Trade kind = Trade::Shop; V3 p; };                                                // hier wird gehandelt: Interact laden.<dorf>, schmied.<dorf>, rast.<dorf>
struct HousePlan {
	std::vector<HouseDoor> doors; std::vector<HouseLamp> lamps; std::vector<HouseNode> nodes; std::vector<std::pair<std::string, std::string>> links;
	std::vector<HouseSpot> spots; std::vector<HouseRoom> rooms; std::vector<HouseTrade> trades; std::vector<V3> smokes /* Muendung der Kamine */, hearths /* Feuer, fuer den Klang */; std::vector<Flamme> flammen;
	const HouseSpot* spot(const std::string& id) const { for (const HouseSpot& s : spots) if (s.id == id) return &s; return nullptr; }
};
struct HouseArgs { Kit& room; /* Einrichtung */ Kit& away; /* Fernstufe, ohne Kollision */ HousePlan& plan; Kit& fein; /* Kleines, nur ganz nah gezeichnet */ };
struct HouseKind { const char* id; const char* style; V2 size; /* halbe Grundflaeche: bleibt frei von Pflanzen */ std::function<void(Kit&, const HouseArgs&)> build; }; // der Bausatz schreibt die Huelle samt Kollision

// ------------------------------------------------------------------ Dorf
// Rahmen: Mitte des Platzes aus Outland.h, +X zeigt zum Zugang (LandSite::yaw), Winkel in Grad gegen den Uhrzeigersinn.
struct HamletHouse { const char *id, *kind, *name; V2 at; float deg = 0; /* dahin zeigt die Tuer */ const char* joint = ""; const char* decor = nullptr; /* Stueck mit der persoenlichen Einrichtung, gleicher Rahmen */ };
struct HamletLane { V2 a, b; float r; };                                                               // bleibt frei von Pflanzen: Gasse, Steg, Platz (a == b: Kreis)
struct HamletItem { const char* kind; V3 at; float deg = 0; const char* id = ""; /* leer: seine Plaetze zaehlen nicht */ const char* joint = nullptr; /* Wegpunkt des Dorfs, an dem sein erster haengt */ };
struct HamletHandel; // Ware, Speisen und Begruessung: Market.h
struct HamletKlang { const char* id; /* Dauerklang aus Synth.cpp */ V3 p; /* im Rahmen des Dorfs */ float vol = .5f, pitch = 1, r = 40; /* so weit zu hoeren */ bool nurNachts = false; };
// Bewegliches: faehrt und schwankt allein nach der Spielzeit, darum sieht es jeder Mitspieler gleich, ohne dass etwas gesendet wird (Hamlets/Fahrwerk.cpp)
struct HamletLift { // Aufzug: Korb mit Gegengewicht zwischen zwei Halten, x zeigt durch den Korb. Offen ist er nur am Halt und dort nur auf der Seite des Halts
	V3 at; /* Boden des Korbs am unteren Halt, Rahmen des Dorfs */ float hub = 10, deg = 0; V2 halb = {1.1f, .9f}; float unten = 1, oben = -1; /* Seite des Ausstiegs: 1 vorn (+x), -1 hinten */ float fahrt = 14, halt = 9, phase = 0; /* Sekunden */
	void (*korb)(Kit&) = nullptr; void (*gegen)(Kit&) = nullptr; V3 gegenAt; /* Gegengewicht: Versatz im Rahmen des Korbs */ void (*tor)(Kit&) = nullptr; /* Schranke: Angel im Ursprung, laeuft nach +y */ };
struct HamletSchwank { V3 a, b; /* Rahmen des Dorfs */ float winkel = .02f, takt = .9f; void (*bau)(Kit&, int nr) = nullptr; }; // Haengebruecke: Ursprung a, x waagrecht nach b. Dreht sich leicht um die Linie von a nach b; die Kollision bleibt fest und gehoert ins ground-Stueck
struct HamletDef {
	const char *id = "", *name = "", *hello = "", *site = "" /* landSite */; Biome biome = Biome::Larch; // biome: Klang und was sonst noch nach alten Landschaften fragt
	std::vector<HouseKind> kinds; const char* ground = ""; /* Stueck mit Dorfmitte, Stegen und deren Wegpunkten; sein erster Wegpunkt ist der Zugang */
	std::vector<HamletHouse> houses; std::vector<HamletItem> items; std::vector<HamletLane> lanes;
	// Eigene Masse, nur wo ein Dorf andere braucht. Die Vorgaben gelten fuer die acht Weiler und werden fuer sie nicht lockerer
	float raum = kHamletR; /* Halbmesser: Zuflucht, Rodung, Ortsname */ float tief = 7, hoch = 7; /* so weit unter und ueber der Mitte gehoert es noch zum Dorf */
	size_t nah = kHamletNear, fern = kHamletAway; /* Dreiecke wie oben */
	V2 brett = {4.3f, 1.4f}; /* Tafel der Kopfgelder, vom Platz aus */ void (*zeichen)(Kit&, Mat, Col, float s) = nullptr; /* Dorfzeichen darauf: flach um den Ursprung, Halbmesser rund s, schaut nach +X */ Col brettHolz{0, 0, 0, 0}, brettDach{0, 0, 0, 0}; // a = 0: wie die anderen
	const HamletHandel* handel = nullptr; std::vector<HamletKlang> klang; std::vector<HamletLift> lifte; std::vector<HamletSchwank> schwank; std::vector<std::pair<const char*, const char*>> fugen; /* Verbindungen zwischen Wegpunkten verschiedener Stuecke: «punkt» oder «haus.punkt» */
	const char *werkLaden = "", *werkFreund = ""; // benannte Waffe im Laden und als Dank des ganzen Dorfs (Werk.h)
};
AETHERIACORE_API const std::vector<HamletDef>& hamlets(); // nur Doerfer, die schon Haeuser haben
AETHERIACORE_API const HouseKind* houseKind(const std::string& id); AETHERIACORE_API const HousePlan& housePlan(const char* kind); // Betten, Kamine, Lampen einer Bauart im Rahmen des Hauses

// ------------------------------------------------------------------ Fertig ausgerechnet, reine Funktion der Daten (nichts davon muss gespeichert werden)
struct HamletSpot { std::string id /* <haus>.<platz> oder <platz> */, node /* Wegpunkt der Welt */; V3 p; float yaw = 0; Act act{}; bool dry = false; };
struct HamletTrade { Trade kind; std::string id /* laden.<dorf> */; V3 p; int keeper = -1; /* Nummer in folkDefs */ };
struct HamletPlan { Xf at; std::vector<Xf> houses; std::vector<HamletSpot> spots; std::vector<HamletTrade> trades; std::vector<V3> smokes, hearths; std::vector<Flamme> flammen; const HamletSpot* spot(const std::string& id) const { for (const HamletSpot& s : spots) if (s.id == id) return &s; return nullptr; } };
AETHERIACORE_API const HamletPlan& hamletPlan(size_t h);           // alles in Weltkoordinaten
AETHERIACORE_API int hamletOf(size_t village);                     // Nummer in hamlets() zu einem Eintrag in villages(), -1: altes Dorf
AETHERIACORE_API void hamletMove(size_t h, const Xf* at);          // nur fuer Tests und Bilder: Dorf anderswo hinstellen (nullptr: zurueck). Vor World::build rufen
AETHERIACORE_API float hamletRand(size_t village, V3 p);           // Abstand vom Dorf auf das Mass der Weiler gerechnet (0 Mitte, 55 Rand); 1e9: zu hoch, zu tief oder kein Weiler
AETHERIACORE_API bool hamletSite(float x, float y, float m);       // true: hier darf im Dorf nichts wachsen (Haus, Steg, Gasse, Platz)
std::vector<Spot> hamletDay(int folk); Spot hamletWet(int folk);     // Tagesplan aus FolkDef::steps, Platz bei Regen
Look hamletLook(int folk);                                         // Aussehen aus FolkDef::wear
AETHERIACORE_API float liftHoch(const HamletLift& l, double t); AETHERIACORE_API Xf liftLage(size_t h, size_t nr, double t); void liftTick(Game& g, float dt); void liftBoxes(const Game& g, std::vector<DynBox>& B); // Aufzuege: Hoehe des Korbs ueber dem unteren Halt, Lage in der Welt, Mitfahren, Kollision
void hamletMoves(World& w, size_t h); bool hamletLage(const Game& g, V3 auge, const std::string& id, Xf& l); // haengt die beweglichen Netze an; ihre Lage im Bild, false: unsichtbar
void hamletHouse(World& w, Geo& g, const char* kind, const Xf& at, const std::string& pre); // ein Haus dieser Art fuer sich allein, z. B. auf einem Grundstueck
void buildHamlets(World& w); void shadeBlocks(World& w);             // baut alle Doerfer an ihren Platz; Verdeckung je Stueck
AETHERIACORE_API void hamletLights(std::vector<Light>& out);       // Lampen aller Doerfer, immer dieselbe Reihenfolge. Game::rebuild haengt sie hinten an, damit die Nummern aller anderen Lampen stehen bleiben
std::vector<VillageDef> withHamlets(std::vector<VillageDef> v); std::vector<FolkDef> withHamlets(std::vector<FolkDef> d); // haengt die neuen Doerfer an die alten Listen
AETHERIACORE_API void hamletGeo(const World& w, size_t village, int level /* 0 full + room, 1 full, 2 away, 4 fein */, Geo& out); // ausgeschriebene Netze fuer Werkzeuge, die keine Instanzen kennen
AETHERIACORE_API std::vector<Geo> hamletNets(const World& w, const std::function<int(V3 mid)>& level /* wie oben, je Stueck; 3: nur Stuben «….stube», 4: nur Kleines «….fein», 5: alles aus der Naehe; unter 0: weglassen */, int village = -1); // je Haus ein Netz «haus.<dorf>.<nr>», ferne Fassung «haus.<dorf>.<nr>.fern»

// ------------------------------------------------------------------ je Dorf eine Funktion
HamletDef hamletHeimholz(); HamletDef hamletEbbe(); HamletDef hamletWindhalm(); HamletDef hamletRosenried(); HamletDef hamletSiebenwimpel(); HamletDef hamletWinterruh(); HamletDef hamletAschbrunn(); HamletDef hamletStundenbrunn();
HamletDef hamletElfendorf(); HamletDef hamletOrkdorf(); HamletDef hamletZwergenstadt(); // Hamlets/ElfenBau.cpp, OrksBau.cpp, ZwergeBau.cpp
std::vector<FolkDef> folkHeimholz(); std::vector<FolkDef> folkEbbe(); std::vector<FolkDef> folkWindhalm(); std::vector<FolkDef> folkRosenried(); std::vector<FolkDef> folkSiebenwimpel(); std::vector<FolkDef> folkWinterruh(); std::vector<FolkDef> folkAschbrunn(); std::vector<FolkDef> folkStundenbrunn();
std::vector<FolkDef> folkElfendorf(); std::vector<FolkDef> folkOrkdorf(); std::vector<FolkDef> folkZwergenstadt(); // Folk/Elfen.cpp, Orks.cpp, Zwerge.cpp
} // namespace aether
