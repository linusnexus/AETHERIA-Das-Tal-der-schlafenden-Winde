// Kopfgelder: in jedem der dreizehn Doerfer haengt am Platz ein Brett mit Zetteln. Hoechstens drei nimmt man zugleich an, gemeinsam mit allen, die mitspielen.
// Ein Zettel ist eine reine Rechnung aus Dorf, Spieltag und dem, was beim ersten Blick des Tages festgehalten wurde. Darum ist er fuer alle derselbe, auch nach dem Laden.
// Nichts verfaellt: Angenommenes bleibt, bis es erledigt oder zurueckgehaengt ist. Es zaehlt nur die Spielzeit, nie die Uhr des Rechners.
// Fakten: kopf.<dorf>.tag (Spieltag + 1), .stufe, .hueter (Nummer * 8 + Rang), .ziel (Dorf + 1), .weg (Bit je abgehaengtem Zettel), ruf.<dorf> (Punkte), kopf.zahl (alle erledigten), kopf.folgt (Nummer des verfolgten Auftrags)
// Meldungen (EvKind::Effect): kopf.spur (d: Richtung), kopf.auftritt «gesuchter», kopf.schutz, kopf.schutzbricht, kopf.zorn, kopf.wankt, kopf.faellt «gesuchter», kopf.zeichen und kopf.trifft «zug.treffer» (k: mark), kopf.ueberfall, kopf.lohn «dorf», kopf.ruf «dorf», kopf.nimm
// Befehle (Ord::Mod «kopfgeld.…»): nimm.<dorf> n (Zettel), lohn n (Auftrag), weg n (zurueckhaengen), folgen n
#pragma once
#include "Aether/Items.h"
#include "Aether/Nightfolk.h"
#include "Aether/Warden.h"

