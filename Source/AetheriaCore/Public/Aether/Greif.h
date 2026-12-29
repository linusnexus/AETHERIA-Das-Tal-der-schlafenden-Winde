// Der Sonnengreif: ein Horst auf der Daemmerinsel, drei Schritte bis zur Freundschaft, danach ein Reittier fuer die offene Welt.
// Regeln hier und in Greif.cpp, die Bewegung unter dem Reiter in Ritt.cpp (Move::Ride), die Gestalt in GreifGeo.cpp.
#pragma once
#include "Aether/Fauna.h"
#include "Aether/Math.h"
#include "Aether/Modul.h"

namespace aether {
struct Fahrt; struct Mover; struct MoveInput; struct World; struct Kit; struct Player;

// ------------------------------------------------------------------ Orte
constexpr V2 kHorstAt{249.f, -62.f}, kHorstFeder{312.f, 251.f}; // Horst auf der Daemmerinsel, verlorene Feder im Abendgarten
constexpr float kHorstR = 3.4f;                                 // Halbmesser des Horsts innen
AETHERIACORE_API V3 horstP(); AETHERIACORE_API V3 federP();     // Boden im Horst, Fundort der Feder
AETHERIACORE_API bool horstSite(float x, float y, float m);     // hier waechst nichts
void buildHorst(World& w); void federGeo(Kit& k); void federGeoAt(Kit& k, const Xf& at, float l, uint32_t seed); // Spitze nach +X, l Meter lang

// ------------------------------------------------------------------ Masse des Reitens, von Regeln und Bild geteilt
constexpr V3 kSattel{-.12f, 0, 2.02f};      // Sitzflaeche gegen den Fusspunkt des Greifs
constexpr float kReitR = .85f;              // so breit stoesst er an
constexpr float kReitTrab = 6.4f, kReitLauf = 12.f, kReitFlug = 16.f, kReitEile = 25.f, kReitSturz = 38.f;
constexpr float kReitDach = 560.f;          // hoeher steigt er nicht: darueber beginnt das Sturmreich
constexpr float kWildLen = 21.f;            // erster Ritt: so lange muss man oben bleiben
AETHERIACORE_API V3 wildBahn(float t);      // Bahn des ersten Ritts, beginnt und endet im Horst
AETHERIACORE_API float wildWurf(float t);   // so stark wirft er zur Seite, > 0 nach rechts. Dagegenhalten heisst: in die andere Richtung lenken

// ------------------------------------------------------------------ Verhalten
enum class GrSt : uint8_t { Horst /* steht im Horst */, Flucht /* kreist darueber */, Ruf /* fliegt zu jemandem */, Wartet, Getragen, Heim /* fliegt davon */, Count };
constexpr float kScheu = 21.f, kScheuNah = 16.f, kHandNah = 3.7f; // Fluchtabstand; ab hier zaehlt, wie man sich naehert; so nah darf die Hand hin
struct AETHERIACORE_API Greif : Modul {
	static constexpr const char* key = "greif"; static constexpr float hz = 12;
	GrSt st = GrSt::Horst; V3 p, v; float yaw = 1.2f, bank = 0, pitch = 0, t = 0; bool luft = false; // Lage, solange ihn niemand reitet
	float flug = 0;                    // Fluegelschlag 0 gleitet .. 1 schlaegt voll
	float trau = 0, starr = 0;         // Vertrauen 0..1; starr > 0: er hebt den Kopf und lauscht, dann heisst es stillstehen
	float kraft = 1;                   // Ausdauer, beim Reiten rechnet sie der Mover des Reiters
	int who = -1, ruf = -1, hinten = -1; // Reiter; wer gerufen hat; wer im Koop hinter dem Reiter sitzt
	const char* sagen = nullptr;       // Hinweis fuer den eigenen Reiter, die Sitzung zeigt und loescht ihn
	void init(Game& g); void tick(Game& g, float dt); void interacts(const Game& g, int pl, const ModAdd& add) const; bool use(Game& g, int pl, const std::string& id, int arg, V3 at, bool& ok);
	bool order(Game& g, int pl, const std::string& cmd, int n, V3 at, float y); void feel(Game& g, const GameEvent& e, int local); void loaded(Game& g, bool withPlayers);
	bool put(const Game& g, int pl, int part, std::string& out) const; bool get(Game& g, int part, const std::string& b); void take(Greif&) {} // ein Abbild laesst ihn in Ruhe, die Lage kommt mit put
	// Fuer den Rechner, auf dem der Reiter sitzt
	const char* rufen(Game& g, int pl);                         // Taste: rufen, absitzen oder der Grund, warum gerade nicht. nullptr: geschehen
	bool absitzen(Game& g, int pl);
	void trag(const Game& g, const Fahrt& a, const Fahrt& b);   // wartet er auf dem Himmelswal, faehrt er mit; wer dort landet, zielt mit
	void grenzen(Game& g, int pl, V3 from, float dt);           // nach jedem Schritt: zu Fuss um seinen Leib herum; im Sattel Sturm, Kampfplaetze, Fels, Dach
	void mitreiter(Game& g, float dt);                          // nach allen Schritten: wer hinten sitzt, sitzt genau da, wo der Greif ist
	// Auskunft
	static bool zahm(const Game& g); int stufe(const Game& g) const; /* 0 scheu, 1 Feder in der Hand, 2 im Horst zurueck, 3 beruehrt, 4 zahm */
	bool sichtbar(const Game& g) const; const char* zuFuss(const Game& g, V3 p) const; /* warum er hier nicht hinkommt, nullptr: er kommt */ bool platz(const Game& g, V3 um, float yaw, V3& at) const;
	struct Lage { V3 p, v; float yaw = 0, bank = 0, pitch = 0, flug = 0; bool luft = false; int reiter = -1; float wild = -1, bal = 0; }; Lage lage(const Game& g) const; // wo er gerade ist, geritten oder nicht
private:
	V3 ziel; float aufT = 0, mitT = 0, sagT = 0, dachT = 0, ruhe = 0, scharr = 3; bool sass = false, sassH = false; Rng rng{4711};
	bool mit = false; V3 mitR, mitW; // steht auf bewegtem Land: Ruhelage und ihr Ort
	V3 np, nv; bool nmit = false; float nyaw = 0, alter = 99; bool neu = false; // Gast: letzte Meldung
	void set(GrSt s) { if (st != s) { st = s; t = 0; } }
	void auf(Game& g, int pl); void flieg(V3 to, float tempo, float dt, bool landen); void horst(Game& g, float dt);
};

// ------------------------------------------------------------------ Gestalt (GreifBau.h), Lichtstaub und Klang (VfxGreif.cpp)
struct GreifSicht { // geglaettete Haltung, fuehrt Show
	FaunaView w; Greif::Lage l; float luft = 0, falt = 1, schlag = 0 /* Takt der Fluegel */, kraft = 0, sturz = 0, brems = 0, putz = 0, dreh = 0, glanz = 0, neig = 0, bug = 0, ruhe = 0, hoch = 9 /* ueber dem Boden */; bool band = false, fresh = true;
	AETHERIACORE_API void step(const Greif::Lage& q, float hoehe, bool still, float dt);
};
struct GreifKoerper { Xf sitz, hinten; V3 griff[2], spitze[2], kopf; }; // Sattel, zweiter Sitz, zwei Griffe im Kamm, Fluegelspitzen
AETHERIACORE_API void greifShape(const GreifSicht& s, float time, V3 look, const GroundFn& ground, float far, Geo* out, BodyCall* body, GreifKoerper& k); // out: alter Zeichner, body: Buehne. Beide duerfen fehlen, k ist immer da
constexpr float kGreifMass = 2.5f;
} // namespace aether
