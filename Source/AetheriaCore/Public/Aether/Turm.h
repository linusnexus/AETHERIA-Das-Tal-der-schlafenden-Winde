// Der Turm der Winde: hundert Stockwerke, jedes ein Kampf oder eine Probe, alle zehn ein Waechter. Aussen steht er im Land (TurmAussen.cpp), innen ist immer nur ein
// Stockwerk gebaut (TurmBau.cpp), am Ort Fern::Turm. Was auf welchem Stockwerk wartet, steht fest: fuer alle Mitspieler gleich, nach dem Laden gleich.
// Fakten: p.<id>.turm hoechstes geschafftes Stockwerk, p.<id>.turm.ein gewaehlter Einstieg, p.<id>.turm.z<k> einmaliger Lohn des Zehners k (1 bis 10) abgeholt, p.<id>.turm.segel und .umhang was davon getragen wird (0 nichts).
// Meldungen (EvKind::Effect): turm.saeule (Windsaeule geht auf), turm.hinauf, turm.welle «Nummer», turm.erscheint «Art», turm.platte (faellt), turm.licht «Nummer» k (Rest), turm.licht.aus, turm.boe, turm.sturz «Figur»
#pragma once
#include "Aether/Fern.h"
#include "Aether/Items.h"
#include "Aether/Modul.h"
#include <array>

