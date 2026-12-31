// Risse: Raeume, die der Schnitt aus der Welt gerissen hat, lose aneinandergeheftet. Jeder Lauf ist aus einer Saat gewuerfelt: gleiche Saat und Stufe geben denselben Riss, bei allen und nach dem Laden.
// Draussen steht der Nahtrahmen (RissTor.cpp) an der Weststrasse, innen liegt der Ort Fern::Riss: gebaut beim Betreten (RissBau.cpp, RissStuben.cpp), freigegeben beim Verlassen. Regeln: Riss.cpp.
// Ablauf: Anker (Ankunft) -> vier bis sieben Raeume, jeder haelt den naechsten Steg zurueck, bis er leer ist -> Halle mit einem Waechter. Drei Faeden halten einen: wer zerstreut wird, verliert einen und beginnt den Raum neu.
// Die Stufe waehlt man frei am Rahmen, nach oben ohne Ende: ueber kRissDeckel wachsen Leben und Biss weiter, die Stufe im Vergleich zur Figur bleibt stehen.
// Fakten: p.<id>.riss hoechste geschlossene Stufe, p.<id>.riss.zahl wie viele, ort.riss entdeckt.
// Meldungen (EvKind::Effect): riss.steg «Raum» (ein Steg naeht sich), riss.welle «Nummer», riss.erscheint «Art», riss.frei «Raum», riss.knall (Nachhall trifft), riss.glimmt (Nachhall kommt), riss.teilt (geteiltes Leben), riss.sturz «Figur», riss.zu (geschlossen), riss.tiefer, riss.kurbel «Stufe»
#pragma once
#include "Aether/Fern.h"
#include "Aether/Modul.h"
#include <memory>

