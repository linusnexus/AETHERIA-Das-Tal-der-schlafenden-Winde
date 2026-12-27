// Landkauf: vierzehn Grundstuecke in allen Gebieten. Wer eines am Schild kauft, holt dort Funken, Rohstoffe und Waren ab, baut es in drei Stufen aus und darf darauf selbst bauen.
// Das Land gehoert der Welt, also allen, die mitspielen. Bezahlt, wer kauft; was in der Kiste liegt, bekommt, wer sie leert (Waren gehen wie immer an die Siedlung).
// Der Ertrag laeuft mit den Spielstunden des Gastgebers (Modul::hours) und hoert nach drei Tagen auf. Eine Uhr von aussen kommt nicht vor.
// Auftraege (Ord::Mod «grund.<befehl>», n = Nummer in lots): kauf und ausbau am Schild oder an der Kiste, leeren an der Kiste
// Grundriss: vorn ist +x (Tor zum Weg), hinten rechts (-x, -y) steht spaeter das Haus, hinten links (-x, +y) liegt die Arbeit, vorn links der Unterstand, vorn rechts bleibt Platz fuer eigene Anbauten.
#pragma once
#include "Aether/Modul.h"
#include "Aether/World.h"

namespace aether {
enum class LotKind : uint8_t { Field, Wood, Quarry, Crystal, Shore };
struct LotDef {
	const char* id; const char* name; const char* line; /* Eigenart */ const char* where; /* Lage in Worten */ LotKind kind; int region; Realm realm;
	V2 p; float yaw, hx, hy; V2 road; /* hier geht der Weg ab */ int level; double hours; /* Spielstunden, die der Preis wert ist */ const char* warden; /* erst nach diesem Hueter, "" */ const char* ware; /* Ware der Siedlung, "" */ int raw; /* Rohstoff in Zehnteln vom Ueblichen */
};
AETHERIACORE_API const std::vector<LotDef>& lots(); AETHERIACORE_API int lotNo(const std::string& id); // -1: gibt es nicht
AETHERIACORE_API const char* lotKindName(LotKind k); struct LotWork { const char *name, *line; }; AETHERIACORE_API LotWork lotWork(const LotDef& l, int stage); // was eine Stufe hinstellt, 1..3
constexpr int kLotStages = 3; constexpr float kLotDays = 3, kLotReach = 4.8f, kLotAwake = 12;
constexpr float kLotWake = 6.6f, kLotDusk = 19, kLotRest = .30f; // Schlafen im eigenen Haus: bis zum Morgen, danach ausgeruht bis zum naechsten Abend (Boon::Wind, die Ausdauer kommt ein Drittel schneller zurueck)

struct Yield { double funken = 0; int raw = 0, ware = 0; };                                // je Spieltag
struct LotCost { double funken = 0; std::string goods; /* payCost */ std::string mat; int n = 0; };
AETHERIACORE_API double lotPrice(const LotDef& l);
AETHERIACORE_API Yield lotYield(const LotDef& l, int stage);
AETHERIACORE_API LotCost lotCost(const LotDef& l, int stage);                             // Ausbau auf diese Stufe, 1..3

AETHERIACORE_API Xf lotFrame(const World& w, const LotDef& l);                             // Mitte, z auf Hoehe des Tors
AETHERIACORE_API V3 lotPoint(const World& w, const LotDef& l, float x, float y);           // oertlich, auf dem Boden
AETHERIACORE_API V3 lotSign(const World& w, const LotDef& l); AETHERIACORE_API V3 lotChest(const World& w, const LotDef& l); // Fusspunkte
AETHERIACORE_API int lotAt(Realm r, float x, float y, float m = 0);                        // auf welchem Grundstueck, -1: keinem
AETHERIACORE_API bool lotSite(Realm r, float x, float y, float m);                         // hier waechst nichts Grosses: Grundstueck und Zugang
AETHERIACORE_API bool lotBare(Realm r, float x, float y, float m = 0);                     // hier waechst auch kein Gras der Welt: Bauplaetze, Weg zum Hof, Kiste, Schild
struct LotPart { V2 c, h; };                                                              // oertliches Rechteck
AETHERIACORE_API LotPart lotPart(const LotDef& l, int stage);                              // was eine Stufe neu belegt: 1 Arbeit, 2 Unterstand, 3 Haus
AETHERIACORE_API float soilAt(const World& w, V3 at, float x, float y);                    // Boden in der Welt, in der at liegt
struct LotHome { std::vector<V3> beds, smokes; };                                         // Betten (Liegehoehe) und Kamine des Hauses auf Stufe 3, in der Welt
AETHERIACORE_API const LotHome& lotHome(const World& w, int lot);
void buildLots(World& w);                                                                  // Wegpunkte und Orte

struct Holding { std::string lot, who; /* Name des Kaeufers */ int stage = 0; double funken = 0, raw = 0, ware = 0; /* in der Kiste, mit Bruchteilen */ };

struct AETHERIACORE_API Grund : Modul {
	static constexpr const char* key = "grund"; std::vector<Holding> land; float awake = 0; // Stunden, die seit der letzten Nacht wirklich gespielt wurden: mehr waechst im Schlaf nicht nach
	const Holding* of(int lot) const; bool mine(int lot) const { return of(lot) != nullptr; } bool ownAt(V3 p, float m = 0) const; const char* nowhere() const { return land.empty() ? "Bauen kannst du nur im Tal." : "Bauen kannst du nur im Tal und auf eigenem Land."; }
	bool open(const Facts& f, int lot) const;                                             // Bedingung erfuellt
	std::string why(const Game& g, int pl, int lot) const;                                // warum Kauf oder naechster Ausbau nicht geht, "" geht
	bool ready(int lot) const;                                                            // etwas Ganzes liegt in der Kiste
	float full(int lot) const;                                                            // 0..1 bis zur Grenze von drei Tagen
	bool warm(const Game& g, int lot) const;                                              // im Haus brennt Feuer: abends, oder wenn jemand auf dem Grundstueck ist
	bool rest(Game& g, int pl, V3 at);                                                    // im eigenen Bett schlafen; ausgeruht ist, wer dabei auf dem Grundstueck war
	void hours(Game& g, float dh, bool skip); void interacts(const Game& g, int pl, const ModAdd& add) const; bool use(Game& g, int pl, const std::string& id, int arg, V3 at, bool& ok);
	bool order(Game& g, int pl, const std::string& what, int n, V3 at, float yaw);
	void save(ModLines& l, bool withPlayers) const; bool read(const ModLines& l, int ver); uint64_t sig() const; uint64_t built(const Facts& f) const;
private:
	Holding* at(int lot); bool buy(Game& g, int pl, int lot); bool grow(Game& g, int pl, int lot); bool empty(Game& g, int pl, int lot);
};
} // namespace aether
