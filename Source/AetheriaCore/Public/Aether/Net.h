// Gemeinsames Spiel zu viert. Der Gastgeber rechnet die Welt; jeder Gast bewegt seine eigene Figur sofort selbst.
// Hier steht nur das Protokoll. Den Transport (Unreal-RPC, Testnetz) reicht das Programm als send/receive durch.
#pragma once
#include "Aether/Game.h"
#include <functional>

namespace aether {

struct Session;
constexpr int kNetVersion = 26 /* 14: Nachtwesen der Gebiete, Art und Stufe im Nachtpaket; 15: Aussehen und Kleider der Figur; 16: der Sonnengreif, Reiten in der Meldung der Figur; 17: Mitfahren auf dem Himmelswal in Ruhelage; 18: zweiter Sitz auf dem Greif; 19: Sternsamen im Abgleich; 20: Turm der Winde (ein Byte mehr je Wesen des Turms, ein Modul mehr) und Kopfgelder (Gesuchte und ihre Zuege im Nachtpaket); 21: sechs Waffenarten mehr: eine aeltere Fassung kennt ihre Zuege und Kennungen nicht und zeigte den Mitspieler mit leeren Haenden; 22: Elfen, Orks und Zwerge im Text der Figur, neun Vorlagen, Gaben der Voelker beim Laufen; 23: Gerippe, Tintenarchiv und Mondgarten: neun Wesen mehr (das sechste Bit ihrer Art steht oben im Mal), ein Modul, sechs Hueter und ihre Waffen mehr; 24: Angeln und Kochen, ein Modul mehr; 25: Risse: ein Modul mehr, die Stufe eines Waechters im Hueterpaket; 26: Schatzkarten: ein Modul mehr, Waechter der Truhen im Nachtpaket (Mal 64), Fortschritt beim Graben */, kNetPlayers = 4;
constexpr size_t kNetReliable = 1500, kNetFast = 1000; // groesste Pakete: gesichert (wird geteilt) und schnell (darf verloren gehen)

// Zuletzt gehoerter Zustand einer entfernten Figur und sein weicher Nachlauf
struct Ghosted { V3 p, v, sv; float yaw = 0, age = 1e3f; double off = 0; bool fresh = false, mit = false, war = false; /* mit: p, v und yaw gelten in der Ruhelage des bewegten Landes (Fahrt.h); war: wie es beim letzten Folgen stand */ }; // p, v: gemeldet; sv: gezeigte Geschwindigkeit; off: mittlerer Uhrenunterschied

struct AETHERIACORE_API Net {
	enum Role : uint8_t { Solo, Host, Guest }; Role role = Solo;
	std::function<void(int peer, const std::string& bytes, bool reliable)> send; // peer: Verbindungsnummer; beim Gast ist 0 der Gastgeber
	bool ready = false;                       // Gast: Welt ist angekommen

	void host(Session& s);                    // eigenes Tal oeffnen
	void join(Session& s);                    // Verbindung steht: anmelden
	void order(const Order& o);               // Gast: Handlung an den Gastgeber
	void leave(Session& s, const std::string& why = {}); // Tal schliessen oder verabschieden
	void receive(Session& s, int peer, const std::string& bytes);
	void dropped(Session& s, int peer);       // Verbindung abgerissen
	void before(Session& s, float dt);        // vor Game::tick: entfernte Figuren fuehren, ihre Kraefte ausfuehren
	void after(Session& s, float dt);         // nach Game::tick: Ereignisse und Zustand verschicken
	void restarted(Session& s);               // Gastgeber hat einen anderen Spielstand geladen
	int guests() const { return int(peers.size()); }
	size_t sentFast = 0, sentSafe = 0;        // Bytes, fuer Messung
	int tooBig = 0;                           // Modulmeldungen, die nicht in ein Paket passten: im Test immer 0

private:
	struct Peer { int id = 0, pl = -1; std::string key, name; uint16_t seq = 0; bool heard = false, down = false, held = false; uint8_t casts = 0, strikes = 0; Ghosted g; uint8_t evs = 0; float quiet = 0, budget = 20, build = 3, grip = 0; /* s: eben zugegriffen, aeltere Pakete loesen den Griff nicht */ };
	std::vector<Peer> peers; std::vector<Ghosted> figs, folk; std::vector<uint8_t> evSeen; std::string inbox; float fastT = 0, snapT = 0; uint64_t sig = 0; uint16_t seq = 0, heardSeq = 0; bool heard = false; uint8_t casts = 0; float quiet = 0;
	struct Kept { MoveEvent e; uint8_t n; double t; }; std::vector<std::vector<Kept>> kept; std::vector<uint8_t> evOut; double clock = 0; std::vector<GameEvent> news; std::vector<uint8_t> cuts; uint16_t nightSeq = 0, nightHeard = 0; bool nightAny = false; float nightT = 0, nightQuiet = 9; // cuts: zuletzt gehoerte Hiebzahl je Figur
	Peer* peer(int id); void safe(int peer, uint8_t type, const std::string& body); void welcome(Session& s, Peer& p); void roster(Session& s); void snapshot(Session& s, Peer* only); void night(Session& s, float dt); void readNight(Session& s, const std::string& b); void wild(Session& s, float dt); void readWild(Session& s, const std::string& b); void lord(Session& s, float dt); void readLord(Session& s, const std::string& b); uint16_t lordSeq = 0, lordHeard = 0; bool lordAny = false; float lordT = 0, lordQuiet = 9; void sun(Session& s, float dt); void readSun(Session& s, const std::string& b); uint16_t sunSeq = 0, sunHeard = 0; bool sunAny = false; float sunT = 0, sunQuiet = 9; uint16_t wildSeq = 0, wildHeard = 0; bool wildAny = false; float wildT = 0; void keep(const Game& g); uint64_t signature(const Game& g) const;
	struct ModLine { float t = 0, quiet = 0; uint16_t seq = 0, heard[4] = {}; bool any[4] = {}, live = false; }; ModLine mods[size_t(kModules)]; void modules(Session& s, float dt); void readModule(Session& s, const std::string& b); // schnelle Meldungen der Module, siehe Modul::put
	void guestMessage(Session& s, uint8_t type, const std::string& b); void hostMessage(Session& s, Peer& p, uint8_t type, const std::string& b); void follow(const World& w, Mover& m, Ghosted& q, float dt); void stamp(Ghosted& q, double sent, const Ghosted& old); void reset();
};

} // namespace aether