namespace aether {
struct World; struct Kit; struct Mob; struct Geo; struct RegionAir;
enum class RissTeil : uint8_t { Anker, Stube /* halbe Bauernstube */, Hain /* Wurzeln */, Kristall, Buecher, Schmelze, Eis, Uhrwerk, Drachen /* gestrandete Drachen */, Knochen, Zisterne, Halle /* Waechter */, Count };
enum class RissAuftrag : uint8_t { Ruhe, Wellen, Gezeichnet /* ein Grosser mit Gefolge */, Schatz /* Truhe, dann der Hinterhalt */, Waechter, Count };
enum RissRegel : uint8_t { kRissDunkel = 1, kRissGeteilt = 2 /* Treffer verteilen sich auf alle */, kRissFlink = 4, kRissZehrend = 8 /* kein Licht kehrt zurueck, nur Gefallene geben welches */, kRissNachhall = 16 /* wer faellt, platzt nach */, kRissGlas = 32 /* beide Seiten zerbrechlich */ }; constexpr int kRissRegeln = 6;
AETHERIACORE_API const char* rissRegelName(int i); AETHERIACORE_API const char* rissRegelRat(int i); AETHERIACORE_API const char* rissTeilName(RissTeil t); AETHERIACORE_API std::string rissRegelText(uint8_t regeln); // «Dunkelheit, Nachhall»

constexpr V3 kRissMid{640.f, 1000.f, 1000.f}; constexpr int kRissDeckel = 100, kRissFaeden = 3, kRissToene = 4; constexpr float kRissHalle = 27.f, kRissFeld = 22.5f; // Halbmesser der Halle, Kampfkreis des Waechters
struct RissRaum { RissTeil teil = RissTeil::Anker; RissAuftrag auf = RissAuftrag::Ruhe; V3 p; float r = 14 /* Halbmesser */, rein = kPi, raus = 0; /* Richtung zum vorigen und zum naechsten Steg */ int wellen = 0, punkte = 0; float lohn = 0; /* in gewoehnlichen Gegnern */ uint32_t saat = 1; };
struct RissPlan { uint32_t saat = 1; int stufe = 1; uint8_t regeln = 0; int ton = 0, waechter = 0; /* Nummer unter den Waechtern des Turms */ std::vector<RissRaum> raum; int schritte() const { return int(raum.size()) - 1; } bool regel(RissRegel r) const { return regeln & r; } int gegner() const { return std::min(stufe, kRissDeckel); } float kraft() const; /* Leben und Biss ueber dem Deckel */ int beute() const { return std::min(stufe, 130); } };
AETHERIACORE_API std::shared_ptr<const RissPlan> rissPlan(uint32_t saat, int stufe); AETHERIACORE_API uint32_t rissSaat(uint32_t welt, uint32_t faden); // der wievielte Riss dieser Welt
AETHERIACORE_API float rissRand(const RissRaum& r, float a);   // so weit reicht der Boden in Richtung a
AETHERIACORE_API void rissSteg(const RissPlan& P, int i, V3& a, V3& b); // Steg von Raum i - 1 zu Raum i
AETHERIACORE_API int rissRaumBei(const RissPlan& P, V3 p, float saum = 0); // Raum, ueber dessen Boden p liegt, -1 keiner
struct RissTon { Col zen, hor, sun; float haze, mist; Col mistC; float sat, stars; Col naht, zweit; /* Licht der Naht und Gegenfarbe */ }; AETHERIACORE_API const RissTon& rissTon(int k);

// ------------------------------------------------------------------ aussen: der Nahtrahmen
constexpr V2 kRissOrt{-268.f, 29.f}; constexpr float kRissPlatz = 9.5f; // flache Wiese an der Strasse zur Versunkenen Kueste, noch vor dem Tor
AETHERIACORE_API V3 rissFuss(); AETHERIACORE_API float rissTorYaw(); AETHERIACORE_API V3 rissKurbel(int k); // Mitte der Schwelle, Blick aus dem Rahmen zur Strasse, die beiden Spindeln (0 flacher, 1 tiefer)
AETHERIACORE_API V3 rissSchiff(); // das Webschiff auf seinem Block: sucht einen anderen Riss
AETHERIACORE_API bool rissSite(float x, float y, float m); void buildRiss(World& w); AETHERIACORE_API void rissGeo(const struct Game& g, V3 eye, Geo& out); // was sich bewegt: Stege, der Spalt, Spindeln

struct AETHERIACORE_API Riss : Modul {
	static constexpr const char* key = "riss"; static constexpr float hz = 10; enum class Lage : uint8_t { Leer, Lauf, Frei /* der Waechter ist gefallen */, Count };
	uint32_t faden = 1; int stufe = 0; // Nummer des wartenden Risses, gewaehlte Stufe (0: die eigene)
	Lage lage = Lage::Leer; int raum = 0; /* hoechster offener Raum */ bool kampf = false; int faeden = kRissFaeden, welle = 0, rest = 0; float t = 0 /* ganzer Lauf */, offen = 9 /* seit der letzte Steg entstand */, pause = 0, leer = 0; uint8_t versuch = 0, unten = 0; std::vector<uint8_t> reserve; uint32_t saat = 1; int jetzt = 1; /* der laufende Riss */
	struct Knall { V3 p; float t; }; std::vector<Knall> knalle;
	const RissPlan& plan() const; int bauNr() const; /* Nummer dessen, was gebaut sein muss, 0: nichts */ bool da() const { return lage != Lage::Leer; } bool frei() const { return lage == Lage::Frei; }
	bool regelAn(RissRegel r) const { return da() && plan().regel(r); } float atem() const; int drin(const Game& g) const; int best(const Game& g, int pl) const; int hoechste(const Game& g, int pl) const; int wahl(const Game& g, int pl) const; // Atem der Lichter; geschlossene Stufe; waehlbar bis; gewaehlt
	std::shared_ptr<const RissPlan> wartend(const Game& g, int pl) const; // was hinter dem Rahmen liegt
	void setze(Game& g, uint32_t saat, int stufe); bool rein(Game& g, int pl); void raus(Game& g, int pl), sturz(Game& g, int pl), gefallen(Game& g, const Mob& b), getroffen(Game& g, Mob& b, float k), tiefer(Game& g), halten(Mob& b) const; void ziel(const Game& g, int pl, bool hinein, V3& to, float& yaw) const;
	void druck(Game& g, int pl, float dt); void tick(Game& g, float dt); void interacts(const Game& g, int pl, const ModAdd& add) const; bool use(Game& g, int pl, const std::string& id, int arg, V3 at, bool& ok); void boxes(const Game& g, std::vector<DynBox>& out) const;
	void save(ModLines& l, bool withPlayers) const; bool read(const ModLines& l, int ver); void loaded(Game& g, bool withPlayers); void take(Riss& neu); uint64_t sig() const { return uint64_t(faden) << 24 ^ uint64_t(stufe) << 12 ^ uint64_t(raum) << 4 ^ uint64_t(lage) ^ uint64_t(faeden) << 8; }
	bool put(const Game& g, int pl, int part, std::string& out) const; bool get(Game& g, int part, const std::string& b);
private:
	void lauf(Game& g, float dt), neueWelle(Game& g), raumFrei(Game& g), geschlossen(Game& g), leeren(Game& g), sage(Game& g, const std::string& titel, const std::string& text) const; bool teilt = false; mutable std::shared_ptr<const RissPlan> halt;
};
} // namespace aether
