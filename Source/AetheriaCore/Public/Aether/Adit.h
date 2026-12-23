// Alter Saeumerstollen: der kurze Weg vom Tal aufs Hochplateau. Drei Stellen sind versperrt, jede oeffnet eine andere Kraft.
// Fakten: stollen.auf (Verbruch gehoben), stollen.seile 0..3 (richtig gespannt), stollen.bruecke, stollen.schieber (Wetterschleuse offen, es zieht), stollen.laternen (Aurel war da).
#pragma once
#include "Aether/Quest.h"
#include "Aether/World.h"

namespace aether {
struct NavGate { const char *fact, *a, *b; };          // Wegstueck, das erst mit dem Fakt begehbar ist
AETHERIACORE_API const std::vector<NavGate>& navGates();
AETHERIACORE_API Nav openNav(const Nav& n);            // Wegenetz, als waere alles offen (Verzeichnis, Tests)
constexpr int kGrips = 4; extern AETHERIACORE_API const char* const kGripName[kGrips]; // Blatt, Welle, Stern, Drachen
AETHERIACORE_API int gripTurn(int step);               // welches Seil als step-tes gespannt wird
AETHERIACORE_API V3 gripPos(int i);                    // Belegnagel am Seilbock
AETHERIACORE_API void bridgeLine(float t, V3 (&out)[25]); // Haengebruecke von der Ostkante (0) bis zum freien Ende (24); t = 0 haengt, 1 gespannt
struct StairStep { float a0, a1, z; bool landing; };   // Winkel um die Schachtmitte, Trittflaeche
AETHERIACORE_API const std::vector<StairStep>& shaftStair();
QuestStep aditStep(const Facts& f);
struct Kit; void aditWorks(const World& w, const Facts& f, Kit& k); // was mit den Fakten dazukommt: Bruecke, Laternen
void bridgeGeo(Kit& k, float t); void bandGeo(Kit& k, int i);       // gezeichnete Bruecke in Weltlage, Wimpelband der Windkrone
AETHERIACORE_API Xf crownBand(int i, float lift, float time);       // Lage der Baender an der Windkrone: lift 0 haengt, 1 weht nach oben
constexpr int kCrownBands = 14;
} // namespace aether
