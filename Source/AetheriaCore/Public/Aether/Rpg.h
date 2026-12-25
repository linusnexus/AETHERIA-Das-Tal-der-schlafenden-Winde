// Stufen und Zahlen der Figuren, siehe Docs/Ausbau.md Abschnitt 3. Wer Treffer verrechnet, fragt nur hier.
// Schaden 1 ist der erste Hieb der alten Klinge; bei gleicher Stufe und passender Ausruestung ist jeder Faktor genau 1.
// Leben von Hueter und Wesen steht darum in Hieben und braucht kein eigenes Wachstum.
#pragma once
#include "Aether/Modul.h"
#include <array>
#include <cmath>

namespace aether {
constexpr int kMaxLevel = 100, kMobCap = 34 /* hoeher wachsen die Nachtwesen des Tals nicht */, kMaxFoe = 130;                                         // hoechste Stufe der Figur, eines Gegners
inline float growth(float level) { return std::pow(1.05f, level - 1); }               // 10: 1.55, 30: 4.1, 50: 10.9, 100: 125
AETHERIACORE_API float dealGap(float d); AETHERIACORE_API float takeGap(float d);     // Faktor je Stufenabstand Gegner minus Figur, bei 0 genau 1

enum class Trait : uint8_t { Might /* Kraft: Schaden */, Light /* Leben */, Stamina /* Ausdauer erholt sich schneller */, Luck /* Volltreffer, bessere Beute */, Count };
constexpr int kTraits = int(Trait::Count), kTraitPoints = 3 /* je Stufe */; AETHERIACORE_API const char* traitName(Trait t); AETHERIACORE_API const char* traitKey(Trait t);
inline float foeXp(int level) { return 10.f * (1 + .25f * float(level)); }                                    // Erfahrung fuer einen gewoehnlichen Gegner
inline float levelXp(int level) { return foeXp(level) * (6 + .4f * float(level)); }                           // von dieser Stufe zur naechsten: 6 bis 46 gleich starke Gegner
AETHERIACORE_API float xpGap(float d);                                                                        // d = Gegner minus Figur: Schwaechere bringen bald fast nichts mehr
struct Stats { // ein Blatt je Figur, nach Player::id
	std::string who; int level = 1; float xp = 0 /* seit dem letzten Aufstieg */; double funken = 0; std::array<int, kTraits> pts{};
	int spent() const { int n = 0; for (int p : pts) n += p; return n; } int open() const { return (level - 1) * kTraitPoints - spent(); } int at(Trait t) const { return pts[size_t(t)]; }
	float share(Trait t) const { return (1 + .008f * (float(at(t)) + float(open()) / kTraits)) / (1 + .006f * float(level - 1)); } // gleichmaessig oder noch gar nicht verteilt genau 1, alles auf einen Wert auf Stufe 50 rund 1.7
	float crit() const { return std::min(.5f, .002f * float(at(Trait::Luck))); }
};
struct Mile { const char* fact; float worth; /* Stufen */ }; AETHERIACORE_API const std::vector<Mile>& miles(); // Wegmarken der Geschichte
AETHERIACORE_API int storyLevel(const Facts& f);                                                              // Stufe, mit der ein Stand aus der Zeit vor den Stufen einsteigt
struct AETHERIACORE_API Rpg : Modul {
	static constexpr const char* key = "rpg"; std::vector<Stats> all;
	const Stats* stats(const Game& g, int pl) const; int level(const Game& g, int pl) const; // nullptr und 0: Figur ohne Blatt, alles zaehlt roh wie frueher
	Stats& grant(Game& g, int pl, int level);                                         // Blatt anlegen oder setzen (Spielbeginn, Tests, Werkzeuge)
	float deal(const Game& g, int pl, int foe) const;                                 // Faktor auf den Rohschaden gegen einen Gegner der Stufe foe; foe 0: 1
	float take(const Game& g, int pl, const Bite& b) const;                           // Faktor auf die Lichter eines Bisses
	void gain(Game& g, int pl, float xp, float funken, V3 at);                        // Erfahrung und Funken gutschreiben, steigt auf; ohne Blatt geschieht nichts
	Stats& settle(Game& g, int pl);                                                   // Blatt und Tasche nach dem Stand der Welt: neues Spiel Stufe 1, alte Spielstaende dort, wo die Geschichte steht
	float due = 0; void miles(Game& g);                                               // Wegmarken der Geschichte bringen Erfahrung, jede einmal
	void felled(Game& g, V3 at, int foe, float worth);                                // Gegner besiegt: alle in der Naehe bekommen etwas, worth in gewoehnlichen Gegnern
	bool pay(const Game& g, int pl, double funken);                                   // false: reicht nicht, nichts abgezogen
	void credit(const Game& g, int pl, double funken);                                // genau dieser Betrag, ohne Zuschlag aus der Ausruestung (Handel)
	void tick(Game& g, float dt); bool order(Game& g, int pl, const std::string& what, int n, V3 at, float yaw); // «punkt.kraft» n Punkte setzen, «punkte.neu» alle zurueckholen
	static double respecCost(int level) { return std::floor(40.0 * level * double(growth(float(level)))); }
	void save(ModLines& l, bool withPlayers) const; bool read(const ModLines& l, int ver); uint64_t sig() const;
};
} // namespace aether
