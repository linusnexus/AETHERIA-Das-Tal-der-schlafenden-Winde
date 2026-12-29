// Sternsamen: sieben summende Samen auf den Inseln von Elysara, sieben Beete der alten Gaertner im Tal.
// Wer pflanzt und drei Naechte vorsingt, bekommt eine Sternblume: Licht gegen Nachtwesen und ein sanfter Aufwind.
// Regeln in Samen.cpp, Beete und Tafeln in SamenGeo.cpp, Samen, Wachsen, Licht und Klang in SamenBuehne.cpp.
#pragma once
#include "Aether/Math.h"
#include "Aether/Modul.h"
#include "Aether/Skin.h"

namespace aether {
struct World; struct Kit; struct Updraft; struct Facts; struct Annex; struct Geo;
constexpr int kSterne = 7;
struct SternDef { // Samen i, seine Tafel und die Blume, die daraus wird. Beet i ist das, von dem Tafel i erzaehlt; pflanzen darf man ueberall
	const char* name; V2 insel; int isle; float tafelW; /* Richtung vom Samen zur Tafel */ V2 beet; const char* ort; /* «am Tosbecken» */ const char* tafel; const char* text; /* Naturbuch */ uint32_t blatt, rand, kern; /* Farben: Blatt innen, Blattrand, Herz */
};
AETHERIACORE_API const SternDef& sternDef(int i);
constexpr float kBeetR = 1.75f;       // Erde im Ring
constexpr float kBeetFrei = 3.4f;     // so weit waechst nichts anderes
constexpr float kSternHoch = 4.7f;    // so hoch steht die offene Blume
constexpr float kSternSchutz = 15.f;  // Halbmesser ihres Lichts, Nachtwesen bleiben auf .85 davon fern
constexpr float kSternWind = 24.f;    // so hoch traegt sie
constexpr float kWelle = 2.8f;        // Dauer einer Welle beim Vorsingen
constexpr float kWelleAuf = 1.5f;     // so lange schwillt sie an: dann singen, danach Luft holen
constexpr int kVerse = 5;             // so viele Wellen reichen, wenn man den Takt haelt; ohne Takt doppelt so viele
AETHERIACORE_API V3 samenP(int i); AETHERIACORE_API V3 tafelP(int i); AETHERIACORE_API V3 beetP(const World& w, int b);
AETHERIACORE_API bool beetSite(float x, float y, float m); AETHERIACORE_API bool samenSite(float x, float y, float m); // im Tal, auf den Inseln
AETHERIACORE_API int beetSamen(const Facts& f, int b);     // welcher Samen darin liegt, -1: leer
AETHERIACORE_API float beetWuchs(const Facts& f, int b);   // 0 eben gelegt, 1 Keim, 2 Knospe, 3 offene Blume
AETHERIACORE_API int samenBeet(const Facts& f, int i);     // wo Samen i steht, -1: nirgends
AETHERIACORE_API bool samenDabei(const Facts& f, int i);   // aufgehoben und noch nicht gepflanzt; alle tragen gemeinsam
AETHERIACORE_API int sternBlumen(const Facts& f);          // offene Blumen
bool beetVerbaut(const std::vector<Annex>& a, int b, const World& w); // alte Staende: ein Anbau steht darauf
void samenDrafts(const Facts& f, const World& w, std::vector<Updraft>& out);
void buildSamen(World& w);                                                                  // Tafeln, und auf den Beeten waechst kein Gras
void samenWorks(World& w, const Facts& f, const std::vector<Annex>& a, Kit& k);             // Ring, Erde, Stengel, Licht
struct Samenlied { float t = 0; float da = 9; float auf = 0; float ab = 0; int verse = 0; float zeig = 0; }; // Fortschritt 0..1, seit wann niemand singt, gesungener Teil der Welle, Pause davor
struct AETHERIACORE_API Samen : Modul {
	static constexpr const char* key = "samen"; static constexpr float hz = 8;
	float uhr = 0; Samenlied lied[kSterne];    // laufende Welle; nichts davon gehoert in den Spielstand
	void init(Game& g); void tick(Game& g, float dt); void hours(Game& g, float dh, bool skip); void interacts(const Game& g, int pl, const ModAdd& add) const; bool use(Game& g, int pl, const std::string& id, int arg, V3 at, bool& ok);
	bool hold(Game& g, int pl, const std::string& id, float dt); float heldShare(const Game& g, const std::string& id) const; uint64_t built(const Facts& f) const;
	bool put(const Game& g, int pl, int part, std::string& out) const; bool get(Game& g, int part, const std::string& b); void take(Samen&) {}
	static int nacht(const Game& g);                                        // laufende Nummer der Nacht, am Tag die der letzten
	const char* stumm(const Game& g, int b) const;                          // warum man hier jetzt nicht singt, nullptr: es geht
	float welle() const { return uhr < kWelleAuf ? .5f - .5f * std::cos(uhr / kWelleAuf * kPi) : .5f + .5f * std::cos((uhr - kWelleAuf) / (kWelle - kWelleAuf) * kPi); } // 0..1
private:
	float sucht = 0; void auf(Game& g, int b); void satt(Game& g, int b);
};
// Gestalt, SamenGeo.cpp
AETHERIACORE_API V2 sternPunkt(int beet);                                                   // Lage der Beete auf der geritzten Karte, Meter um ihre Mitte
AETHERIACORE_API float sternNeig(int i);                                                    // Achse der Bluete unter der Waagrechten
void sternBlumeGeo(int i, Geo& g, int fein); void sternSamenGeo(int i, Geo& g);             // fein: 0 nah, 1, 2 fern
AETHERIACORE_API std::shared_ptr<const PropMesh> sternBlume(int i); AETHERIACORE_API std::shared_ptr<const PropMesh> sternSamen(int i);
AETHERIACORE_API Xf sternLage(const World& w, int b); AETHERIACORE_API V3 sternKopf(const World& w, int b, float wuchs); // so steht die Blume im Beet; Mitte der Bluete in Ruhe
AETHERIACORE_API V3 tafelStern(int i, int q);                                               // Stern q auf Tafel i
} // namespace aether
