// Handel in den Doerfern: Laden, Werkstatt und Rasthaus. Jedes Dorf hat einen Laden und eine Werkbank, die neuen Doerfer dazu ein Rasthaus.
// Die Auslage wechselt jeden Spieltag und richtet sich nach Dorf und Stufe der Figur. Sie wird aus Ort, Tag und Figur gerechnet, gespeichert wird nur, was schon weg ist.
// Bezahlt wird mit Funken (Rpg::pay). Beute liegt in der Tasche (Items.h), Waren der Siedlung sind Fakten (Quest.h itemDefs).
// Auftraege (Ord::Mod «handel.<befehl>»), alle nur am Ladentisch, der Werkbank oder in der Stube:
//   kauf n (Nummer in wares), verkauf n (Kennung des Stuecks), zurueck n (Nummer in back, neuestes zuerst), abgeben.<ware> n, aufwerten n, stimmen.<eigenschaft> n, fassen.<element> n, nacht n (Stunde), essen n (Nummer in dishes)
#pragma once
#include "Aether/Folk.h"
#include "Aether/Items.h"

namespace aether {
struct TradePost { std::string id; /* laden.<dorf>, schmied.<dorf>, rast.<dorf> */ Trade kind = Trade::Shop; std::string village, name, keeper; V3 p; int lo = 1, hi = 100; /* Stufen der Auslage */ };
AETHERIACORE_API const std::vector<TradePost>& tradePosts();           // erst gueltig, wenn die Welt steht
AETHERIACORE_API int tradePost(const std::string& id);                 // -1: gibt es nicht
constexpr float kTradeReach = 4.6f;

struct Dish { const char* name; const char* line; Boon b; float k; };  // eine Mahlzeit wirkt zwanzig Minuten, nur eine auf einmal
AETHERIACORE_API const std::vector<Dish>& dishes(const std::string& village); constexpr float kMealTime = 1200, kRestLore = .10f;

struct HamletHandel { int lo = 0, hi = 0; /* Stufen der Auslage, 0: wie das Land */ const char *sells[2] = {"", ""}, *wants[3] = {"", "", ""}; std::vector<Dish> menu; const char *laden[3] = {"", "", ""}, *schmied[3] = {"", "", ""}, *rast[3] = {"", "", ""}; }; // HamletDef::handel: Doerfer, die ihren Handel selbst mitbringen

enum class Goods : uint8_t { Gear, Mat /* Rohstoff */, Fact /* Ware der Siedlung */, Meal, Card /* Schatzkarte, steht zuhinterst */ };
struct Offer { Goods kind = Goods::Gear; std::string id, name; Gear gear; int left = 1; double price = 0; bool find = false; /* Fund des Tages */ };
struct Wish { std::string id, name; int have = 0, left = 0; double price = 0; bool dear = false; /* heute besonders gesucht */ }; // was das Dorf der Siedlung abkauft
struct Rework { int level = 0; double funken = 0; std::string mat; int n = 0; const char* why = nullptr; };                       // Kosten an der Werkbank; why: geht nicht

struct Till { std::string who, post; int day = 0, level = 1; uint32_t sold = 0; std::map<std::string, int> n; };                   // was eine Figur heute schon mitgenommen oder gebracht hat
struct Back { std::string who; Gear gear; double price = 0; }; constexpr int kBackRoom = 8;                                       // zurueckkaufen zum selben Preis
struct Tonic { std::string who, name; int slot = 0; /* 0 gegessen, 1 ausgeruht */ Boon b = Boon::Life; float k = 0, left = 0; };
struct Rumour { int warden; std::string text; bool open; };

AETHERIACORE_API double gearWorth(const Gear& q);                      // Preis im Laden
inline double gearPays(const Gear& q) { return std::floor(gearWorth(q) * .25); }

struct AETHERIACORE_API Market : Modul {
	static constexpr const char* key = "handel"; std::vector<Till> tills; std::vector<Back> backs; std::vector<Tonic> tonics;
	std::vector<Offer> wares(const Game& g, int pl, int post) const; std::vector<Wish> wishes(const Game& g, int pl, int post) const; std::vector<const Back*> back(const Game& g, int pl) const;
	Rework raise(const Game& g, int pl, int post, const Gear& q) const; Rework tune(const Gear& q) const; Rework inlay(const Gear& q) const; // Stufe nachziehen, Eigenschaft neu, Element fassen
	double bed(const Game& g, int pl) const; double meal(const Game& g, int pl) const; /* Preis fuer Bett und Mahlzeit */ std::vector<Rumour> rumours(const Game& g, int post) const; std::string hello(const Game& g, int post) const;
	int at(const Game& g, int pl, Trade kind) const;                   // Stelle in Reichweite, -1: keine
	float boon(const Game& g, int pl, Boon b) const;                   // Mahlzeit und Nachtruhe
	void tonic(Tonic t);                                               // ersetzt, was auf demselben Platz wirkt
	void tick(Game& g, float dt); void interacts(const Game& g, int pl, const ModAdd& add) const; bool use(Game& g, int pl, const std::string& id, int arg, V3 at, bool& ok);
	bool order(Game& g, int pl, const std::string& what, int n, V3 at, float yaw);
	void save(ModLines& l, bool withPlayers) const; bool read(const ModLines& l, int ver); uint64_t sig() const;
private:
	const Till* till(const std::string& who, const std::string& post, int day) const; Till& open(Game& g, int pl, int post);
};
} // namespace aether