namespace aether {
struct World;
AETHERIACORE_API int brettDoerfer(); /* Laerchenfall und alle villages() */ constexpr int kKopfPlatz = 3 /* so viele zugleich */; constexpr float kBrettWeit = 4.2f; // so nah liest man und holt den Lohn
AETHERIACORE_API const char* brettDorf(int d); AETHERIACORE_API const char* brettName(int d); AETHERIACORE_API int brettNo(const std::string& dorf); // 0 Laerchenfall, danach wie villages(); -1: gibt es nicht
AETHERIACORE_API V2 brettXY(int d); AETHERIACORE_API Xf brettOrt(const World& w, int d);                   // +X zeigt zum Leser
AETHERIACORE_API void brettSpanne(int d, int& lo, int& hi);            // Stufen der Zettel
AETHERIACORE_API int brettGebiet(int d);                               // Nummer in regions()

enum class Jagd : uint8_t { Gesucht /* einer mit Namen und Dienern */, Rudel, Lager /* drei Wellen, nur nachts */, Hueter /* faellt noch einmal, im offenen Rang */, Fracht /* ein Paket durch gefaehrliches Land */, Count };
AETHERIACORE_API const char* jagdName(Jagd j); AETHERIACORE_API const char* mehrere(MobKind k); // «Russlinge»

// ------------------------------------------------------------------ Die Gesuchten
enum KopfZug : uint8_t { kZStampf = 1, kZWelle = 2, kZFaecher = 4, kZRegen = 8, kZSprung = 16, kZRing = 32, kZSense = 64 }; // Bit = Nummer in kopfKit().moves
struct GesuchtDef {
	const char *id, *name, *tat /* was man ihm vorwirft */, *rat /* wie man ihn faellt */; int region; MobKind kind /* so bewegt er sich und beisst */, diener; int n; float gross, leben /* in Hieben der alten Klinge */, biss /* Faktor */; int zuege; bool schutz /* solange Diener leben, geht fast nichts durch */; NightLook look;
};
AETHERIACORE_API const std::vector<GesuchtDef>& gesuchte(); AETHERIACORE_API int gesuchtNo(const std::string& id);
constexpr uint8_t kAnfuehrer = 255;                                     // Mob::mark: Anfuehrer eines Rudels oder Lagers, sieht aus wie seine Art, nur groesser und vernarbt. 1..: Gesuchter Nummer mark - 1
AETHERIACORE_API const WKit& kopfKit();                                // die Zuege als Daten, dieselben Flaechen wie bei den Huetern

// ------------------------------------------------------------------ Orte
struct Revier { std::string id, name; V3 p; float r = 12; }; AETHERIACORE_API const std::vector<Revier>& reviere(int d); // wo rund um ein Dorf gejagt wird

// ------------------------------------------------------------------ Zettel und Auftraege
struct Zettel { Jagd art = Jagd::Gesucht; int nr = 0, schwere = 1 /* 0 leicht, 1 ebenbuertig, 2 gefaehrlich */, stufe = 1; std::string wer /* Gesuchter, Art oder Hueter */, wo /* Revier */; int ziel = -1 /* Dorf der Fracht */, n = 0, rang = 1; bool weg = false; /* heute schon abgehaengt */ };
AETHERIACORE_API double kopfFunken(const Zettel& z); AETHERIACORE_API float kopfWert(Jagd a, int schwere); /* Lohn am Brett in gewoehnlichen Gegnern */ AETHERIACORE_API int kopfRuf(const Zettel& z); AETHERIACORE_API Spoils kopfBeute(const Zettel& z);
AETHERIACORE_API std::string kopfTitel(const Zettel& z); AETHERIACORE_API std::string kopfText(const Zettel& z); AETHERIACORE_API std::string kopfOrt(int dorf, const Zettel& z);
struct Auftrag {
	Zettel z; int id = 0, dorf = 0, tag = 0; int stand = 0; /* Gesucht: 0 Spur suchen, 1 Unterschlupf, 9 erledigt. Sonst 1, 9 */ int zahl = 0; /* Rudel: erlegt; Lager: Welle; Fracht: Ueberfaelle */ V3 spur, paket; int traeger = -1; /* Fracht: Figur oder -1 */ float weit = 0; /* Fracht: groesster zurueckgelegter Anteil */
	bool fertig() const { return stand == 9; }
	// laufend, nie im Spielstand
	float ruhe = 0, leer = 0, warte = 0; bool kampf = false, schirm = false; V3 vorP; // vorP: Mitte des Kampfs, bei der Fracht die letzte Stelle des Traegers
};
struct KopfZiel { int id = 0; V3 p; float r = 0; /* Umkreis auf der Karte */ std::string text; bool fertig = false; };

// ------------------------------------------------------------------ Ruf
constexpr int kRufStufen = 3; AETHERIACORE_API int rufStufe(const Facts& f, int d); AETHERIACORE_API int rufSchwelle(int stufe); /* Punkte */ AETHERIACORE_API const char* rufName(int stufe); AETHERIACORE_API float rufRabatt(const Facts& f, const std::string& dorf); // Anteil, um den die Laeden im Dorf guenstiger sind

struct AETHERIACORE_API Kopfgeld : Modul {
	static constexpr const char* key = "kopfgeld"; static constexpr float hz = 15;
	std::vector<Auftrag> alle; int naechste = 1; std::vector<WardenZone> zonen; float still = 9; uint8_t zid = 0; Rng rng{90210};
	std::vector<Zettel> aushang(const Game& g, int d) const;             // vier Zettel, ab «Bekannt» fuenf
	void aufschlagen(Game& g, int d);                                    // haelt den Tag fest: der erste Blick zaehlt fuer alle
	const Auftrag* find(int id) const; Auftrag* find(int id); KopfZiel ziel(const Game& g, const Auftrag& a) const; int folgt(const Game& g) const; // Nummer des verfolgten Auftrags, 0: keiner
	int nimm(Game& g, int d, int nr, int pl); bool lohn(Game& g, int id, int pl);  // nimm: Nummer des Auftrags, 0: geht nicht
	const char* nimmWhy(const Game& g, int d, const Zettel& z) const; const char* lohnWhy(const Game& g, int pl, const Auftrag& a) const; // nullptr: geht
	bool ruhig(V3 p) const;                                              // hier tobt oder droht ein Auftrag: keine gewoehnlichen Nachtwesen dazu
	// gerufen aus Combat.cpp und Warden.cpp
	bool geschuetzt(const Game& g, const Mob& b) const; int zugWahl(const Game& g, const Mob& b, float l); /* 0: keiner */ void zug(Game& g, Mob& b, float dt); void gefallen(Game& g, Mob& b, int pl); void getroffen(Game& g, Mob& b, float k); void hueterFiel(Game& g, int who, int rang, V3 at);
	void init(Game& g); void tick(Game& g, float dt); void interacts(const Game& g, int pl, const ModAdd& add) const; bool use(Game& g, int pl, const std::string& id, int arg, V3 at, bool& ok); bool order(Game& g, int pl, const std::string& what, int n, V3 at, float yaw);
	void save(ModLines& l, bool withPlayers) const; bool read(const ModLines& l, int ver); void loaded(Game& g, bool withPlayers); uint64_t sig() const; void take(Kopfgeld& neu);
	bool put(const Game& g, int pl, int part, std::string& out) const; bool get(Game& g, int part, const std::string& b); void silent(Game& g);
private:
	void fuehre(Game& g, Auftrag& a, float dt); void flaechen(Game& g, float dt); void lege(Game& g, const Mob& b, int mv, int hit, int k, float t); Mob* ruf(Game& g, const Auftrag& a, MobKind k, uint8_t mark, V3 c, float r0, float r1); void fertig(Game& g, Auftrag& a, V3 at); void weg(Game& g, int id); void platz(Game& g, int n); void hinaus(Game& g, int job); void trage(Game& g, Auftrag& a, float dt);
};
// Gestalt: Brett in der Welt, Zettel im Wind, Schmuck nach dem Ruf (KopfgeldGeo.cpp)
AETHERIACORE_API bool brettSite(const World& w, V3 p, float m); /* hier steht das Brett oder wer es liest */ void buildBretter(World& w); void brettGeo(const Game& g, V3 eye, float time, Geo& out); void frachtGeo(const Game& g, V3 eye, float time, Geo& out);
} // namespace aether
