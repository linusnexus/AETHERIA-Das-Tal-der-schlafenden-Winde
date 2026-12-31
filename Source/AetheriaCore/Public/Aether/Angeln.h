// Angeln und Kochen. Ausgeworfen wird, wo tiefes Wasser vor der Figur liegt; danach gehoert die Benutzen-Taste der Schnur: anhauen, einholen (halten), nachgeben (loslassen).
// Der Fisch wechselt zwischen Ruhe und Flucht. Wer waehrend der Flucht haelt, dem reisst die Schnur, wer zu lange nachgibt, dem schuettelt er sich ab. Flucht und Angelzug machen ihn muede, dann kommt er an Land.
// Der Fang liegt im Korb (je Figur gespeichert), am Feuer wird daraus eine Speise. Sie wirkt ueber Market::tonic auf dem Platz «gegessen»: nie zwei zugleich, auch nicht mit dem Rasthaus.
// Kraeuter: wer vor einer Pflanze aus kraeuter() steht, zupft davon; die Pflanze bleibt stehen und gibt am naechsten Tag wieder etwas. Rezepte lernt man an ihrer Quelle (Speise::quelle).
// Springstellen: alle paar Stunden springen anderswo Fische; wer dorthin wirft, wartet kuerzer und faengt eher einen seltenen. Rang: folgt allein aus dem Buch.
// Auftraege (Ord::Mod): angeln.koche.<speise> (nur an einem Feuer), angeln.verkaufe.<fisch | alle> (im Rasthaus oder am Laden)
// Meldungen (EvKind::Effect), k: Nummer des Fischs: angel.wurf, angel.platsch, angel.zupf, angel.biss, angel.haken, angel.flucht, angel.sprung, angel.riss, angel.weg, angel.fang (b: neu, rekord), koch.start, koch.fertig (k: Speise), kraut.zupf (k: Nummer des Krauts), koch.rezept, angel.verkauf
#pragma once
#include "Aether/Items.h"
#include "Aether/Modul.h"
#include <set>

