// Was Tasche, Werte, Fertigkeiten, Sammlung und Schnellwahl zeigen. Nur Anzeige: Wer die Regeln kennt (Items.h, Rpg.h), fuellt diese Felder,
// Private/View<Seite>.cpp vergleicht, begruendet und schreibt JSON fuer Web/ui. JavaScript rechnet nichts nach: Jede Zahl, jeder Pfeil und jeder Grund entsteht hier.
#pragma once
#include "Aether/Math.h"

namespace aether { struct Game; struct Order;
namespace view {

// ------------------------------------------------------------------ Plaetze, Arten, Seltenheiten
enum class Gear : uint8_t { Arm1, Arm2, Head, Chest, Hands, Legs, Charm1, Charm2, Count }; // Plaetze am Koerper, in der Reihenfolge der Anzeige
constexpr int kGears = int(Gear::Count), kRarities = 6, kPlusMax = 10;
AETHERIACORE_API const char* gearKey(Gear s); AETHERIACORE_API const char* gearName(Gear s); // waffe1 waffe2 kopf brust haende beine talisman1 talisman2
AETHERIACORE_API const char* rarityName(int r); // Schlicht, Solide, Selten, Kostbar, Sagenhaft, Himmelsgewebt
struct KindDef { const char* id; const char* name; const char* plural; Gear seat; const char* pace /* Tempo, nur Waffen */; const char* text; };
AETHERIACORE_API const std::vector<KindDef>& kindDefs(); // acht Waffenarten, vier Ruestungsteile, Talisman
AETHERIACORE_API const KindDef* kindDef(const std::string& id);
AETHERIACORE_API bool fits(const std::string& kind, Gear s); // Waffen und Talismane haben je zwei Plaetze

// ------------------------------------------------------------------ Gesamtbild
struct Total { float harm = 0 /* Schaden eines Hiebs */, life = 0 /* Lebenspunkte */, guard = 0 /* Schutz 0..1 */; };
struct Delta { int harm = 0, life = 0, guard = 0 /* Prozentpunkte */, verdict = 0 /* 1 besser, -1 schwaecher, 0 gleich gut */, most = 0 /* welche der drei am meisten ausmacht: diese Zahl steht im Gitter */; };
AETHERIACORE_API float worth(const Total& t);                       // Kampfwert aus allen dreien, nur fuer Reihenfolge und Pfeil
AETHERIACORE_API Delta delta(const Total& now, const Total& with);  // Unterschied der GEZEIGTEN Zahlen: vorher + Unterschied = nachher, auch nach dem Runden
struct Row { std::string name, value; float k = 0 /* Anteil 0..1 fuer den Balken */; }; // Zeile der Aufschluesselung

// ------------------------------------------------------------------ Tasche
struct Yield { std::string id, name; int n = 0; };                  // was beim Zerlegen herauskommt, Funken zuerst
struct Piece {
	uint32_t id = 0;                    // Kennung fuer Auftraege, nie 0
	std::string kind, look /* Aussehen, siehe ItemGeo.h */, name, from /* wo es herkommt, ein kurzer Satz */, suit /* Ruestungssatz */, element /* licht glut frost sturm dorn flut */;
	uint8_t rare = 0, plus = 0; int level = 1, need = 1 /* ab dieser Stufe tragbar */;
	std::vector<std::string> traits;    // Eigenschaften, je ein ganzer kurzer Satz
	std::vector<Yield> yield;
	bool locked = false, fresh = false; // gesperrt gegen Zerlegen; noch nicht angesehen
	Total with[2];                      // Gesamtbild, wenn man es truege (Waffe: und in der Hand haette). [1] nur bei Waffen und Talismanen: am zweiten Platz
	uint32_t found = 0;                 // Reihenfolge der Funde
};
struct SuitFx { int at = 2; std::string text; };
struct Suit { std::string id, name; int parts = 4; std::vector<SuitFx> fx; };
struct Stock { std::string id, name, text, group /* trank krug stoff fund */; int n = 0, cap = 0 /* 0: ohne Grenze */; };
struct Bag {
	std::string name; int level = 0 /* 0: Stufen gibt es noch nicht */; float xp = 0 /* 0..1 bis zur naechsten Stufe */; int sparks = 0, cap = 0 /* Plaetze, 0: ohne Grenze */;
	uint32_t worn[kGears] = {}; int hand = 0 /* 0 oder 1: Waffe in der Hand */;
	Total now[2];                       // mit der ersten und mit der zweiten Waffe in der Hand
	std::vector<Row> why[3];            // woraus Schaden, Leben und Schutz bestehen
	std::vector<Piece> pieces; std::vector<Suit> suits; std::vector<Stock> stock;
	const Piece* piece(uint32_t id) const { for (const Piece& p : pieces) if (p.id == id) return &p; return nullptr; }
	const Suit* suit(const std::string& id) const { for (const Suit& s : suits) if (s.id == id) return &s; return nullptr; }
};
struct Swap { Delta d; std::vector<std::string> gain, lose; };      // was ein Wechsel aendert; gain und lose: Satzwirkungen
AETHERIACORE_API Swap swapped(const Bag& b, const Piece& p, Gear at);
AETHERIACORE_API int suitCount(const Bag& b, const std::string& suit, const Piece* with = nullptr, Gear at = Gear::Count); // getragene Teile, mit with am Platz at
AETHERIACORE_API std::string bagJson(const Bag& b);

// ------------------------------------------------------------------ Werte
struct Gain { std::string name, unit; std::vector<float> v; int digits = 0; }; // v[i]: Wert nach i weiteren Punkten, v[0] der heutige
struct Stat { std::string id, name, text; int n = 0; std::vector<Gain> gains; }; // kraft licht ausdauer glueck
struct Respec { int cost = 0; bool here = false /* steht beim Schmied */; std::string text; }; // Umlernen, text: wo es geht oder was fehlt
struct Stats { std::string name; int level = 0; float xp = 0; int xpNow = 0, xpNeed = 0, points = 0, spent = 0, sparks = 0; std::vector<Stat> stats; Total now; std::vector<Row> why[3]; Respec respec; };
AETHERIACORE_API std::string statsJson(const Stats& s);

// ------------------------------------------------------------------ Fertigkeiten
struct Node { // Knoten im Webmuster einer Waffenart. x 0..1 quer (Kettfaden), y 0..1 laengs, oben der Anfang
	std::string id, name, text, next /* was der naechste Rang bringt */, why /* warum er noch nicht geht, leer: geht */; float x = .5f, y = 0; std::vector<int> from; int rank = 0, ranks = 1, cost = 1;
	bool active = false /* liegt auf einer Taste */; float cool = 0 /* Abklingzeit in s */, shine = 0 /* Glanz 0..1 */; std::string demo; /* Vorfuehrung an der Figur, leer: keine */
};
struct Craft { std::string id, name, text; bool open = true; std::string why; int level = 0; float xp = 0; std::vector<Node> nodes; }; // Waffenart mit Uebung
struct Skills { int points = 0; std::string hand /* Waffenart in der Hand */; std::vector<Craft> crafts; std::string slot[4]; };
AETHERIACORE_API std::string skillsJson(const Skills& s);

// ------------------------------------------------------------------ Sammlung
struct Find { std::string look, name, kind, suit, hint /* wo man es findet */; uint8_t rare = 0; bool has = false; };
struct Collection { std::vector<Find> finds; std::string worn[kGears] /* Aussehen des getragenen Stuecks */, shown[kGears] /* uebertragenes Aussehen, leer: das eigene */; int cost = 0, sparks = 0; };
AETHERIACORE_API std::string collectionJson(const Collection& c);

// ------------------------------------------------------------------ Schnellwahl
struct Quick { std::string group /* waffe trank krug kraft */, id, look, name, text, why /* warum gerade nicht */; int n = -1 /* -1: ohne Zahl */; float cool = 0 /* Rest 0..1 */; bool on = false; uint8_t rare = 0; };
AETHERIACORE_API std::string quickJson(const std::vector<Quick>& q);

// ------------------------------------------------------------------ Auftraege der Seiten
// So kommen sie aus Web/ui: ein Wort, dahinter Zahlen und Kennungen. readDeed prueft Form und Grenzen, die Regeln pruefen, ob es geht.
enum class Deed : uint8_t { Wear /* anlegen <id> <platz> */, Off /* ablegen <platz> */, Lock /* sperren <id> <0|1> */, Melt /* zerlegen <id> ... */, Seen /* gesehen <id> ..., 0: alle */, Hand /* hand <0|1> */, Grow /* wert <kraft> <n> [<licht> <n> ...] */, Respec /* umlernen */, Learn /* lernen <knoten> */, Key /* taste <0..3> <knoten oder -> */, Look /* aussehen <platz> <look oder -> */, Pick /* wahl <gruppe> <id> */, Count };
struct DeedAsk { Deed k = Deed::Count; std::vector<uint32_t> id; int seat = -1, n = 0; std::string s, group; std::vector<std::pair<std::string, int>> grow; };
constexpr int kDeedMany = 400; // so viele Stuecke hoechstens in einem Auftrag
AETHERIACORE_API bool readDeed(const std::string& text, DeedAsk& a);
AETHERIACORE_API std::string deedText(const DeedAsk& a);            // Umkehrung, fuers Netz

// ------------------------------------------------------------------ Aus dem laufenden Spiel
AETHERIACORE_API void bagOf(const Game& g, int pl, Bag& b); AETHERIACORE_API void statsOf(const Game& g, int pl, Stats& s); AETHERIACORE_API void skillsOf(const Game& g, int pl, Skills& s);
AETHERIACORE_API void collectionOf(const Game& g, int pl, Collection& c); AETHERIACORE_API void quickOf(const Game& g, int pl, std::vector<Quick>& q);
AETHERIACORE_API bool deedOrder(const Game& g, int pl, const DeedAsk& a, Order& q, std::string& why); // was die heutigen Regeln daraus machen; false: geht nicht, why sagt warum
AETHERIACORE_API bool bagPage(const Game& g, int pl, const std::string& page, std::string& json); // tasche werte fertigkeiten sammlung schnellwahl; false: andere Seite

} // namespace view
} // namespace aether
