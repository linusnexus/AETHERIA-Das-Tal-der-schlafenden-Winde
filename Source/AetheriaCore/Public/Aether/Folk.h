// Haeuser nach Landschaft, die vier Doerfer und alle Leute mit erzeugtem Tagesplan (Doerfler und Zugezogene).
#pragma once
#include <functional>
#include "Aether/Realm.h"
#include "Aether/World.h"
#include <string>
#include <vector>

namespace aether {
struct Facts; struct Look; struct DialogLine; struct Spot;
enum class Biome : uint8_t { Larch /* Laerchenfall */, Lake /* Bergsee */, Brook /* Bachaue */, Heaven /* Elysara */, Abyss /* Umbrael */, Count };
AETHERIACORE_API Biome biomeAt(V3 p); // wonach sich ein Haus an dieser Stelle richtet
void dress(HouseSpec& s, Biome b);    // Wand, Balken, Dach und Neigung nach der Landschaft

// ---- Haeuser: Art 0 kleines Haus, 1 Wohnhaus mit Schlafboden, 2 Werkhaus. Als Anbau sind das die Varianten 3 bis 5.
constexpr int kHomeKinds = 3, kAnnexFirstHome = 3, kAnnexKinds = kAnnexFirstHome + kHomeKinds;
struct HomeSpot { const char* node; V3 p; float yaw; }; // Wegpunkt im Haus, Sitz-, Liege- oder Standplatz
struct HomePlan { std::vector<HomeSpot> beds, seats, work; };
AETHERIACORE_API HouseSpec homeSpec(int kind, Biome b); AETHERIACORE_API const HomePlan& homePlan(int kind);
void homeInside(World& w, Kit& k, int kind, Biome b, const std::string& base); // Moebel, Licht und Wegpunkte ab base.innen

// ---- Schmuck und Einrichtung (FolkDetail.cpp)
enum class Prop : uint8_t { Lamp, Big, Rack, Stack, Tub, Hives, Garden }; // Laterne, Wahrzeichen, Trockengestell, Kisten, Kuebel, Bienenkoerbe oder was dort steht, Garten
AETHERIACORE_API V3 chimneyTop(const HouseSpec& s); // Rauch, im Rahmen des Hauses
void houseDetail(Kit& k, const HouseSpec& s, Biome b, int what, const std::function<float(float, float)>& low, bool own); // low: Boden im Rahmen des Hauses, own: selbst gebaut, ohne sperrige Dinge
void homeDetail(World& w, Kit& k, const HouseSpec& s, int kind, Biome b, bool own);
void squareDetail(Kit& k, Biome b, V2 c, const std::function<V3(V2)>& on, const std::vector<std::pair<V2, V2>>& lanes);
AETHERIACORE_API float propRadius(Prop p);
void propGeo(World& w, Kit& k, Prop p, Biome b);

// ---- Doerfer
struct VillageHouse { int kind; float deg, r; };                 // Winkel und Abstand von der Dorfmitte, Tuer zur Mitte
enum class Post : uint8_t { Bench, Stall, Bed, Read, Bench2 /* Werkbank */, Look };
struct VillagePost { Post kind; float deg, r; };
struct VillageProp { Prop kind; float deg, r, turn; };
struct VillageDef { const char *id, *name, *hello; Biome biome; Realm realm; V2 c; const char* trail; std::vector<VillageHouse> houses; std::vector<VillagePost> posts; std::vector<VillageProp> props = {}; };
AETHERIACORE_API const std::vector<VillageDef>& villages();
AETHERIACORE_API V3 villageMid(size_t i); V3 villageSpout(size_t i); /* wo Wasser laeuft, z < -900: nirgends */ V3 homeHearth(int kind); /* Feuer im Rahmen des Hauses */ V3 villageHearth(V3 near_); /* naechstes Feuer der Doerfer, z < -900: keines */ AETHERIACORE_API Xf villageHouse(size_t v, size_t h);
float folkGround(const World& w, Realm r, float x, float y);
bool folkSite(Realm r, float x, float y, float m); // hier bleibt frei: Haeuser, Dorfplatz, Arbeitsplaetze
void buildVillages(World& w);
struct VillageSpots { std::vector<std::vector<Xf>> house; std::vector<V3> mid; std::vector<std::vector<V3>> post; }; // je Dorf: Haeuser, Dorfmitte, Arbeitsplaetze. Entsteht beim Bau der Welt, gehoert darum in die Regeldatei (Bake.h)
VillageSpots villageSpots(); void setVillageSpots(VillageSpots s);

// ---- Leute
constexpr int kFolkStyle = 10; // Npc::style ab hier: Eintrag in folkDefs()
struct FolkWord { const char *fact, *text; };
struct FolkDef { const char* name; int village /* -1: zieht nach Laerchenfall */; int house, bed; float height; uint8_t hair; bool beard; uint8_t skirt; const char* job; std::vector<const char*> meet; std::vector<FolkWord> news; std::vector<const char*> talk; const char *night, *rain; };
AETHERIACORE_API const std::vector<FolkDef>& folkDefs(); AETHERIACORE_API int folkIndex(const std::string& name);
Look folkLook(int i);
std::vector<Spot> folkDay(int i, const std::string& home, const Xf& at, int kind, int bed); // Tagesplan aus Haus und Dorf
bool folkTalk(Facts& f, const std::string& name, float hour, float rain, std::vector<DialogLine>& d);
} // namespace aether
