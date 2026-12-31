// Angeln und Kochen. Ausgeworfen wird, wo tiefes Wasser vor der Figur liegt; danach gehoert die Benutzen-Taste der Schnur: anhauen, einholen (halten), nachgeben (loslassen).
// Der Fisch wechselt zwischen Ruhe und Flucht. Wer waehrend der Flucht haelt, dem reisst die Schnur, wer zu lange nachgibt, dem schuettelt er sich ab. Flucht und Angelzug machen ihn muede, dann kommt er an Land.
// Der Fang liegt im Korb (je Figur gespeichert), am Feuer wird daraus eine Speise. Sie wirkt ueber Market::tonic auf dem Platz «gegessen»: nie zwei zugleich, auch nicht mit dem Rasthaus.
// Auftraege (Ord::Mod): angeln.koche.<speise> (nur an einem Feuer)
// Meldungen (EvKind::Effect), k: Nummer des Fischs: angel.wurf, angel.platsch, angel.zupf, angel.biss, angel.haken, angel.flucht, angel.sprung, angel.riss, angel.weg, angel.fang (b: neu, rekord), koch.start, koch.fertig (k: Speise)
#pragma once
#include "Aether/Items.h"
#include "Aether/Modul.h"
#include <set>

namespace aether {
struct Geo; struct World; struct WaterHit; struct Mark;
enum class Gewaesser : uint8_t { Weiher, Count };
AETHERIACORE_API const char* gewaesserName(Gewaesser w);
enum class Fischmuster : uint8_t { Glatt, Binden /* quer */, Tupfen, Band /* laengs */, Marmor };
struct FischBau { // Gestalt in Laengen des Fischs; +X zum Maul
	float hoch, dick, bauch /* Lage der dicksten Stelle, 0 Maul .. 1 Schwanz */, schwanz /* Hoehe der Schwanzflosse */, gabel /* 0 rund .. 1 tief gegabelt */, ruecken /* Hoehe der Rueckenflosse */, maul /* 0 spitz .. 1 breit */, bart /* Laenge der Barteln, 0 keine */;
	uint32_t oben, seite, unten, flosse; Fischmuster muster; uint32_t zeichnung; float licht /* eigenes Licht, 0 keines */; uint32_t schein;
};
struct FischArt { const char *id, *name, *text; Gewaesser wo; int selten; /* 0 haeufig, 1 nicht jeden Tag, 2 selten */ float cm0, cm1; float wucht /* so hart zieht er, 0..1 */, aus /* Sekunden bis er muede ist */, tempo /* m/s auf der Flucht */, wert /* in gewoehnlichen Gegnern */; float von, bis; /* beste Stunden, gleich: immer */ FischBau bau; };
AETHERIACORE_API const std::vector<FischArt>& fische(); AETHERIACORE_API int fischNo(const std::string& id); // -1: gibt es nicht

struct Zutat { const char* id; /* Fisch, Kraut oder «fisch»: irgendeiner */ int n; };
struct Speise { const char *id, *name, *text; std::vector<Zutat> aus; Boon b; float k, dauer; bool bekannt; /* von Anfang an */ const char* fund; /* wo man das Rezept findet */ };
AETHERIACORE_API const std::vector<Speise>& speisen(); AETHERIACORE_API int speiseNo(const std::string& id);

enum class Angelzug : uint8_t { Keine, Wurf, Warten, Biss, Drill, Fang, Weg, Count };
constexpr float kWurfZeit = 1.15f, kWurfLos = .55f /* da verlaesst der Schwimmer die Rute */, kBissZeit = 1.15f, kFangZeit = 4.2f, kEinholen = .8f, kFlieht = .5f /* so lange vorher kuendigt er die Flucht an */, kRissZeit = .35f, kLockerZeit = 2.4f, kLeineMax = 14.f, kAbgang = 1.15f /* weiter weg von der Stelle: die Schnur kommt ein */;
struct Leine { // eine ausgeworfene Schnur, laeuft nie in den Spielstand
	Angelzug z = Angelzug::Keine; int art = -1, stufe = 1; float t = 0, dauer = 0, cm = 0; V3 stand, haken; /* Schwimmer oder Fisch, auf dem Wasserspiegel */ float yaw = 0, spann = 0, kraft = 1, weite = 0, seite = 0, ufer = 1.7f; float lauf = 0 /* flieht noch so lange */, ruhe = 0 /* bis zur naechsten Flucht */, dreh = 1, locker = 0, riss = 0, halt = 0, zupf = 0;
	bool neu = false, rekord = false, fort = false /* Weg: mit leerem Haken */; bool zieht() const { return halt > 0; } bool warnt() const { return z == Angelzug::Drill && lauf <= 0 && kraft > .05f && ruhe < kFlieht; } bool flieht() const { return z == Angelzug::Drill && lauf > 0; }
};
struct Fischbuch { int korb = 0, gefangen = 0; float rekord = 0; double funken = 0; /* was der Korb beim Verkauf bringt */ };
struct Angler { std::string who; std::map<std::string, Fischbuch> buch; std::map<std::string, int> kraut; std::set<std::string> rezepte; };
struct Kochtopf { int pl = 0, speise = 0; float t = 0; V3 p; }; constexpr float kKochZeit = 3.2f;
struct Wurfstelle { bool da = false; V3 ziel; float ufer = 1.7f; Gewaesser wo = Gewaesser::Weiher; };

AETHERIACORE_API bool gewaesserAn(const World& w, V3 p, WaterHit& h, Gewaesser& wo); // Wasser, in dem es Fische gibt: Spiegel bei x, y um die Hoehe p.z
AETHERIACORE_API V3 kochstelle(const Game& g, V3 p);                                 // naechstes brennendes Feuer in Reichweite, z < -9000: keines
struct AETHERIACORE_API Angeln : Modul {
	static constexpr const char* key = "angeln"; static constexpr float hz = 15;
	std::vector<Angler> angler; std::vector<Leine> leinen; /* je Figur, wie Game::players */ std::vector<Wurfstelle> stellen; std::vector<Kochtopf> toepfe;
	const Leine* leine(int pl) const { return pl >= 0 && pl < int(leinen.size()) && leinen[size_t(pl)].z != Angelzug::Keine ? &leinen[size_t(pl)] : nullptr; }
	const Angler* buch(const Game& g, int pl) const; Angler& eintrag(Game& g, int pl);
	Wurfstelle suche(const Game& g, int pl) const; int fischZahl(const Game& g, int pl) const; int hat(const Game& g, int pl, const std::string& zutat) const; bool kennt(const Game& g, int pl, int speise) const; const char* kochWhy(const Game& g, int pl, int speise) const; // nullptr: geht
	bool werfen(Game& g, int pl); bool koche(Game& g, int pl, int speise);
	void tick(Game& g, float dt); void interacts(const Game& g, int pl, const ModAdd& add) const; bool use(Game& g, int pl, const std::string& id, int arg, V3 at, bool& ok); bool hold(Game& g, int pl, const std::string& id, float dt); bool order(Game& g, int pl, const std::string& what, int n, V3 at, float yaw);
	void save(ModLines& l, bool withPlayers) const; bool read(const ModLines& l, int ver); void loaded(Game& g, bool withPlayers); uint64_t sig() const; void take(Angeln& neu) { angler = std::move(neu.angler); }
	bool put(const Game& g, int pl, int part, std::string& out) const; bool get(Game& g, int part, const std::string& b); void silent(Game& g);
private:
	Rng rng{8128}; float sucht = 0, aus = 0; void fuehre(Game& g, int pl, Leine& L, float dt); void drill(Game& g, int pl, Leine& L, float dt); void fange(Game& g, int pl, Leine& L); void verliere(Game& g, int pl, Leine& L, const char* was, const char* text); int beisst(const Game& g, Gewaesser wo, int stufe);
};

// Gestalt (AngelnGeo.cpp)
AETHERIACORE_API void fischGeo(Geo& o, const FischArt& a, const Xf& x, float laenge, float schlag /* Schwanz, -1..1 */, float maul = 0);
AETHERIACORE_API V3 rutenRichtung(const Leine& L);                      // Blick der Rute in der Welt
AETHERIACORE_API void angelGeo(const Game& g, int pl, V3 griff, V3 griff2, float t, Geo& o, std::vector<Mark>& linien); // Rute, Schnur, Schwimmer, Fisch
AETHERIACORE_API void kochGeo(const Game& g, float t, V3 eye, Geo& o);
} // namespace aether
