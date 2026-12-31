// Gebiete: Laerchenfall, acht Laender ringsum, die Welten darueber und darunter, acht Orte hinter Portalen. Himmel, Wetter, Tore, Rastlichter, Entdecken.
// Alles rechnet aus Ort, Zeit, Saat und Fakten. Kein eigenes Feld im Spielstand, darum sehen Gastgeber und Gast dasselbe.
// Fakten: tor.<id> die Sturmwand ist gerissen, rast.<id> entzuendet, ort.<id> 1 gesehen 2 besucht, gebiet.<id> betreten, p.<spieler>.rast Rueckkehrpunkt (Nummer + 1), rast.nr so oft wurde gerastet (Lager fuellen sich dann)
#pragma once
#include "Aether/Outland.h"
#include "Aether/Quest.h"
#include "Aether/Stage.h"

namespace aether {
struct Game; struct World; struct Kit;

// ------------------------------------------------------------------ Verzeichnis
struct RegionDef { const char* id; const char* name; const char* line; /* ein Satz zum Entdecken */ Land land; /* Count: kein Land um das Tal */ int lo, hi; const char* gate; /* Fakt, der oeffnet, mehrere mit Leerzeichen getrennt, "" = offen */ const char* why; /* Wegstein, solange zu */ };
enum RegionNo : int { kRegElysara = int(kLands), kRegUmbrael, kRegSturm, kRegKristall, kRegStadt, kRegSpiegel, kRegLeere, kRegGerippe, kRegArchiv, kRegMond, kRegions };
AETHERIACORE_API const std::vector<RegionDef>& regions(); // 0..8 in der Reihenfolge von Land, danach RegionNo
AETHERIACORE_API int regionNo(const std::string& id);     // -1: gibt es nicht
AETHERIACORE_API int regionAt(V3 p);                      // jede Stelle hat eines, auch Welten ueber und unter dem Tal und die Orte hinter Portalen
AETHERIACORE_API bool factHolds(const Facts& f, const std::string& gate);  // alle Fakten einer Liste mit Leerzeichen, <hueter>.besiegt laeuft ueber wardenBeaten
AETHERIACORE_API bool regionOpen(const Facts& f, int region); AETHERIACORE_API const char* regionWhy(const Game& g, int region); // nullptr: offen

// ------------------------------------------------------------------ Himmel und Wetter
struct RegionAir { Col sun{1, 1, 1, 1}, zenith{1, 1, 1, 1}, horizon{1, 1, 1, 1}, ground{1, 1, 1, 1}, mistC{.8f, .84f, .88f, 1}, grade{1, 1, 1, 0}; float haze = 1, wind = 1, mist = 0, mistTop = 8 /* Meter ueber dem Grund des Gebiets */, sat = 1, contrast = 1, stars = 1, dark = 0; };
AETHERIACORE_API void dayMix(float hour, float w[4]);     // Anteil von Morgen, Mittag, Abend, Nacht, zusammen 1, stetig ueber Mitternacht
AETHERIACORE_API const RegionAir& regionAir(int region, int part); // part 0 Morgen, 1 Mittag, 2 Abend, 3 Nacht
AETHERIACORE_API SkyTone skyTone(const Game& g, V3 cam);  // Mischung nach landMix, Tageszeit und Wetter, stetig. mistTop ist hier eine Hoehe in der Welt
struct Weather2 { float rain = 0, snow = 0, ash = 0, sand = 0, spores = 0 /* Bluetenstaub, Samen, Lichtfaeden */, thunder = 0, gust = 0; float fog = 0 /* Nebelbank */, spray = 0 /* Gischt */, warn = 0 /* 0..1: es zieht etwas auf, noch ohne Wirkung */, cloud = .3f /* Bewoelkung, wie Game::cloud im Tal */; };
AETHERIACORE_API Weather2 weatherAt(const Game& g, V3 p); // im Tal (Halbmesser 255 m) das Grosswetter von Game, draussen je Gebiet ein eigenes
AETHERIACORE_API float foeSight(const Game& g, V3 p);     // .45..1: Anteil der Sichtweite, den Wesen bei diesem Wetter behalten
struct Strike2 { V3 at; float age = 0; /* unter 0: es knistert dort schon, der Blitz kommt noch */ uint32_t id = 0; }; constexpr float kStrikeWarn = 1.5f, kStrikeR = 2.6f; // so lange vorher sichtbar, so weit trifft er
AETHERIACORE_API void strikesNear(const Game& g, V3 near, float r, std::vector<Strike2>& out); // alle Blitze von kStrikeWarn vor bis 5 s nach dem Einschlag
AETHERIACORE_API bool strikeAt(const Game& g, V3 near, float& age, V3& at); // juengster Blitz im Umkreis: Alter in Sekunden und Einschlag, bei allen Mitspielern derselbe

// ------------------------------------------------------------------ Tore: Wand aus Sturmwolken um verschlossene Laender
struct GateDef { std::string id; int region; V3 p; float yaw; /* ins Land hinein */ V3 stone; float stoneYaw; /* Wegstein, schaut zum Weg */ };
AETHERIACORE_API const std::vector<GateDef>& gates();
AETHERIACORE_API uint32_t shutLands(const Facts& f);      // Bit je Land
AETHERIACORE_API float stormAt(uint32_t shut, float x, float y, V2* in = nullptr); // 0 frei .. 1 tief in der Wand; in: Richtung ins verschlossene Land
constexpr float kStormEdge = .10f, kStormHold = .52f;     // ab hier drueckt der Gegenwind, ab hier geht es nicht weiter
AETHERIACORE_API float gateWind(uint32_t shut, V3 from, V3& p, V3& v, float dt); // Regel im Kern, fuer jede Figur und jeden Gast dieselbe: haelt sanft auf. Zurueck: Staerke 0..1

// ------------------------------------------------------------------ Rastlichter
struct RestDef { std::string id, name; int region; V3 p; float yaw; /* offene Seite des Steinkreises */ };
AETHERIACORE_API const std::vector<RestDef>& rests(); AETHERIACORE_API int restNo(const std::string& id); AETHERIACORE_API int restNear(V3 p, float r = 6.f); // -1: keines
AETHERIACORE_API bool restLit(const Facts& f, int i); AETHERIACORE_API Xf restStand(int i); // hier steht, wer rastet oder ankommt
AETHERIACORE_API int restHome(const Game& g, int pl);     // Rueckkehrpunkt nach einer Niederlage, -1: keiner
AETHERIACORE_API const char* restTravelWhy(const Game& g, int pl, int to); // nullptr: Reise geht jetzt. Auftrag: {Ord::Use, "reise.<id>"}

// ------------------------------------------------------------------ Portale: Regel und Rahmen, die Orte dahinter baut eine spaetere Welle
struct PortalDef { const char* id; int region; const char* place; /* wo der Rahmen steht */ V3 p; float yaw; /* durch den Rahmen hindurch */ V3 to; float toYaw = 0; /* Ankunft */ V3 back; float backYaw = 0; /* Rueckrahmen am anderen Ende */ };
AETHERIACORE_API const std::vector<PortalDef>& portals(); AETHERIACORE_API bool portalBuilt(int i); // false: der Ort dahinter fehlt noch, das Portal bleibt zu und sagt es
bool torSite(float x, float y, float m); /* Rahmen und Plattenweg der spaeten Welten: dort waechst nichts */ AETHERIACORE_API const char* portalZu(int i); // Der Rahmen steht, aber die Welt dahinter ist noch im Bau: ehrlicher Text, niemand kommt durch. nullptr: offen (RegionGate.cpp)

// ------------------------------------------------------------------ Karte
enum class Known : uint8_t { No, Seen, Been };
struct MapPlace { std::string id, name, kind; /* dorf rast hueter lager riss tor portal haus ort land (Grundstueck, done: gekauft) */ V3 p; int region = 0, level = 0; Known known = Known::No; bool open = true, lit = false, done = false, home = false; };
struct MapWay { std::vector<V2> pts; float w = 1; int region = 0; Known known = Known::No; };
struct MapRegion { int region = 0; Known known = Known::No; bool open = true; const char* why = nullptr; V2 mid; int found = 0, total = 0; };
struct MapData { std::vector<MapRegion> regions; std::vector<MapWay> ways; std::vector<MapPlace> places; int here = 0 /* Gebiet der Figur */, rest = -1 /* steht an diesem Rastlicht: Reise moeglich */; };
AETHERIACORE_API MapData mapData(const Game& g, int pl);

// ------------------------------------------------------------------ Bau, gerufen von World::build und Game::rebuild
AETHERIACORE_API V3 restFlame(int i);                    // hier brennt es
void buildRegions(World& w);                              // Wegsteine, Torpfeiler, Steinkreise, Portalrahmen
} // namespace aether
