// Die 37 Hueter: Tabelle, Regeln, laufende Kaempfe. Namen, Stufen, Orte und Formen: Docs/Ausbau.md Abschnitt 4.
// Ein Hueter ist ein Satz Daten (WKit) mit wenigen Haken in Private/Wardens/<Name>.cpp. Jeder Treffer ist eine Flaeche (WHit): sie steht zuerst als
// Zeichen am Boden, trifft dann und ruft den Effekt. Es gibt keinen Treffer ohne Zeichen und kein Zeichen, das luegt.
// Fakten: boss.<id>.siege Zahl der Siege, boss.<id>.rang hoechster offener Rang (fehlt: 1). Nyxar und Aurelion haben eigene Regeln (Boss.h, Aurelion.h).
// Meldungen (EvKind::Effect), b traegt Kennungen: hueter.wach «id», hueter.zug «id.zug», hueter.zeichen und hueter.trifft «id.zug.nr», hueter.prallt, hueter.bricht, hueter.wandel, hueter.faellt, hueter.schlaeft, hueter.treffer,
// hueter.ruft (Diener kommen, Zahl), hueter.diener «id.nr» (einer erscheint), hueter.dienerfaellt «id.nr», hueter.schutz (Treffer prallt ab), hueter.riss «id» (der Schutz bekommt einen Riss, so viele fehlen noch), hueter.trug «id.nr» (falsches Bild platzt), hueter.steht «id.nr» (einer steht wieder auf), hueter.schutzbricht
#pragma once
#include <map>
#include "Aether/Modul.h"
#include <array>

