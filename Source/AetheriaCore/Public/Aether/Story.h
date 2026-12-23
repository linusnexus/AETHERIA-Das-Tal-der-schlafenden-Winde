// Auftakt zu den beiden anderen Welten: zwei fremde Glocken antworten, das alte Zeichen auf dem Drachen, der Siegelstein am Bergsee
// und das Lied der Kristalle in der Grotte. Hier Orte und Zeitplaene, die Regeln stehen in Story.cpp.
#pragma once
#include "Aether/Layout.h"
#include "Aether/Quest.h"

namespace aether {
struct World; struct Kit; struct Mesh; struct Game;

// Die Antwort: Sekunden seit Beginn
struct AnswerTimes { float fourth = 1.6f, open0 = 2.6f, open1 = 9.2f, fifth = 10.2f, title = 13.2f, end = 17.f; };
inline constexpr AnswerTimes kAnswer{}; constexpr float kAnswerAfterBand = 24.f, kAnswerQuiet = 8.f;
AETHERIACORE_API float answerOpen(float t);             // 0..1: wie weit Elysara schon aus dem Dunst getreten ist
constexpr V3 kSkyLook{250.f, 60.f, 330.f};              // Blickpunkt vom Tal hinauf zu den Inseln

// Der Drachen steigt am Siegelstein, das Wasser folgt der Schnur
struct RiseTimes { float tie = 1.3f, water = 2.4f, stones = 5.2f, done = 8.8f, end = 12.5f; };
inline constexpr RiseTimes kRise{};
AETHERIACORE_API float riseGrow(float t);               // 0..1: Hoehe der Wassersaeule
constexpr V3 kSeal{163.4f, 19.2f, 73.65f}; constexpr float kSealYaw = -.94f; // Fuss des Siegelsteins; Blickrichtung der Vorderseite
AETHERIACORE_API V3 sealFront();                        // hier steht, wer die Schnur einlegt
AETHERIACORE_API V3 sealEye();                          // Oese am Stein, dort endet die Schnur

// Lied der Kristalle: erst drei Toene nachspielen, dann alle fuenf
constexpr int kSongLen = 5, kSongFirst = 3; constexpr float kSongBeat = .68f, kSongRest = 8.f;
AETHERIACORE_API int songNote(uint32_t seed, int i);    // 0 tief, 1 mittel, 2 hoch
AETHERIACORE_API V3 songCrystal(int i, float* h = nullptr); // Fuss des Kristalls, h: Laenge
AETHERIACORE_API Col songColor(int i);

struct StoryState {
	float answer = 1e3f, rise = 1e3f, gate = 1e3f;      // Sekunden seit Beginn der drei Szenen, 1e3: laeuft nicht
	float quiet = 0; int who = -1;                      // Ruhe vor der Antwort; wer den Drachen steigen laesst
	float beat = 1.2f; int play = -1;                   // Vorspiel: Zeit bis zum naechsten Ton, naechster Ton (-1: es ist still)
	float ring[3] = {9, 9, 9}; bool dull[3] = {};       // seit dem letzten Klingen je Kristall; dull: falscher Ton
	bool answering() const { return answer < kAnswer.end; } bool rising() const { return rise < kRise.end; }
};

// Das alte Zeichen: ein Ring, darueber und darunter ein Bogen, ein Faden durch alle drei. Linienzuege in Einheiten von -1 bis 1, y nach rechts, z nach oben.
AETHERIACORE_API const std::vector<std::vector<V2>>& oldSign();
void signOn(Mesh& M, const Xf& at, V3 right, V3 up, float size, float w, float lift, Col c); // flach aufgelegt, lift: Abstand zur Flaeche
bool storySite(float x, float y, float m); void buildStory(World& w); void storyWorks(World& w, const Facts& f, Kit& k);
AETHERIACORE_API QuestStep storyStep(const Facts& f);   // id leer: die Geschichte wartet gerade auf nichts
bool storyTalk(Facts& f, const std::string& npc, std::vector<DialogLine>& d);
} // namespace aether
