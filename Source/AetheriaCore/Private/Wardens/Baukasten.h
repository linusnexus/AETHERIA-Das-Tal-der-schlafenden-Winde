// Baukasten fuer Hueter: ein Hueter ist hier ein Datensatz. Zuege: BauZuege.cpp, Koerper: BauAufrecht.cpp und BauLang.cpp, Effekte: BauFx.cpp, Kampfplatz: BauPlatz.cpp
// Nicht aus dem Baukasten: mahlgast und die fuenf Endbosse (saeumer, heimweh, velune, ormund, eldorn)
#pragma once
#include "Gestalt.h"
#include "Aether/Arena.h"

namespace aether::bau {
// ------------------------------------------------------------------ Zuege: der Schluessel eines Zugs beginnt mit seiner Art («hammer», «hammer.2»). Daran erkennen ihn Koerper und Effekte
enum class Art : uint8_t { Schwung /* Bogen */, Gegen /* Bogen zurueck, oft Folge */, Hammer /* von oben */, Stich /* gerade nach vorn */, Stampf /* Ring um ihn */, Wirbel /* dreht sich */, Ansturm /* rennt durch */, Sprung /* landet auf dem Ziel */, Salve /* Geschosse */, Regen /* Zonen unter den Spielern */, Strahl /* schwenkt */, Welle /* Ringe zum Springen */, Mauer /* nur in der Luecke sicher */, Griff /* zieht heran */, Zoegern /* haelt den Schlag zurueck */, Ruf /* grosse Geste, Abschnittszug */, Count };
inline const char* artKey(Art a) { static const char* n[] = {"schwung", "gegen", "hammer", "stich", "stampf", "wirbel", "ansturm", "sprung", "salve", "regen", "strahl", "welle", "mauer", "griff", "zoegern", "ruf"}; return n[size_t(a)]; }
inline Art artOf(const std::string& key) { const std::string k = key.substr(0, key.find('.')); for (int i = 0; i < int(Art::Count); ++i) if (k == artKey(Art(i))) return Art(i); return Art::Schwung; }
struct Zug { Art art; const char* key; /* fester Text, je Hueter einmalig */ const char* name; int ab = 1; /* Abschnitt */ float weit = 1; /* Reichweite mal Koerpermass */ float tempo = 1; /* < 1 langsamer */ float wucht = 1; int zahl = 0; /* Schlaege, Geschosse, Zonen; 0: ueblich */ const char* folge = nullptr; float kette = 0; };
struct Satz { const char* id; float h, r; /* Koerpermass in Metern */ float hp = 1; /* mal ueblich fuer Feld oder Hauptboss */ float flink = 1; Elem elem = Elem::None; bool haupt = false; float hover = 0; float arena = 0; /* 0: aus h */ const char* ruf = nullptr; /* Zeile an der Weckstelle */ std::vector<Zug> zuege; };
void ticke(Game& g, WardenFight& w, const WKit& k, float dt); /* der gemeinsame Takt, fuer Hueter mit eigenem tick */ inline float enge(const WardenFight& w) { return w.kit().arena - 1 - 5.5f * clampf(w.x[0], 0.f, 2.f); } /* Rippenmeister: so weit reicht der freie Platz noch (x[0] waechst mit dem Abschnitt) */
WKit satz(const Satz& s); // vollstaendiges, pruefbares WKit: 3 Abschnitte, Haltung, Pausen, Trefferteile. guard bleibt leer

// ------------------------------------------------------------------ Aussehen
inline V3 ton(uint32_t h) { const Col c = hex(h); return {c.r, c.g, c.b}; } // ton(0x4a3d32): Farbe aus der Malpalette, linear
enum class Wesen : uint8_t { Glut, Frost, Sturm, Flut, Dorn, Sand, Kristall, Licht, Leere, Eisen, Schall, Stroh, Count }; // formt und faerbt die Effekte
enum class Stoff : uint8_t { Knochen, Fleisch, Rinde, Eisen, Bronze, Eis, Glas, Schlacke, Stein, Tuch, Sand, Wasser, Stroh, Papier, Count };
enum class Kopf : uint8_t { Schaedel, Maske, Glocke, Helm, Krone /* leerer Kragen, darueber die Krone */, Rachen, Kapuze, Auge, Scherbe, Haube /* Blume, Trichter */, Sanduhr, Pfeifen, Count };
enum class Horn : uint8_t { Ohne, Widder, Stier, Geweih, Kranz, Einhorn, Ohren /* lange Spitzen nach hinten */, Count };
enum class Waffe : uint8_t { Klaue, Schwert, Sense, Hammer, Schere, Lanze, Kette, Stab, Schild, Sichelarm, Zange, Leer, Rippe /* Keule: Rippe mit abgerissenem Wirbel */, Beil /* Streitaxt aus einem Schulterblatt */, Count };
enum class Behang : uint8_t { Ohne, Ketten, Fetzen, Schaedel, Platten, Kristalle, Dornen, Eiszapfen, Pfeifen, Laternen, Federn, Zahnraeder, Wimpel, Count };
struct Aussehen {
	Wesen wesen = Wesen::Eisen; Stoff haut = Stoff::Fleisch, ruestung = Stoff::Eisen; V3 farbe{.3f, .3f, .3f}, zweite{.1f, .1f, .1f}, glut{1, .6f, .2f}; // linear; glut leuchtet
	Kopf kopf = Kopf::Schaedel; Horn horn = Horn::Ohne; std::array<Behang, 3> behang{}; uint32_t saat = 1;
	// aufrecht
	float fein = 1; // Rundung der Kleinteile in der Nahstufe: wer viel traegt, bleibt mit weniger unter 140000 Dreiecken
	int arme = 2; bool beine = true; /* sonst schwebt er in Fetzen */ float breit = 1, buckel = .3f, dick = 1, armlang = 1; Waffe rechts = Waffe::Klaue, links = Waffe::Klaue; int fluegel = 0; /* Paare */ bool schweif = false; float bauch = 0; /* 0..1 Kugelbauch oder Trommel */
	// lang
	int haelse = 1, laeufe = 0; /* Beinpaare 0..4 */ bool klingen = false; /* Beine sind Klingen */ int glieder = 14; bool reiter = false, stachel = false;
	// beide, spaeter dazugekommen
	int koepfe = 1; /* aufrecht: 1 oder 2 */ float kopfmass = 1; uint8_t bauchart = 0; /* 0 Kugel, 1 Trommel, 2 Maul */ uint8_t unten = 0; /* ohne Beine: 0 Fetzen, 1 Rose, 2 Wassersaeule */ float schlaff = 0; /* 0..1 hager bis duerr */ float bart = 0; /* aufrecht: Bart aus Zapfen, Laenge */
	// Kleinteile, die ihn fertig machen (BauZier.h). haar.x < 0: aus zweite
	float borsten = .5f; /* Maehne aus Straehnen 0..1.5 */ V3 haar{-1, 0, 0}; int gespickt = 4; /* Waffen, die in ihm stecken */ bool gurt = true, wickel = true, naht = true, sehnen = true; float hauer = .7f, brauen = 1; int koepfeAmGurt = 3; float zone = 1; /* wie weit die Glut reicht */ void (*eigen)(struct Zier&) = nullptr; /* was nur er hat, je Stufe gerufen */
	float leben = 1; /* was um ihn lebt: BauLeben.cpp */
};
std::unique_ptr<WardenLook> aufrecht(int i, const Aussehen& a);
std::unique_ptr<WardenLook> lang(int i, const Aussehen& a);

// ------------------------------------------------------------------ Effekte, von beiden Koerpern gerufen. Alles in Weltmass; klinge: Weg der Waffe in diesem Bild
struct Spur { V3 griff, spitze; bool da = false; };
void fxZug(StageCtx& c, const WardenFight& w, const Aussehen& a, Art art, const std::array<Spur, 4>& klinge); // je Bild waehrend eines Zugs: Ausholen, Schlag, Ausklang
void fxEreignis(StageCtx& c, const WardenFight& w, const Aussehen& a, const std::string& was, const std::string& zug, int treffer, const GameEvent& e);
void fxDauer(StageCtx& c, const WardenFight& w, const Aussehen& a, V3 kern, float mass);                       // Hauch, Funken, Kernlicht, Geschosse, Zonenboden

struct Lebt { V3 kern, ruecken, maul, vorn{1, 0, 0}; float offen = 0; std::vector<V3> augen, haende, fuesse, hoch /* Hoerner, Schultern, Kamine */; float glut = 0; };
void fxLeben(StageCtx& c, const WardenFight& w, const Aussehen& a, const Lebt& l); // je Bild, auch im Stand: Atem, Augenglut, was von ihm faellt und steigt, Spuren am Boden

// ------------------------------------------------------------------ Kampfplatz: ebener Kreis, Wahrzeichen am Rand, Mitte, Zugang. In <Name>Platz.cpp aus <id>Arena und <id>Platz gerufen
enum class Ort : uint8_t { Wrack, Tempel, Steppe, Acker, Teich, Garten, Rosen, Pass, Gipfel, See, Theater, Gletscher, Glutsee, Kapelle, Krater, Uhr, Oase, Stunden, Gewitter, Kathedrale, Sterne, Kristall, Thron, Spiegel, Leere, Speicher, Magen, Werkstatt, Streichsaal, Tintenmeer, Steingarten, Mondkrater, Count };
bool platz(ArenaDef& a, const char* id, Ort o); void platzBau(World& w, const char* id, Ort o);
} // namespace aether::bau