namespace aether {
struct Geo; struct World; struct WaterHit; struct Mark;
enum class Gewaesser : uint8_t; struct FischArt; // AngelnDaten.h
enum class Angelzug : uint8_t { Keine, Wurf, Warten, Biss, Drill, Fang, Weg, Count };
constexpr float kWurfZeit = 1.15f, kWurfLos = .55f /* da verlaesst der Schwimmer die Rute */, kBissZeit = 1.15f, kFangZeit = 4.2f, kEinholen = .8f, kFlieht = .5f /* so lange vorher kuendigt er die Flucht an */, kRissZeit = .35f, kLockerZeit = 2.4f, kLeineMax = 14.f, kAbgang = 1.15f /* weiter weg von der Stelle: die Schnur kommt ein */;
struct Leine { // eine ausgeworfene Schnur, laeuft nie in den Spielstand
	Angelzug z = Angelzug::Keine; int art = -1, stufe = 1; float t = 0, dauer = 0, cm = 0; V3 stand, haken; /* Schwimmer oder Fisch, auf dem Wasserspiegel */ Gewaesser wo{}; uint8_t rang = 0; bool gut = false; /* an einer Springstelle */ float yaw = 0, spann = 0, kraft = 1, weite = 0, seite = 0, ufer = 1.7f; float lauf = 0 /* flieht noch so lange */, ruhe = 0 /* bis zur naechsten Flucht */, dreh = 1, locker = 0, riss = 0, halt = 0, zupf = 0;
	bool neu = false, rekord = false, fort = false /* Weg: mit leerem Haken */; bool zieht() const { return halt > 0; } bool warnt() const { return z == Angelzug::Drill && lauf <= 0 && kraft > .05f && ruhe < kFlieht; } bool flieht() const { return z == Angelzug::Drill && lauf > 0; }
};
struct Fischbuch { int korb = 0, gefangen = 0; float rekord = 0; double funken = 0; /* was der Korb beim Verkauf bringt */ };
struct Angler { std::string who; float pech = 0; /* Wuerfe ohne seltenen Fisch: die Chance waechst */ std::map<std::string, Fischbuch> buch; std::map<std::string, int> kraut; std::set<std::string> rezepte; std::map<uint32_t, float> gezupft; /* Pflanze, Spieltag */ };
struct Kochtopf { int pl = 0, speise = 0; float t = 0; V3 p; }; constexpr float kKochZeit = 3.2f;
struct Wurfstelle { bool da = false; V3 ziel; float ufer = 1.7f; Gewaesser wo{}; bool gut = false; };
struct Krautstelle { int kraut = -1; uint32_t id = 0; V3 p; }; // eine Pflanze vor der Figur

AETHERIACORE_API bool gewaesserAn(const World& w, V3 p, WaterHit& h, Gewaesser& wo); // Wasser, in dem es Fische gibt: Spiegel bei x, y um die Hoehe p.z
AETHERIACORE_API V3 kochstelle(const Game& g, V3 p);                                 // naechstes brennendes Feuer in Reichweite, z < -9000: keines
AETHERIACORE_API bool springstelle(const Game& g, V3 p, V3& o, float weit = 4);        // springen hier gerade Fische? o: Mitte auf dem Spiegel
struct AETHERIACORE_API Angeln : Modul {
	static constexpr const char* key = "angeln"; static constexpr float hz = 15;
	std::vector<Angler> angler; std::vector<Leine> leinen; /* je Figur, wie Game::players */ std::vector<Wurfstelle> stellen; std::vector<Krautstelle> kraeuter; std::vector<Kochtopf> toepfe;
	const Leine* leine(int pl) const { return pl >= 0 && pl < int(leinen.size()) && leinen[size_t(pl)].z != Angelzug::Keine ? &leinen[size_t(pl)] : nullptr; }
	const Angler* buch(const Game& g, int pl) const; Angler& eintrag(Game& g, int pl);
	Wurfstelle suche(const Game& g, int pl) const; int fischZahl(const Game& g, int pl) const; int hat(const Game& g, int pl, const std::string& zutat) const; bool kennt(const Game& g, int pl, int speise) const; const char* kochWhy(const Game& g, int pl, int speise) const; // nullptr: geht
	bool werfen(Game& g, int pl); bool koche(Game& g, int pl, int speise); bool pfluecke(Game& g, int pl); bool lerne(Game& g, int pl, const std::string& quelle); // true: neues Rezept
	Krautstelle sucheKraut(const Game& g, int pl) const; int kaeufer(const Game& g, int pl) const; /* Nummer in tradePosts(), -1: niemand kauft hier Fisch */ double preis(const Game& g, int pl, const std::string& fisch) const; double verkaufe(Game& g, int pl, const std::string& fisch /* leer: alle */); int rang(const Game& g, int pl) const; /* 0 .. 5 */
	void tick(Game& g, float dt); void interacts(const Game& g, int pl, const ModAdd& add) const; bool use(Game& g, int pl, const std::string& id, int arg, V3 at, bool& ok); bool hold(Game& g, int pl, const std::string& id, float dt); bool order(Game& g, int pl, const std::string& what, int n, V3 at, float yaw);
	void save(ModLines& l, bool withPlayers) const; bool read(const ModLines& l, int ver); void loaded(Game& g, bool withPlayers); uint64_t sig() const; void take(Angeln& neu) { angler = std::move(neu.angler); }
	bool put(const Game& g, int pl, int part, std::string& out) const; bool get(Game& g, int part, const std::string& b); void silent(Game& g);
private:
	Rng rng{8128}; float sucht = 0, aus = 0; std::vector<std::string> satt; /* welche Mahlzeit je Figur zuletzt wirkte: im Rasthaus lernt man Rezepte */  void fuehre(Game& g, int pl, Leine& L, float dt); void drill(Game& g, int pl, Leine& L, float dt); void fange(Game& g, int pl, Leine& L); void verliere(Game& g, int pl, Leine& L, const char* was, const char* text); int beisst(const Game& g, int pl, Gewaesser wo, bool gut);
};

// Gestalt (AngelnGeo.cpp)
AETHERIACORE_API void fischGeo(Geo& o, const FischArt& a, const Xf& x, float laenge, float schlag /* Schwanz, -1..1 */, float maul = 0);
AETHERIACORE_API V3 rutenRichtung(const Leine& L);                      // Blick der Rute in der Welt
AETHERIACORE_API void angelGeo(const Game& g, int pl, V3 griff, V3 griff2, float t, Geo& o, std::vector<Mark>& linien); // Rute, Schnur, Schwimmer, Fisch
AETHERIACORE_API void kochGeo(const Game& g, float t, V3 eye, Geo& o);
} // namespace aether
