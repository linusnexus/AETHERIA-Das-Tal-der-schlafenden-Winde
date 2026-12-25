// Stufen und Zahlen der Figuren, siehe Docs/Ausbau.md Abschnitt 3. Wer Treffer verrechnet, fragt nur hier.
// Schaden 1 ist der erste Hieb der alten Klinge; bei gleicher Stufe und passender Ausruestung ist jeder Faktor genau 1.
// Leben von Hueter und Wesen steht darum in Hieben und braucht kein eigenes Wachstum.
#pragma once
#include "Aether/Modul.h"
#include <cmath>

namespace aether {
constexpr int kMaxLevel = 100, kMaxFoe = 130;                                         // hoechste Stufe der Figur, eines Gegners
inline float growth(float level) { return std::pow(1.05f, level - 1); }               // 10: 1.55, 30: 4.1, 50: 10.9, 100: 125
AETHERIACORE_API float dealGap(float d); AETHERIACORE_API float takeGap(float d);     // Faktor je Stufenabstand Gegner minus Figur, bei 0 genau 1

struct Stats { std::string who; int level = 1; };                                     // ein Blatt je Figur, nach Player::id
struct AETHERIACORE_API Rpg : Modul {
	static constexpr const char* key = "rpg"; std::vector<Stats> all;
	const Stats* stats(const Game& g, int pl) const; int level(const Game& g, int pl) const; // nullptr und 0: Figur ohne Blatt, alles zaehlt roh wie frueher
	Stats& grant(Game& g, int pl, int level);                                         // Blatt anlegen oder setzen (Spielbeginn, Tests, Werkzeuge)
	float deal(const Game& g, int pl, int foe) const;                                 // Faktor auf den Rohschaden gegen einen Gegner der Stufe foe; foe 0: 1
	float take(const Game& g, int pl, const Bite& b) const;                           // Faktor auf die Lichter eines Bisses
	void gain(Game& g, int pl, float xp, float funken, V3 at);                        // Erfahrung und Funken gutschreiben
	void save(ModLines& l, bool withPlayers) const; bool read(const ModLines& l, int ver); uint64_t sig() const;
};
} // namespace aether