namespace aether {
struct World; struct Kit; struct Mob; struct Updraft; struct WardenDef; struct WKit;
enum class TurmArt : uint8_t { Wellen, Gezeichnet, Schwund /* der Boden faellt weg */, Aufstieg /* mit dem Segel hinauf */, Lichter /* beschuetzen */, Waechter, Count };
enum class TurmRegel : uint8_t { Keine, Gegenwind /* Boeen aus wechselnder Richtung */, Dunkel, Flink /* schnelle Gegner */, Zehrend /* kein Licht kehrt zurueck */, Count };
AETHERIACORE_API const char* turmArtName(TurmArt a); AETHERIACORE_API const char* turmRegelName(TurmRegel r); AETHERIACORE_API const char* turmArtRat(TurmArt a); // ein Satz: worum es geht
constexpr int kTurmStock = 100, kTurmZehner = 10, kTurmStimmungen = 5, kTurmPlatten = 30, kTurmLichter = 3;
struct TurmStock { int nr = 1; TurmArt art = TurmArt::Wellen; TurmRegel regel = TurmRegel::Keine; int stufe = 5 /* der Gegner */, stimmung = 0 /* 0 Wurzelgewoelbe, 1 Uhrwerk, 2 Garten im Wind, 3 Sturmhalle, 4 Himmel */, wellen = 1, punkte = 3 /* Staerke je Welle, ein kleines Wesen zaehlt 1 */; float lohn = 2; /* in gewoehnlichen Gegnern dieser Stufe */ uint32_t saat = 1; };
AETHERIACORE_API const TurmStock& turmStock(int nr); AETHERIACORE_API const char* turmStimmung(int k); AETHERIACORE_API std::string turmText(int nr); // «Stockwerk 23, Wellen, Gegenwind, Stufe 26»
AETHERIACORE_API int turmEinstieg(int best);          // hoechster erlaubter Einstieg: 1, 11, 21 … nach dem letzten geschafften Zehner

// ------------------------------------------------------------------ Innenraum: Masse in Metern um kTurmMid, z 0 ist der Boden
constexpr float kTurmR = 25.f, kTurmKern = 5.4f; constexpr V3 kTurmAn{-22.6f, 0, 0}; // Halbmesser des Raums, feste Mitte beim schwindenden Boden, Ankunft auf dem Balkon (Blick nach +x)
struct TurmPlatte { float r0, r1, a, h; };            // Ringstueck: innen, aussen, Mittelwinkel, halber Winkel
AETHERIACORE_API const TurmPlatte& turmPlatte(int i); AETHERIACORE_API float turmPlatteDa(const TurmStock& s, int i, float t); // 1 liegt fest, 0..1 bebt gleich, <= 0 ist weg
struct TurmSims { V3 p; float r; };                   // Absatz im Schacht
struct TurmSchacht { std::vector<TurmSims> simse; std::vector<Updraft> wind; float hoch; }; AETHERIACORE_API const TurmSchacht& turmSchacht(int nr); // nur Stockwerke mit Aufstieg; Orte schon in der Welt
AETHERIACORE_API V3 turmLicht(int i);                 // Schale eines der drei Lichter
AETHERIACORE_API V3 turmSaeule(const TurmStock& s);   // Fuss der Windsaeule, die weiter hinauftraegt
AETHERIACORE_API V2 turmBoe(const TurmStock& s, float t, float* droht = nullptr); // Boe in m/s; droht 0..1: sie kommt gleich

// ------------------------------------------------------------------ aussen
AETHERIACORE_API V3 turmFuss();                       // Mitte des Sockels auf der Hoehe des Pflasters
constexpr V2 kTurmOrt{-470.f, 42.f}; constexpr float kTurmPlatz = 19.5f, kTurmHoehe = 176.f; // auf einer flachen Kuppe an der Weststrasse zwischen dem Tor zur Kueste und Dorf, 30 m neben dem Weg. Halbmesser des Vorplatzes, sichtbare Hoehe bis in die Wolken
AETHERIACORE_API V3 turmTuer(); AETHERIACORE_API float turmTuerYaw(); AETHERIACORE_API V3 turmRose(); AETHERIACORE_API V3 turmFeuer(); AETHERIACORE_API V3 turmTruhe(); // Schwelle, Blick aus der Tuer heraus, Windrose daneben (waehlt den Einstieg), Stoffgestell (waehlt Segel und Umhang)
AETHERIACORE_API bool turmSite(float x, float y, float m); // gehoert zum Turm und seinem Vorplatz: dort waechst nichts
struct DialogLine; void turmWache(Game& g); bool turmWacheTalk(Facts& f, const std::string& npc, float hour, std::vector<DialogLine>& d); struct Look; struct HeroLook; Look turmWacheLook(); HeroLook turmWacheHero(); // Wendla, die Waechterin in der Halle
void buildTurm(World& w); struct Geo; AETHERIACORE_API void turmGeo(const struct Game& g, V3 eye, Geo& out); // aussen, fest; was sich innen bewegt: Platten, Lichter

// ------------------------------------------------------------------ Waechter und Lohn
AETHERIACORE_API const std::vector<WardenDef>& turmWaechter(); // zehn, in der Reihenfolge der Zehner. Nummern im Kampf ab wardenDefs().size(), siehe wardenDef()
std::vector<const WKit*> turmKits();
struct TurmLohn { const char* name; const char* text; const char* titel; const char* def = nullptr; /* Ausruestung */ int segel = 0, umhang = 0; /* ab 1; 0 keines */ Boon boon = Boon::Count; float um = 0; /* kleiner bleibender Vorteil */ };
AETHERIACORE_API const TurmLohn& turmLohn(int zehner); // 1 bis 10. Segel, Umhaenge, Titel und Vorteile gibt es nur hier
struct TurmStoff { const char* name; Col grund, zweit, zier; uint8_t art; }; constexpr int kTurmSegel = 4, kTurmUmhang = 4; // Segel: art waehlt das Muster in Figure::sail. Umhang: art ist das Motif
AETHERIACORE_API const TurmStoff& turmSegel(int i); AETHERIACORE_API const TurmStoff& turmUmhang(int i); // ab 1
AETHERIACORE_API bool turmHat(const Facts& f, const std::string& id, int zehner); AETHERIACORE_API const char* turmTitel(const Facts& f, const std::string& id); // Titel nach dem hoechsten Zehner, sonst ""
AETHERIACORE_API int turmTraegt(const Facts& f, const std::string& id, bool umhang); // gewaehltes Segel oder gewaehlter Umhang, 0 keins

struct AETHERIACORE_API Turm : Modul {
	static constexpr const char* key = "turm"; static constexpr float hz = 10;
	enum class Lage : uint8_t { Leer, Ansage /* gleich geht es los */, Lauf, Frei /* geschafft, die Windsaeule steht */, Count };
	int stock = 0 /* dieses ist gebaut, 0: niemand ist drin */; Lage lage = Lage::Leer; float t = 0 /* Sekunden in dieser Lage */, pause = 0, leer = 0; int welle = 0, rest = 0 /* noch zu besiegen, samt kommender Wellen */; uint8_t versuch = 0; std::array<float, kTurmLichter> licht{1, 1, 1}; uint8_t unten = 0; /* Bit je Figur: faellt gerade */ uint32_t platten = ~0u; /* die gerade liegen, nur fuer Meldung und Kollision */ std::vector<uint8_t> reserve; /* kommt noch in dieser Welle: Art, +128 gezeichnet */
	const TurmStock& plan() const { return turmStock(std::max(1, stock)); } bool kaempft() const { return stock > 0 && lage == Lage::Lauf; } bool frei() const { return stock > 0 && lage == Lage::Frei; }
	float uhr() const { return kaempft() ? t : 0.f; }                     // fuer Platten und Boeen
	float atem() const;                                                   // so schnell kehren Lichter zurueck, je Sekunde
	int drin(const Game& g) const; int best(const Game& g, int pl) const; int einstieg(const Game& g, int pl) const; // Figuren im Turm; hoechstes geschafftes Stockwerk; gewaehlter Einstieg
	bool rein(Game& g, int pl, int nr); void hoch(Game& g), raus(Game& g, int pl), sturz(Game& g, int pl); void gefallen(Game& g, const Mob& b); // betreten, naechstes Stockwerk, gehen, zerstreut, ein Wesen des Turms ist besiegt
	float boon(int pl, Boon b) const { return pl >= 0 && pl < 8 && size_t(b) < size_t(kBoons) ? vorteil[size_t(pl)][size_t(b)] : 0.f; } // bleibende Vorteile, von Bag::boon dazugezaehlt
	void setze(Game& g, int nr);                                          // Stockwerk frisch beginnen (Tests, Werkzeuge)
	void ziel(const Game& g, int pl, bool hinauf, V3& to, float& yaw) const; // wohin Player::reise fuehrt
	void drafts(std::vector<Updraft>& out) const; void druck(Game& g, int pl, float dt); // Aufwinde; Wind und Absturz fuer Figuren, die auf diesem Rechner gehen
	void tick(Game& g, float dt); void interacts(const Game& g, int pl, const ModAdd& add) const; bool use(Game& g, int pl, const std::string& id, int arg, V3 at, bool& ok); void boxes(const Game& g, std::vector<DynBox>& out) const;
	void save(ModLines& l, bool withPlayers) const; bool read(const ModLines& l, int ver); void loaded(Game& g, bool withPlayers); void take(Turm& neu); uint64_t sig() const { return uint64_t(stock) << 8 | uint64_t(lage); }
	bool put(const Game& g, int pl, int part, std::string& out) const; bool get(Game& g, int part, const std::string& b);
private:
	void lauf(Game& g, float dt), neueWelle(Game& g), geschafft(Game& g), verloren(Game& g), lohn(Game& g, int pl, int zehner), sage(Game& g, const std::string& titel, const std::string& text) const; bool lebt(const Game& g) const; void leeren(Game& g); std::array<std::array<float, kBoons>, 8> vorteil{}; float slow = 9;
};
} // namespace aether
