// Uebungsgrube der Orks: vier Leute aus dem Dorf treten mit echten Waffenzuegen gegen die eigene Figur an, um Lohn. Niemand stirbt: wer liegt, dem hilft man auf.
// Der Gegner ist der Dorfbewohner selbst. Waehrend des Kampfs ruht sein Tagesplan (haelt), sein Koerper laeuft weiter ueber den Mover, seine Zuege stehen in FightState wie bei einer Figur.
// Fakten: grube.sieg (Zahl der besiegten Raenge, 0..4), grube.wahl (Gegner + 1), grube.tag.<n> (Spieltag + 1 des letzten vollen Lohns), grube.kaempfe
// Meldungen (EvKind::Effect): grube.gong, grube.ausholen (k: Gegner), grube.schwung (b: schwer), grube.wehrt, grube.wankt, grube.sieg, grube.niederlage, grube.ring (k: wievielter)
#pragma once
#include "Aether/Combat.h"
#include "Aether/Modul.h"

namespace aether {
struct Npc; struct Geo;
struct GrubeGegner {
	const char *wer, *rang; Arm arm; float leben /* in Hieben der alten Klinge */, biss /* Lichter je Schlag */, tempo /* Faktor auf seine Zuege */, pause /* Sekunden zwischen zwei Folgen */, wehr /* so oft hebt er die Deckung, 0..1 */; int ueber /* Stufen ueber der Figur */; float wert; /* Lohn in gewoehnlichen Gegnern */
	const char *auftritt, *sieg /* sagt er, wenn du gewinnst */, *niederlage, *rat;
};
constexpr int kGrubeGegner = 4; constexpr float kGrubeR = 6.2f; constexpr int kGrubeFoe = 100; // Platz in Foe::idx, die Puppen darunter gehoeren dem Uebungsplatz
AETHERIACORE_API const GrubeGegner& grubeGegner(int i);
struct GrubeOrt { bool da = false; V3 mitte, gang, vor, gong, wahl; float yaw = 0; }; AETHERIACORE_API const GrubeOrt& grubeOrt(); // da: das Dorf steht
struct AETHERIACORE_API Grube : Modul {
	static constexpr const char* key = "grube"; static constexpr float hz = 12;
	enum St : uint8_t { Ruhe, Auftritt, Kampf, Sieg, Niederlage };
	St st = Ruhe; int gegner = 0, pl = -1 /* wer gefordert hat */; uint32_t mit = 0 /* Bit je Figur in der Grube */; float t = 0, hp = 0, voll = 1, wank = 0, wehrt = 0, pause = 0, haltung = 0, aus = 0 /* so lange meldet der Gastgeber noch, dass die Grube ruht */; int stufe = 0; FightState zug; uint32_t traf = 0;
	int waehlbar(const Facts& f) const; int gewaehlt(const Facts& f) const; const char* warum(const Game& g, int pl) const; // nullptr: der Kampf kann beginnen
	bool haelt(const std::string& npc) const; const FightState* kampf(const std::string& npc, Arm& a) const; // fuer Tagesplan und Zeichner
	bool beginne(Game& g, int pl); float funken(const Game& g, int i, int stufe) const; /* heute zu holen */
	void tick(Game& g, float dt); void interacts(const Game& g, int pl, const ModAdd& add) const; bool use(Game& g, int pl, const std::string& id, int arg, V3 at, bool& ok); void foes(const Game& g, std::vector<Foe>& out) const; float soft(const Foe& t) const; bool struck(Game& g, const Foe& t, const Hit& h, float dmg);
	void take(Grube&) {} void loaded(Game& g, bool withPlayers); bool put(const Game& g, int pl, int part, std::string& out) const; bool get(Game& g, int part, const std::string& b); void silent(Game& g);
private:
	Rng rng{5150}; std::vector<Blow> folge; void ende(Game& g, bool sieg); void frei(Game& g); void fuehre(Game& g, Npc& n, float dt); void schlag(Game& g, Npc& n); int ziel(const Game& g, V3 p) const;
};
AETHERIACORE_API void grubeGeo(const Game& g, V3 eye, Geo& out); // Ringe am Knochenbogen, einer je besiegtem Rang (GrubeGeo.cpp)
} // namespace aether
