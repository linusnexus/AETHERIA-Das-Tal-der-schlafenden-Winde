// Daten der Oberflaeche im Browser: JSON als Text, drei Kanaele hinaus, zwei herein. Regeln stehen hier keine.
//   uiFest    einmal und nach jeder Aenderung (rev): Einstellungen, Tasten, Kraefte
//   uiBild    je Bild: was die Anzeige im Spiel zeigt, dazu alles, was seit dem letzten Bild geschah
//   uiSeite   Inhalt einer Seite, Verzeichnis in Private/HudData.cpp (eine Zeile je Seite, geschrieben in Private/View<Seite>.cpp)
//   uiAuftrag Handlung im Spiel (Textform von Order, sonst die Auftraege der Seiten), uiBefehl alles, was keine Spielregel ist
// Felder von uiBild mit Beispielen: Web/ui/lagen.js. Ausgaenge fuer das WebAssembly: Web/ui_aus.h
#pragma once
#include "Aether/Rpg.h"
#include "Aether/Show.h"
#include <map>

namespace aether {
struct Session; struct Json;

constexpr int kTooStrong = 8; // so viele Stufen ueber der Figur steht das Warnzeichen
inline float shownHarm(float hits, int foe) { return hits * 10 * growth(float(std::max(1, foe))); } // Schaden in Hieben -> gezeigte Zahl; waechst mit der Stufe, damit staerker werden auch groesser aussieht

struct AETHERIACORE_API HudFeed { // gehoert Hud: sammelt zwischen zwei Bildern. Hud ruft event und tick, uiBild leert die Liste
	uint32_t lock = 0;                                                 // festgehaltenes Ziel (Foe::key), 0: keines
	void event(const Game& g, const GameEvent& e, int pl); void tick(const Game& g, float dt, int pl);
	void tell(const std::string& t);                                   // Meldung an die Figur; ruft Hud::toast
	const std::string& write(Session& s);
	uint32_t revision(const Session& s);                               // steigt, wenn uiFest neu gelesen werden muss
	void stale() { optT = 9; }
private:
	struct Num { uint32_t id = 0; V3 p; float n = 0, t = 0; bool crit = false; int hits = 0; float age = 0; /* seit dem ersten Treffer; t beginnt mit jedem weiteren fast von vorn */ }; std::vector<Num> nums; uint32_t numId = 0;
	struct Life { float k = 1, t = 99, seen = 0; }; std::map<uint32_t, Life> lives;
	static constexpr size_t kWait = 60; /* holt niemand ab, fallen die aeltesten weg */ struct Said { std::string json; bool note = false; /* Meldung: gilt auch am Titel und im Vorspann */ }; std::vector<Said> out; void put(std::string t, bool note = false); std::vector<V3> bites; /* woher es kam */ std::vector<int> shown; /* schon gemeldete Funde */ std::string text, optText; uint32_t rev = 1; float optT = 9, stepT = 0, ortT = 0; std::string stepId, ort, hatte; bool wasDown = false; double funken = -1; float xp = 0; int level = 0; float pendXp = 0, pendFunken = 0, pendT = 0;
};

AETHERIACORE_API const std::string& uiFest(Session& s);
AETHERIACORE_API const std::string& uiBild(Session& s);
AETHERIACORE_API const std::string& uiSeite(Session& s, const std::string& name); // «null»: gibt es nicht oder gerade nichts zu zeigen
AETHERIACORE_API int uiAuftrag(Session& s, const std::string& text);               // 0: nicht verstanden
AETHERIACORE_API int uiBefehl(Session& s, const std::string& name, const std::string& wert); // Liste in Private/HudData.cpp
} // namespace aether
