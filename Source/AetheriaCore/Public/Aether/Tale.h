// Nachklaenge: begehbare Erinnerungen an Ylva, Sunna und Toras, die drei am ersten Webstuhl. Danach die Entscheidung ueber den Faden.
// Fakten: faden (Yuna hat gerufen), nk.0 bis nk.5 (gesehen), faden.ende (1 geknuepft, 2 offen gelassen).
#pragma once
#include "Aether/Game.h"

namespace aether {
struct Look;
enum class Kin3 : uint8_t { Ylva, Sunna, Toras, Child /* Ylvas Enkelkind */ };
enum class Age : uint8_t { Kid, Grown, Old };
struct TaleKey { float t; V2 at; float yaw; Act act = Act::Stand; };           // ab t dorthin gehen, dann in Blickrichtung yaw stehen
struct TaleActor { Kin3 who; Age age; float in, out; std::vector<TaleKey> keys; }; // in, out: erscheint und vergeht
struct TaleLine { float t; Kin3 who; const char* text; bool far = false; };    // far: Stimme von weit her, niemand steht dort
struct TaleScene { const char *id, *title, *after /* Meldung am Schluss */; V3 at; std::vector<TaleActor> actors; std::vector<TaleLine> lines; float end; };
constexpr int kTales = 6, kTaleKnot = 6, kTaleOpen = 7;                          // die beiden letzten: das Ende nach der Entscheidung
constexpr float kTaleDark = 9.f, kTaleCut = 27.4f, kTaleCrown = 13.5f, kTaleTurn = 8.f; // Schnitt: Finsternis beginnt, die Schere faellt; Thron: Krone; Ende: der Faden steigt oder die Winde wachen auf
AETHERIACORE_API const std::vector<TaleScene>& tales();
AETHERIACORE_API const char* taleName(Kin3 k);
AETHERIACORE_API bool taleOpen(const Facts& f, int i);                         // laesst sich wecken
AETHERIACORE_API bool taleReady(const Facts& f);                               // beide Goetter haben Frieden
AETHERIACORE_API const TaleLine* taleLine(int scene, float t);                 // was gerade gesagt wird
struct TalePose { V3 p; float yaw = 0, speed = 0, k = 0; Act act = Act::Stand; bool talks = false; };
AETHERIACORE_API TalePose talePose(const World& w, int scene, int actor, float t);
AETHERIACORE_API Look taleLook(Kin3 k, Age a);
AETHERIACORE_API V3 threadStone(int i);                                        // Fadensteine: 0 Himmel, 1 Tal, 2 Tiefe
constexpr int kWakeWinds = 4; AETHERIACORE_API V3 wakeWind(int i); constexpr float kWakeLift = 78.f, kWakeR = 5.f;
AETHERIACORE_API QuestStep taleStep(const Facts& f); bool taleTalk(Facts& f, const std::string& npc, std::vector<DialogLine>& d);
void taleWorks(World& w, const Facts& f, Kit& k); bool taleSite(Realm r, float x, float y, float m); void taleDrafts(const Facts& f, const World& w, std::vector<Updraft>& out);
} // namespace aether