namespace aether {
struct WardenDef { const char* id; const char* name; int level; const char* region; /* Kennung des Gebiets */ const char* place; float size; /* Meter */ bool main; /* Haupthueter: langer Kampf */ };
AETHERIACORE_API const std::vector<WardenDef>& wardenDefs();         // feste Reihenfolge, neue nur hinten anhaengen
AETHERIACORE_API const WardenDef& wardenDef(int i);                    // auch die Waechter des Turms (Turm.h): sie zaehlen nach den 37 weiter, haben keinen Platz im Land, keinen Rang und keine Freischaltung
inline bool wardenTurm(int i) { return i >= int(wardenDefs().size()); }
AETHERIACORE_API int wardenIndex(const std::string& id);              // -1: gibt es nicht
constexpr int kWardenRanks = 5;
AETHERIACORE_API bool wardenBeaten(const Facts& f, const std::string& id);              // mindestens einmal
AETHERIACORE_API bool wardenBuilt(int i);                                               // es gibt ihn schon. Wer noch nicht gebaut ist, wird von keinem anderen verlangt
AETHERIACORE_API const char* wardenWhy(const Facts& f, int i, bool plan = false);       // nullptr: offen, sonst was noch fehlt. plan: die ganze Reihe, als waeren alle gebaut
AETHERIACORE_API int wardenLevel(int i, int rank);                                      // Rang I bis V

// ------------------------------------------------------------------ Zuege als Daten
enum class WArea : uint8_t { Disc /* hinaus */, Ring /* springen */, Sector /* dahinter */, Strip /* seitwaerts */, Safe /* hinein */, Wave /* laufender Ring: springen */, Shot /* Geschoss */, Count };
enum WHitFlag : uint16_t {
	kWAim = 1 /* liegt am Ziel statt am Leib */, kWOnBody = 2 /* geht mit dem Leib mit */, kWNoBlock = 4, kWNoParry = 8, kWNoDodge = 16, kWAgain = 32 /* trifft alle .9 s wieder */, kWChase = 64 /* Geschoss biegt nach */, kWPull = 128 /* zieht hinein, solange es scharf ist */, kWLast = 256 /* liegt dort, wo der vorige Treffer dieses Zugs lag */, kWEach = 512 /* eines je Mitspieler */, kWSoft = 1024 /* zu schwach fuer die Pfaehle von Lure: laeuft darunter durch */ };
struct WHit { // Zeiten ab Beginn des Zugs
	WArea form = WArea::Disc; float at = 1 /* trifft */, warn = 1 /* so lange vorher steht das Zeichen und liegt der Ort fest */, dur = .1f /* bleibt scharf */, r0 = 0, r1 = 3, half = .8f /* halber Winkel oder halbe Breite */, len = 8; float bite = 1, push = 6, lift = 2.4f /* wer hoeher ist, entkommt */, speed = 11 /* Welle, Geschoss */;
	V2 off; /* vorn, links */ float turn = 0; int flags = 0; int n = 1; float step = 0; /* n mal, alle step Sekunden */ V2 spread; /* Versatz je Wiederholung: Winkel fuer Geschosse und Faecher in x, Streuung in Metern in y */ Elem elem = Elem::None; float build = 0;
};
enum WMoveTag : uint8_t { kWNear = 1 /* Antwort auf Dauerdruck */, kWFar = 2 /* Antwort auf Weglaufen */, kWOpen = 4 /* erster Zug eines Abschnitts */, kWChain = 8 /* nur als Folge */, kWGap = 32 /* danach steht er offen (Schutzart Gap) */, kWAide = 16 /* Zug eines Dieners, der Hueter selbst waehlt ihn nie */ };
struct WMove {
	const char* key; const char* name; float windup, active, recover, near, far; /* Abstand zum Ziel, in dem er ihn waehlt */ int from; /* ab Abschnitt */ float weight; int tags = 0;
	float run = 0 /* laeuft im Ausholen heran */, stop = 3 /* bis so nah */, turn = 3 /* Drehung im Ausholen, rad/s */, leap = 0 /* Sprunghoehe: fliegt zum Ziel und landet mit dem ersten Treffer */, rush = 0 /* m/s nach vorn, solange er zuschlaegt */; const char* next = nullptr; /* Folge */ float chain = 0; /* wie oft, waechst je Abschnitt */ std::vector<WHit> hits = {};
	float len() const { return windup + active + recover; }
};
struct WardenZone { // eine Flaeche im laufenden Kampf
	uint8_t id = 0, mv = 0, hit = 0, k = 0 /* Wiederholung */; V3 p, v; float yaw = 0, t = -1 /* < 0 Zeichen, ab 0 scharf */; uint32_t mask = 0; float again = 0; bool shown = false, back = false /* zurueckgeschlagen */, own = true /* gehoert zum laufenden Zug */; uint8_t by = 0; /* Diener, der sie gelegt hat; 0: der Hueter */
};
enum class WSt : uint8_t { Sleep, Wake /* Auftritt */, Idle, Act, Reel /* Haltung gebrochen */, Shift /* naechster Abschnitt */, Down /* Ende */, Count };
// Diener: kleine Wesen, die der Hueter ruft. Solange einer lebt, prallt am Hueter alles ab. Ist der letzte weg, bricht der Schutz, und der Hueter steht offen da.
// Ein Diener greift mit einem Zug aus demselben Satz an (Marke kWAide): gleiche Zeichen, gleiche Effekte, gleiche Regeln.
// Schutzarten. Mit Dienern: All alle besiegen, Pair alle binnen zeit Sekunden, sonst stehen sie wieder auf, Order nur der leuchtende ist verwundbar, Decoy nur eines ist echt, die falschen platzen,
// Lure nur ein Schlag des Hueters selbst zerstoert sie (hinter ihnen stehen und ihn locken), Stand Zeichen am Boden, auf denen man zeit Sekunden steht. Ohne Diener (aide -1, n Risse bis zum Bruch): Parry abwehren, ein Geschoss
// zurueckschlagen oder schwer ins Ausholen treffen, Back von hinten treffen, Gap waehrend er ausklingt (nach Zuegen mit kWGap; gibt es keine, nach jedem), Own die Regel steht im Haken tick des Hueters und ruft Wardens::crack
enum class WSeal : uint8_t { All, Pair, Order, Decoy, Lure, Stand, Parry, Back, Gap, Own, Count };
struct WAideDef { const char* name; const char* move; float hp /* in Hieben der alten Klinge */, r, h, speed, stand /* gern gehaltener Abstand */, rest /* Pause zwischen Angriffen */; };
struct WGuard { int phase; /* zu Beginn dieses Abschnitts */ int aide; int n; int each; /* so viele mehr je weiterem Mitspieler */ const char* call; /* Zeile, wenn sie kommen */ WSeal art = WSeal::All; float zeit = 0; const char* why = nullptr; /* Hinweis, wenn man vergeblich zuschlaegt; nullptr: der uebliche */ };
struct WAide { uint8_t id = 0, kind = 0; WSt st = WSt::Wake; float t = 0, hp = 1, yaw = 0, flash = 9, rest = 1; int target = -1; bool made = false; V3 p, v, np, nv; float nyaw = 0; float steh = 0; /* Stand: 0..1 */ };
constexpr int kMaxAides = 8; constexpr float kAideWake = 1.3f, kAideReel = .8f, kAideDown = 1.6f; // Sekunden
struct WPart { V3 a, b; float r = 1, mul = 1; }; // Kapsel im Koerpermass: vorn, links, oben
struct WKit; struct WardenFight;
struct WKit {
	const char* id; float hp = 130 /* in Hieben der alten Klinge */, poise = 22, r = 1.5f, h = 4; int phases = 3; float speed = 3, turn = 2.2f, stand = 5 /* gern gehaltener Abstand */, rest = 1.4f /* Pause zwischen Zuegen */, hover = 0; float wake = 5, reel = 5, shift = 3.6f, down = 7, arena = 22; std::vector<WPart> parts = {}; /* leer: ein Leib aus r und h */ std::vector<WMove> moves = {};
	void (*tick)(Game&, WardenFight&, const WKit&, float) = nullptr;               // nur Gastgeber, nach den gemeinsamen Regeln
	bool (*pick)(const Game&, const WardenFight&, const WMove&, float& weight) = nullptr; // false: jetzt nicht
	void (*boxes)(const Game&, const WardenFight&, std::vector<DynBox>&) = nullptr;
	bool (*weg)(const Game&, const WardenFight&, V3& hin) = nullptr;               // Schutzart Own: wohin man gehen muss, um ihn zu brechen (Testkaempfer)
	const char* call = nullptr; // Zeile an der Weckstelle
	std::vector<WAideDef> aides = {}; std::vector<WGuard> guard = {}; // Diener und wann sie kommen
	int move(const std::string& key) const { for (size_t i = 0; i < moves.size(); ++i) if (key == moves[i].key) return int(i); return -1; }
	float share(int phase) const { return 1 - float(phase) / float(phases); }     // hier beginnt der naechste Abschnitt
};
AETHERIACORE_API const WKit* wardenKit(int i); // nullptr: noch nicht gebaut
struct WardenSpot { V3 p; float r = 22; bool ok = false; }; AETHERIACORE_API WardenSpot wardenSpot(const Game& g, int i); // Arena; ok false: das Gebiet gibt es noch nicht
AETHERIACORE_API float wardenBoden(const Game& g, const WardenSpot& s, V3 p); // worauf der Schlafende bei p liegt, nie auf seinem eigenen Koerper

struct WardenFight {
	int who = 0; uint16_t stufe = 0; /* im Riss: eigene Stufe, 0: nach Art und Rang */ float biss = 1; WSt st = WSt::Sleep; int mv = -1, phase = 1, rank = 1, target = -1, folge = 0; float t = 0, rest = 1.2f, hold = 0 /* verzoegert den Schlag */, hp = 1, full = 1, poise = 0, scale = 1, yaw = 0, flash = 9, empty = 0, press = 0 /* wie sehr er bedraengt wird */, shy = 0 /* wie lange alle fern bleiben */, air = 0; uint8_t seq = 0, zid = 0, done = 0;
	V3 home, p, v, aim; float R = 22, x[4] = {0, 0, 0, 0} /* eigener Zustand des Hueters, geht zu den Gaesten */; std::array<uint8_t, 32> wait{}; std::array<uint8_t, 8> made{}; std::vector<WardenZone> zones; std::vector<WAide> aides; uint8_t aid = 0, called = 1; /* bis zu diesem Abschnitt sind die Diener schon gerufen */ uint8_t seal = 0 /* Nummer in kit.guard plus 1 */, need = 0 /* so viele Risse fehlen noch */, echt = 0 /* Decoy: der echte */; float ruhe = 9; /* seit dem letzten Riss */ float told = 9; V3 np, nv; float nyaw = 0, age = 0;
	const WKit& kit() const { return *wardenKit(who); } const WMove* move() const { return st == WSt::Act && mv >= 0 ? &kit().moves[size_t(mv)] : nullptr; } int level() const { return stufe ? std::min<int>(stufe, kMaxLevel) : wardenLevel(who, rank); }
	int guards() const { int n = 0; for (const WAide& a : aides) n += a.st != WSt::Down; return n; } bool warded() const { return need > 0 || guards() > 0; } // geschuetzt
	const WGuard* guard() const { return warded() && seal > 0 && seal <= kit().guard.size() ? &kit().guard[size_t(seal) - 1] : nullptr; } WSeal art() const { const WGuard* q = guard(); return q ? q->art : WSeal::All; } bool open(const WAide& a) const; /* Order, Decoy: ist er jetzt der richtige */ bool gap() const; // Gap: steht er gerade offen
	bool hittable() const { return st == WSt::Idle || st == WSt::Act || st == WSt::Reel; } float soft() const { return !hittable() ? 0.f : st == WSt::Reel ? 1.9f : 1.f; } /* so viel geht durch */ float share() const { return full > 0 ? sat(hp / full) : 0.f; } bool act(const char* key) const { const WMove* m = move(); return m && std::string(key) == m->key; }
	bool act_rush() const { const WMove* m = move(); return m && m->rush > 0 && t >= m->windup && t < m->windup + m->active; } float phaseT() const; // 0..1 Ausholen, 1..2 Schlag, 2..3 Ausklang
	V3 at(V3 local) const; // Koerpermass -> Welt
};
AETHERIACORE_API bool zoneHits(const WKit& k, const WardenZone& z, V3 feet, float pad = .25f); // steht die Figur darin; feet.z ist z.p.z plus die Hoehe ueber dem Boden
AETHERIACORE_API float zoneDur(const WHit& h); /* so lange bleibt eine Flaeche scharf */ AETHERIACORE_API float zoneRadius(const WKit& k, const WardenZone& z);                        // Wave: jetziger Halbmesser, sonst r1

struct AETHERIACORE_API Wardens : Modul {
	static constexpr const char* key = "hueter"; static constexpr float hz = 15;
	std::vector<WardenFight> fights; float quiet = 9; /* seit dem Ende des letzten Kampfs */ Rng rng{4711}; float ruf = 0; std::map<int, float> warte; /* Sekunden, seit einer offen ist und sich noch nicht gemeldet hat */
	WardenFight* start(Game& g, int i, int rank, V3 home, float R);              // beginnt den Auftritt; nullptr: laeuft schon oder nicht gebaut
	WardenFight* find(int i); const WardenFight* find(int i) const; const WardenFight* near(V3 p) const; // Kampf, in dessen Arena p liegt
	void act(Game& g, WardenFight& w, int mv, float t0 = 0);                     // Zug beginnen
	void hurt(Game& g, WardenFight& w, int pl, float dmg, float stagger, V3 at, V3 dir, float mul = 1);
	void summon(Game& g, WardenFight& w, const WGuard& q); void hurtAide(Game& g, WardenFight& w, WAide& a, int pl, float dmg, float stagger, V3 at, V3 dir); // Diener rufen, treffen
	void fell(Game& g, WardenFight& w, WAide& a, V3 dir); void crack(Game& g, WardenFight& w, int pl, V3 at, V3 dir); void burst(Game& g, WardenFight& w, V3 dir); // Diener faellt, ein Riss, der Schutz bricht
	void idle(WardenFight& w, float rest); void reel(Game& g, WardenFight& w, V3 dir);
	int openRank(const Facts& f, int i) const;
	void tick(Game& g, float dt); void interacts(const Game& g, int pl, const ModAdd& add) const; bool use(Game& g, int pl, const std::string& id, int arg, V3 at, bool& ok);
	void boxes(const Game& g, std::vector<DynBox>& out) const; void foes(const Game& g, std::vector<Foe>& out) const; float soft(const Foe& t) const; bool struck(Game& g, const Foe& t, const Hit& h, float dmg);
	bool put(const Game& g, int pl, int part, std::string& out) const; bool get(Game& g, int part, const std::string& b); void silent(Game& g); void take(Wardens& neu);
private:
	void host(Game& g, WardenFight& w, float dt); void zones(Game& g, WardenFight& w, float dt, const std::vector<int>& alive); void spawn(Game& g, WardenFight& w, const std::vector<int>& alive); void aides(Game& g, WardenFight& w, float dt, const std::vector<int>& alive); void siegel(Game& g, WardenFight& w, float dt, const std::vector<int>& alive);
};
} // namespace aether
