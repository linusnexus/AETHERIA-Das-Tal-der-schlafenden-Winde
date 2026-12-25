// Grundlage der Regelmodule: feste Haken ohne virtual, damit Game kopierbar bleibt. Ein Modul lebt in eigenen Dateien
// (Public/Aether/<Name>.h, Private/<Name>.cpp, Tests/<name>_tests.cpp) und steht mit einer Zeile in Module.h.
// Regeln:
// - keine Zeiger auf sich selbst oder in Game hinein, kein unique_ptr: Game wird kopiert
// - tick, boxes, interacts, foes und feel laufen auch beim Gast; veraendern darf nur, wer g.authority prueft
// - Bleibendes gehoert in Facts (einzelne Zahlen) oder in save/read (Listen), laufender Kampf nie in den Spielstand
// - ein leeres Modul schreibt keine Zeile; read bekommt ein frisches Modul und gibt bei Unsinn false zurueck, dann bleibt alles beim Alten
#pragma once
#include "Aether/Hurt.h"
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace aether {
struct Game; struct Facts; struct DynBox;

enum class EvKind : uint8_t { Toast, Dialog, Sound, Effect, Pattern /* Musterwahl */, Telescope, Step, Upgrade, Fire, Remove };
struct GameEvent { EvKind kind; int player = -1; V3 p; std::string a, b; float k = 0; V3 d; int skip = -1; /* dieser Gast hat es schon selbst gezeigt */ };

using ModAdd = std::function<void(const std::string& id, const std::string& label, V3 p, float r, bool hold, float prio, const char* why)>; // why: nullptr moeglich, sonst der Grund
using ModLines = std::vector<std::string>; // Speicherzeilen ohne «z <key> <Fassung> »

struct Modul {
	static constexpr int version = 1;  // Fassung der Speicherzeilen, steht in jeder Zeile
	static constexpr float hz = 0;     // schnelle Meldungen je Sekunde an Gaeste (put, get), 0: keine
	void init(Game&) {}                // die Welt steht, Figuren gibt es noch nicht
	void tick(Game&, float) {}
	void hours(Game&, float /* Spielstunden */, bool /* beim Schlafen uebersprungen */) {} // nur beim Gastgeber
	void interacts(const Game&, int, const ModAdd&) const {}
	bool use(Game&, int, const std::string&, int, V3, bool&) { return false; }             // (pl, id, arg, Ort, ok); true: die Handlung gehoert mir
	bool hold(Game&, int, const std::string&, float) { return false; }                     // Taste bleibt gedrueckt (interacts mit hold): je Takt, solange true kommt; Reichweite selbst pruefen
	float heldShare(const Game&, const std::string&) const { return -1; }                  // wie weit ist die gehaltene Handlung, 0..1; -1: hat kein Ende oder gehoert mir nicht
	bool order(Game&, int, const std::string&, int, V3, float) { return false; }           // Ord::Mod «<key>.<befehl>» ohne den Schluessel: (pl, befehl, n, p, yaw)
	void boxes(const Game&, std::vector<DynBox>&) const {}                                 // danach Game::touchBoxes rufen, wenn sich etwas aendert
	void foes(const Game&, std::vector<Foe>&) const {}
	float soft(const Foe&) const { return 1; }                                             // so viel geht bei diesem Ziel gerade durch: offene Haltung ueber 1, unverwundbar 0. struck zieht es selbst ab
	bool struck(Game&, const Foe&, const Hit&, float) { return false; }                    // Treffer auf ein eigenes Ziel, Schaden ist schon verrechnet; true: sass
	void feel(Game&, const GameEvent&, int) {}                                             // Gast: Ereignis auf die eigene Figur anwenden
	void save(ModLines&, bool) const {} bool read(const ModLines&, int) { return true; }   // (Zeilen, mit Figuren) / (Zeilen, Fassung)
	void loaded(Game&, bool) {}                                                            // nach dem Laden oder nach einem Abbild (false)
	uint64_t sig() const { return 0; }                                                     // aendert sich: Gaeste bekommen sofort ein neues Abbild
	uint64_t built(const Facts&) const { return 0; }                                       // aendert sich: Welt neu bauen (oder einen Fakt «bau.*» setzen)
	bool put(const Game&, int, int, std::string&) const { return false; }                  // (Gast, Teil 0..3, Bytes): schnelle Meldung, hoechstens kNetFast - 4 Bytes
	bool get(Game&, int, const std::string&) { return false; }                             // erst alles pruefen, dann uebernehmen
	void silent(Game&) {}                                                                  // Gast: seit zweieinhalb Sekunden kam nichts mehr
};
// Ein Abbild des Gastgebers ersetzt ein Modul ganz. Wer Laufendes behalten will, schreibt void take(T& neu).
template <class M> void modTake(M& m, M& neu, bool withPlayers) { if constexpr (requires { m.take(neu); }) { if (withPlayers) m = std::move(neu); else m.take(neu); } else { (void)withPlayers; m = std::move(neu); } }

} // namespace aether
