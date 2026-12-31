// Schatzkarten: ein gezeichneter Ausschnitt der Gegend mit einem Kreuz. Kein Kompass, keine Nadel: den Ort erkennt man selbst.
// Karten liegen bei Beute und in den Laeden. Am Kreuz graebt man (Taste halten), die Truhe hebt sich, manchmal wachen Waechter auf.
// Grosse Schaetze in fernen Gebieten haben eine Karte aus vier Fetzen. Was in den Truhen liegt, kommt in die Sammlung und gibt kleine dauerhafte Vorteile.
// Karten gehoeren der Gruppe: jeder sieht sie, jeder darf graben, jeder in der Naehe bekommt Lohn.
// Fakten: schatz.fund.<id> in der Sammlung, schatz.zahl gehobene Truhen, schatz.topf wie nah die naechste Karte ist
// Befehle (Ord::Mod «schatz.…»): weg n (Karte wegwerfen)
#pragma once
#include "Aether/Items.h"
#include "Aether/Region.h"

namespace aether {
constexpr int kSchatzPlatz = 3, kFetzen = 4; // so viele einfache Karten traegt man, grosse zaehlen nicht dazu
constexpr float kGrabZeit = 6.8f, kStichZeit = 1.7f, kGrabWeit = 2.5f, kTruheHebt = 2.4f, kTruheAuf = 1.1f, kTruheBleibt = 14.f, kSpurSicht = 45.f; // Sekunden und Meter

// ------------------------------------------------------------------ Sammlung
struct FundDef { const char* id; int region; const char* name; const char* text; bool gross = false; Boon b = Boon::Might; float k = 0; /* nur grosse: eigener Vorteil */ };
struct SatzDef { int region; const char* name; Boon b; float k; };        // alle drei Funde eines Gebiets
AETHERIACORE_API const std::vector<FundDef>& funde(); AETHERIACORE_API const std::vector<SatzDef>& fundSaetze(); AETHERIACORE_API int fundNo(const std::string& id);
AETHERIACORE_API bool fundDa(const Facts& f, int fund); AETHERIACORE_API bool satzVoll(const Facts& f, int satz); AETHERIACORE_API float schatzBoon(const Facts& f, Boon b);

// ------------------------------------------------------------------ Karten
enum class Truhe : uint8_t { Tief /* noch vergraben */, Wacht /* oben, aber bewacht */, Frei, Offen };
struct Schatzkarte {
	int id = 0, region = 0, stufe = 1; bool gross = false; uint8_t hat = 15; /* Fetzen */ uint32_t saat = 1; V3 p; Truhe stand = Truhe::Tief; float grab = 0 /* 0..1 */; int fund = -1; /* erst beim Oeffnen */
	float t = 0 /* seit dem letzten Wechsel */, eifer = 0 /* gerade wird gegraben */, wild = 0; bool gerufen = false; // laeuft nur, steht nicht im Spielstand
	bool ganz() const { return !gross || hat == 15; } bool waechter() const { return gross || saat % 100 < 38; }
};
struct Rolle { Schatzkarte k; V3 at; float t = 0; }; // Karte, die am Boden liegt
AETHERIACORE_API bool schatzOrt(const Game& g, int region, uint32_t saat, V3& p); // ebener, trockener, freier Fleck unweit eines Wegs, an dem es etwas zu erkennen gibt
AETHERIACORE_API float schatzWert(bool gross); AETHERIACORE_API double schatzFunken(const Schatzkarte& k); AETHERIACORE_API std::string schatzTitel(const Schatzkarte& k); AETHERIACORE_API const char* schatzVers(const Schatzkarte& k); // Rueckseite: in welchem Gebiet man suchen soll, ohne es zu nennen

// Das gezeichnete Blatt: Masse in Anteilen der halben Blattbreite, u nach rechts, v nach unten, beide -1..1. Gedreht wird schon hier, nord ist die Richtung der Nadel
struct Blattzeichen { enum Art : uint8_t { Nadel, Laub, Busch, Fels, Haus, Rast, Kampf, Lager, Riss, Tor, Mal, Turm }; Art art = Nadel; V2 p; float s = .05f, dreh = 0; };
struct Blattweg { std::vector<V2> pts; float w = 1; bool bach = false; };
struct Schatzblatt { float r = 80 /* halbe Breite in Metern */, nord = 0, schritt = 4 /* Hoehe zwischen zwei Linien */; V2 kreuz; int n = 0; std::vector<float> h; std::vector<uint8_t> nass; std::vector<Blattweg> wege; std::vector<Blattzeichen> zeichen; };
AETHERIACORE_API Schatzblatt schatzBlatt(const Game& g, const Schatzkarte& k);

// ------------------------------------------------------------------ Modul
struct AETHERIACORE_API Schaetze : Modul {
	static constexpr const char* key = "schatz"; static constexpr float hz = 8;
	std::vector<Schatzkarte> alle; std::vector<Rolle> rollen; int naechste = 1; float sucht = 0; Rng wurf{4711};
	Schatzkarte* find(int id); const Schatzkarte* find(int id) const { return const_cast<Schaetze*>(this)->find(id); } int klein() const; // getragene und liegende einfache Karten
	Schatzkarte zeichne(Game& g, int region, int stufe, bool gross); // neue Karte, noch nirgends
	void fund(Game& g, const Spoils& s); void lege(Game& g, Schatzkarte k, V3 at); void nimm(Game& g, Schatzkarte k, int pl); bool kauf(Game& g, int pl, V3 laden, int stufe); /* false: kein Platz */ // Beute wuerfelt, Karte faellt, Karte wird aufgehoben
	void tick(Game& g, float dt); void interacts(const Game& g, int pl, const ModAdd& add) const; bool use(Game& g, int pl, const std::string& id, int arg, V3 at, bool& ok); bool hold(Game& g, int pl, const std::string& id, float dt); float heldShare(const Game& g, const std::string& id) const; void boxes(const Game& g, std::vector<DynBox>& out) const; bool order(Game& g, int pl, const std::string& c, int n, V3 p, float yaw);
	void save(ModLines& l, bool withPlayers) const; bool read(const ModLines& l, int v); uint64_t sig() const; void take(Schaetze& neu); void loaded(Game& g, bool); bool put(const Game& g, int pl, int part, std::string& out) const; bool get(Game& g, int part, const std::string& b);
private:
	void hoch(Game& g, Schatzkarte& k); void ruf(Game& g, Schatzkarte& k); void auf(Game& g, Schatzkarte& k, int pl);
};
void schatzGeo(const Game& g, V3 eye, float time, Geo& out); // SchatzGeo.cpp: Fleck, Erdhaufen, Truhe, Kartenrollen
constexpr float kGriffUnten = .70f, kGriffOben = 1.20f; Xf spatenLage(V3 fuss, float yaw, float u, float gr); void spatenGeo(Geo& out, const Xf& x, float gr); // ein Stich u 0..1, Griffe entlang +Z
AETHERIACORE_API float truheHub(const Schatzkarte& k); AETHERIACORE_API float truheDeckel(const Schatzkarte& k); // 0..1
} // namespace aether
