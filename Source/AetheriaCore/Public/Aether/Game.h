// Der gesamte Spielzustand. Laeuft auf dem Server (oder im Einzelspiel) und ist vollstaendig serialisierbar.
#pragma once
#include "Aether/FernBau.h"
#include "Aether/Folk.h"
#include "Aether/Fauna.h"
#include "Aether/Band.h"
#include "Aether/Combat.h"
#include "Aether/Craft.h"
#include "Aether/Grove.h"
#include "Aether/Lock.h"
#include "Aether/Aurelion.h"
#include "Aether/Boss.h"
#include "Aether/Module.h"
#include "Aether/Parcel.h"
#include "Aether/Powers.h"
#include "Aether/Story.h"
#include "Aether/Toss.h"
#include <functional>

namespace aether {

enum class Act : uint8_t { Stand, Walk, Weave, Work, Saw, Sit, Sleep, Look, Play, Hang, Talk, Repair, Read, Turn /* toepfern */, Dine /* essen und trinken */, Dig /* kniend graben */, Crank /* mit beiden Haenden kurbeln */, Soak /* am Beckenrand, Beine im Wasser */, Spade /* stehend mit dem Spaten graben, beide Haende am Stiel */, Count };
struct Spot { float hour; const char* node; Act act; V3 off; float yaw; bool dry = false; /* unter Dach: bleibt in den neuen Doerfern auch bei Regen besetzt */ };   // off relativ zum Wegpunkt (exakter Standplatz)
struct TaleState { int scene = -1; float t = 0, lost = 0, veil = 0 /* Reise am Faden: heller Schleier */, sure = 0; int pick = 0, rider = -1; }; // laufender Nachklang
struct Npc {
	std::string name; Mover m; Walker w; MoveInput in; Act act = Act::Stand; int spot = -1; bool arrived = false; float yaw = 0, wait = 0, talk = 0, react = 0; int homeNode = -1; V3 seat, enter; bool hasSeat = false, seated = false, leaving = false; V3 lookAt; bool looking = false; float height = 1.f; uint8_t style = 0; float emote = 0, work = 0;
	std::vector<Spot> day; std::string home; // erzeugter Tagesplan und Haus (Folk.h); leer bei den sechs Alteingesessenen
	Act shown() const { const bool sitzt = act == Act::Weave || act == Act::Sit || act == Act::Sleep || act == Act::Turn || act == Act::Dine || act == Act::Soak; return talk > 0 && looking && !sitzt ? Act::Talk : act; } // im Gespraech ruht die Arbeit: wer steht oder kniet, richtet sich auf und dreht sich um, wer sitzt, bleibt sitzen und dreht den Oberkoerper
	bool mirror() const { return style >= kMirrorStyle; } int folk() const { return style >= kFolkStyle && !mirror() ? style - kFolkStyle : -1; }
};

struct Water {
	std::vector<float> lvl; std::vector<float> s; float omega = 0, wheel = 0, loom = 0, floatS = 0; float splash = 0; bool beat = false; int beats = 0;
	bool running() const { return omega > .35f; }
};

enum class Weather : uint8_t { Clear, Cloudy, Rain };

struct Interact { std::string id, label, why; V3 p; float r = 1.7f; bool hold = false, enabled = true; float prio = 0; };

inline constexpr int kKiteSpot = 92, kFeastSpot = 93; // Npc::spot: Kinder halten rote Drachen in den Wind; alle sitzen an der Tafel
struct Furn { int id = 0; std::string kind; V3 p; float yaw = 0; };
struct Annex { int id = 0; int variant = 0; V3 p; float yaw = 0; float t = 1e3f; int color = 0; int via = -1; std::vector<V3> way; }; // way: Fussweg von der Tuer bis zum Wegpunkt via
inline constexpr const char* kNoWay = "Von hier führt kein Fussweg ins Dorf.";
struct AETHERIACORE_API FootSearch { // schrittweise, damit die Bauvorschau kein Bild lang haengt
	struct Box { Xf x; V3 lo, hi; }; bool done = true, ok = false; std::vector<V3> path; int via = -1; V3 stuck; // stuck: so nah kam man an einen Weg
	void start(const World& w, V3 door, size_t nodes, std::vector<Box> keepOut); bool step(const World& w, int cells);
private:
	V3 from; std::vector<Box> keep; std::vector<float> cost; std::vector<int> prev, goals; std::vector<uint8_t> seen; std::vector<std::pair<float, int>> open; std::vector<Contact> cs; float near_ = 0;
	bool free(const World& w, V3 p); V3 at(const World& w, int i) const;
};
struct BuildProblem { std::string text; V3 at; };
constexpr float kPhaseBase = 5.f, kPhaseFrame = 12.f, kPhaseDone = 18.f;
struct FurnDef { const char* kind; const char* name; const char* cost; V3 half; };
AETHERIACORE_API const std::vector<FurnDef>& furnDefs();
AETHERIACORE_API const char* annexCost(int variant);
AETHERIACORE_API Geo ghostGeo(int variant, int color, const std::string& kind, Biome b = Biome::Larch); // Bauvorschau in Ursprungslage

// Eine Handlung eines Spielers. Im Koop das Einzige, was ein Gast an den Gastgeber schickt; der prueft und fuehrt aus.
enum class Ord : uint8_t { Use, Release, Select, Buy, Annex, Furn, Drop, Undo, Skip, Toss, Follow /* Bitte verfolgen */, Mod /* s = «<Modul>.<befehl>», siehe Modul::order */, Count };
struct Order { Ord k = Ord::Use; std::string s; int n = 0; V3 p; float yaw = 0; };
AETHERIACORE_API std::string packOrder(const Order& o); AETHERIACORE_API bool readOrder(const std::string& t, Order& o);

struct Player {
	bool guide = true; // Zielhilfe: Hiebe drehen sich zum naechsten Gegner und holen den letzten Schritt auf
	std::string id = "spieler"; std::string name = "Du"; Mover m; CastState cast; MoveInput in; bool used = true; bool ready = false;
	bool holdUse = false; std::string holdId; float holdT = 0; V3 aim{1, 0, 0}, eye; V3 leftHand, rightHand; float emote = 0, ride = -1, soak = 0; /* Sekunden im Warmbad */ FightState fight; TossState toss; Lock lock; /* festgehaltenes Ziel, siehe Lock.h */ int reise = -1; float reiseT = 0; /* geht gerade durch dieses Portal, +100: zurueck (FernBau.cpp) */
};

struct SaveCard { // was das Menue von einem Stand zeigt, gelesen ohne die Welt zu bauen; ohne Namen und Kennungen der Mitspielenden
	double played = 0; int day = 1; float hour = 0; V3 at; Realm realm = Realm::Valley; std::string name /* leer: noch keiner gewaehlt */, place, step, title;
	int level = 1, blade = 0 /* 0 keine, 1 Wegklinge, 2 geschliffen, 3 Morgenklinge */, bosses = 0, homes = 0, guests = 0; bool hasMe = false;
};
struct SaveText;
AETHERIACORE_API std::string placeName(V3 p); // «Weberei», «Valdoria», «Unterwegs im Tal»

struct AETHERIACORE_API Game {
	std::vector<Beast> fauna; // Tiere, siehe Fauna.cpp
	World world; Facts f; Water water; Wind wind; std::vector<Updraft> updrafts; std::vector<Npc> npcs; std::vector<Player> players;
	std::vector<Root> roots; std::vector<Ice> ice; std::vector<StoneUp> stones; std::vector<Wet> wets; std::vector<Moths> moths; std::vector<Echo> echoes;
	std::vector<Annex> annexes; std::vector<Furn> furn; Geo buildGeo; uint32_t buildRev = 0; // buildRev steigt bei jeder sichtbaren Aenderung
	std::vector<float> doorOpen; std::vector<uint8_t> doorWant;
	std::vector<GameEvent> events;
	float warmth(int pl) const; bool sitDown(int pl, const std::string& id); // Stunden, die das Warmbad noch nachwirkt; Hinsetzen gilt nur fuer die eigene Figur
	double time = 0; float day = 0; float hour = 8.6f; float hoursPerSec = 1.f / 60.f; float rain = 0, wet = 1.f, cloud = .3f; Weather weather = Weather::Clear; float weatherT = 200; float flash = 0;
	float bellT[3] = {1e3f, 1e3f, 1e3f}, bellSwing[3] = {}; float kiteT = -1; bool intro = false; float introT = 0; float gondola = 0; int gondolaDir = 1; float gondolaWait = 6; float windmill = 0, windmillV = 0; float gateCold = 0; /* Eisen der Wetterschleuse, 0..1 */ BandState band; ParcelState parcel; StoryState story; GroveState grove; NyxState nyx; AurState aur;
	std::vector<Mob> mobs; std::vector<Loot> loot; std::vector<Crescent> crescents; float mobT = 6; /* bis zum naechsten Wesen */ bool peaceful = false; // friedlich: nachts kommen keine Wesen
	std::vector<Pot> pots; std::vector<Pool> pools; RangeState range;
	Module mod; // Regelmodule, siehe Module.h
	uint32_t seed = 7; bool authority = true;

	int ich = 0; FernStand fern; bool fernDa(V3 p) const; /* false: hier liegt ein Ort, der gerade nicht gebaut ist */ bool fernReist(int pl) const; /* Vorhang zu */ Fern fernZiel(const Player& P) const; void fernBauen(Fern f, bool alles); void tickFern(float dt); // ich: wer hier zuschaut, siehe FernBau.h
	void init(bool withAO);
	int addPlayer(const std::string& id, const std::string& name);
	void tick(float dt);

	// Handlungen
	void interacts(int pl, std::vector<Interact>& out) const;
	const Interact* best(int pl, std::vector<Interact>& buf) const;
	void ringBell(int tower) { if (tower >= 0 && tower < 3 && bellT[tower] > .3f) { bellT[tower] = 0; bellSwing[tower] = 1; } } // Schwung der Glocke; bei Gaesten loest ihn das Klangereignis aus
	bool use(int pl, const std::string& id, int arg = 0);
	void useHold(int pl, const std::string& id, float dt); float holdShare(const std::string& id) const; // gehaltene Handlung 0..1, -1: ohne Ende
	bool act(int pl, const char* quest, int arg = 0);
	bool buy(int pl, const std::string& upgrade);
	bool order(int pl, const Order& o);  // geprueft: Reichweite, Kosten, Voraussetzungen

	// Kraefte
	bool hasPower(int pl, Power p) const;
	void learn(int pl, Power p);
	void castInput(int pl, bool down, bool held, float dt); // aim/eye im Player gesetzt
	void tickPowers(float dt);

	// Nachtwache, siehe Combat.cpp
	bool hasBlade(int pl) const { return pl >= 0 && pl < int(players.size()) && f.has("p." + players[size_t(pl)].id + ".klinge"); }
	int bladeLevel() const { return f.has("a.morgenklinge") ? 2 : f.has("a.schliff") ? 1 : 0; }
	V3 errandGoal(int pl) const;
	float maxLight() const { return kLights + (f.has("faden.ende") ? 1.f : 0.f) + (f.has("a.daemmerfutter") ? 2.f : 0.f) + (f.has("nyxar.besiegt") ? 1.f : 0.f) + (f.has("aurelion.befreit") ? 1.f : 0.f) + (int(f.has("freund.valdoria")) + int(f.has("freund.dreistegen")) + int(f.has("freund.seraphina")) + int(f.has("freund.nocthollow")) >= 2 ? 1.f : 0.f); }
	bool armed(int pl) const;        // eine Waffe zur Hand: die Klinge aus der Zimmerei oder gefundene Ausruestung
	void fightInput(int pl, bool press, bool held, bool wave, float dt) { FightKeys k; k.light = press; k.lightHeld = held; k.skill = wave ? 3 : 0; fightKeys(pl, k, dt); }
	void fightKeys(int pl, const FightKeys& k, float dt); // eigene Figur: waehlt den naechsten Zug
	bool beginStrike(int pl, Strike s, V3 dir, bool moves);
	void dropLoot(const Mob& b); // Splitter, Seide, Eisen
	void tickFight(float dt); bool mobHour() const { return hour > 20.3f || hour < 5.3f; }
	float refuge(V3 p) const;        // 1: im Schein einer Laterne oder am Dorfplatz, dort bleiben die Wesen draussen
	size_t firstBuiltLight() const { return baseLights; } // ab hier stammen world.lights aus Ausbauten
	int lureWave() const { return int(f.get("lockfeuer") + .5f); } const char* lureWhy() const; bool lureStart(int pl); float lureT = 0; int lureLeft = 0; // Lockfeuer, siehe Watch.cpp
	int beastKnown(Kin k) const; /* Naturbuch: 0 nie gesehen .. 4 alles beobachtet */ void bornFauna(); Beast* beastById(int id); void faunaSeed(uint32_t s) { faunaRng = Rng(s); } void sensed(Beast& b) { sense(b, .05f); } // Tiere neu verteilen, passend zur Tageszeit
	bool mobSpot(V3 c, float r0, float r1, V3& out); /* freier Boden fuer ein Wesen im Ring um c */ Mob* spawnMob(MobKind k, V3 p); float strikeMob(Mob& b, int pl, float dmg, V3 dir, float push); Took wound(int pl, float n, V3 dir, float push, bool dodge = true); /* n: Lichter, schon verrechnet */
	bool nyxStrike(int pl, float radius, V3 at, float dmg); bool nyxUse(int pl, const std::string& id, V3 at, bool& ok); bool hitNyx(int pl, float dmg, float stagger, V3 at, V3 dir); void nyxMove(NyxMove m, float t0 = 0); void tickBoss(float dt); // Nyxar, siehe Boss.cpp
	bool aurStrike(int pl, float radius, V3 at, float dmg); bool aurUse(int pl, const std::string& id, V3 at, bool& ok); bool hitAur(int pl, float dmg, float stagger, V3 at, V3 dir); float aurReach(V3 at, V3* where = nullptr) const; void aurMove(AurMove m, float t0 = 0); void tickAurelion(float dt); // siehe Aurelion.cpp
	void feel(const GameEvent& e, int local); // Gast: Rueckstoss und Heimkehr an der eigenen Figur

	// Treffer aller Waffen, Hueter und Wesen, siehe Hurt.h
	void foes(std::vector<Foe>& out) const;            // alles, was gerade angreifbar ist
	float strike(const Foe& t, const Hit& h);          // eine Figur trifft: Stufe und Schwachstelle verrechnen; liefert den Schaden, 0: nichts
	float land(int pl, float raw, int foe, V3 at, V3 dir, bool crit = false, float soft = 1); // Rohschaden mit Stufe, Ausruestung und Volltreffer. soft: so viel davon geht gerade durch (soft() des Ziels); steht nur in der gezeigten Zahl, abziehen muss es das Ziel
	int foeLevel(const Mob& b) const;                  // Nachtwesen wachsen mit den Figuren in der Naehe, bis kMobCap; 0 ohne Blatt
	Took maul(V3 from, int level, int pl, float n, V3 dir, float push, bool dodge = true); // bite, kurz geschrieben; from: Ort des Angreifers
	Took bite(int pl, const Bite& b);                  // eine Figur wird getroffen: Ausweichen, Abwehr, Schutz, Stufe
	void touchBoxes() { boxesDirty = true; }           // bewegliche Kollision eines Moduls hat sich geaendert

	// Lichtkruege und Wurfbahn, siehe Toss.cpp
	int jugs(int pl) const; int bagCap() const { return kBag + (f.has("a.wurfbahn") ? 3 : 0); } bool tossFree(int pl) const;
	const char* tossWhy(int pl) const; // nullptr: jetzt moeglich, "": gerade nicht, sonst der Grund
	V3 tossHand(int pl) const; V3 tossTarget(int pl) const; void tossPath(V3 p, V3 v, std::vector<V3>& pts, V3& end, V3& n) const;
	bool toss(int pl, V3 target); // Gast: nur die eigene Bewegung, den Krug wirft der Gastgeber
	void addPool(V3 at, V3 n, const std::string& how);

	// Himmelsband. Fakten: band (Strecke + 1), band.alt (altes Band, solange es noch traegt), band.von (Turm, von dem aus gewoben wurde)
	int bandRoute() const { return int(f.get("band")) - 1; } int bandOld() const { return int(f.get("band.alt")) - 1; }
	bool bandCarries(int route) const; bool bandBusy(int route) const; bool weaveBand(int pl, int from, int to); const char* bandWhy(int from, int to) const; // nullptr: moeglich, "": liegt schon hier
	Xf sledPose() const;

	// Frachtpaket am Drachen. Fakten: paket.ab (Ankunft in Stunden seit Spielbeginn), paket.zahl (geholte Pakete)
	// Auftakt der Geschichte, siehe Story.cpp
	TaleState tale; void taleFeel(const GameEvent& e); bool taleChoice() const; void taleBegin(int i); float taleDusk(V3 cam) const; float sagaDusk(V3 cam) const; // Nachklaenge, siehe Tale.cpp
	void storyFeel(const GameEvent& e); /* Gast: Szene mit eigener Uhr starten */ void storyRing(const GameEvent& e); /* welcher Kristall klingt */ bool kiteTale() const; Xf kiteTalePose() const; float skyOpen() const; // 0 verborgen, 1 Elysara ist sichtbar, 2 die Wassersaeule steht

	bool parcelThere() const; bool parcelAim(int pl) const; /* zielt der Spieler darauf, in Reichweite und mit freier Sicht? */ void parcelDrop(const char* why);

	// Bauen
	void checkAnnex(int variant, V3 p, float yaw, std::vector<BuildProblem>& out, int pl = 0) const;
	V3 snapAnnex(int variant, V3 p, float yaw) const;
	void seekWay(FootSearch& s, int variant, V3 p, float yaw) const; // sucht den Fussweg zu einem geplanten Anbau
	bool placeAnnex(int pl, int variant, V3 p, float yaw, BuildProblem* why, int color = 0);
	bool removeAnnex(int pl, int id);
	bool checkFurn(const std::string& kind, V3& p, float yaw, std::string* why) const;
	bool placeFurn(int pl, const std::string& kind, V3 p, float yaw, std::string* why);
	bool removeFurn(int pl, int id);
	bool undo(int pl);
	void npcPlace(Npc& n); void npcByClock(Npc& n); void settle(); bool trial = false; // Zugezogene auf fertige Haeuser verteilen; trial: nur Probebau
	void rebuild();  // Gebautes mit Kollision, danach restock()
	void restock();  // nur sichtbare Ware, Beete und Tafel; ohne Kollision
	void refresh();  // vergleicht Fakten mit dem Gebauten und baut noetigenfalls neu
	int annexAt(V3 p) const;

	// Drachen, Orte, Zeit
	Xf kitePose() const; bool kiteVisible() const;
	bool introLocks() const { return intro && introT < 4.5f; } // danach gehoert die Figur dem Spieler
	bool zuschaut() const { return introLocks() || mod.film.sicht; } // Vorspann oder Filmszene: Anzeige aus, die Tasten gehoeren nicht der Figur
	bool introSkip() { if (!introLocks()) return false; introT = 4.5f; return true; }
	RayHit aimRay(V3 o, V3 d, float maxT) const; // Zielstrahl der Kraefte: geht durch Gelaender, nicht durch Tueren, Fenster und Fahrzeuge
	void hookTick();
	Xf gondolaPose(int i = 0) const; static bool gondolaHolds(const Xf& g, V3 p) { const V3 l = g.toLocal(p); return std::fabs(l.x) < 1.5f && std::fabs(l.y) < 1.f && l.z > -.5f && l.z < 1.8f; }
	bool night() const { return hour < 6.3f || hour > 19.7f; }
	float sun() const;              // 0 Nacht .. 1 Tag
	float rainAt(V3 p) const, wetAt(V3 p) const, cloudAt(V3 p) const; // Grosswetter im Tal, draussen je Gebiet ein eigenes; Himmel und Tiefe bleiben trocken, siehe Region.cpp
	float eclipse(V3 cam) const { return std::max(std::max(taleDusk(cam), sagaDusk(cam)), aur.dusk() * smooth(420, 160, distXY(cam, kCrown)) * smooth(150, 250, cam.z)); } // Sonnenfinsternis rund um das Sonnenrad, in der Erinnerung an den Schnitt und ueberall, solange der Mond vor der Sonne steht (Akt IV). Nur fuers Bild
	V3 sunDir() const;              // Richtung zur Sonne (nachts: Mond)
	bool npcHere(const Npc& n) const; V3 npcStand(const Spot& s, bool fest = false /* ohne Pflanzen: dasselbe Ergebnis, Test «Ladezeit» */) const; // Ilda kommt erst, wenn der Ofen geraucht hat
	const char* feastWhy() const;     // nullptr: jetzt moeglich, "": nicht anbieten
	Spot feastSpot(const Npc& n) const; bool kilnOccupied() const; bool lightKiln(int pl);
	void skipTo(float h);             // schlafen: Produktion und Beete laufen weiter
	int npcIndex(const std::string& n) const; int doorIndex(const std::string& id) const;
	bool imKampf(int pl) const; // ein Hueter kaempft oder ein Nachtwesen ist hinter der Figur her
	MoveEnv env() const; MoveEnv env(int pl) const; // die zweite samt Gabe des Volkes

	// Speichern: Text mit Pruefsumme. snapshot = gemeinsamer Zustand ohne Figuren (Koop).
	std::string save() const; bool load(const std::string& s, std::string* err = nullptr);
	static bool summary(const std::string& s, std::string& text); // Kurzbeschreibung eines Spielstands; false: beschaedigt
	static bool card(const std::string& s, const std::string& me, SaveCard& c, std::string* err = nullptr); // prueft den ganzen Inhalt, siehe SaveCard.cpp
	static std::string strip(const std::string& s, const std::string& me); // Fassung zum Weitergeben: nur die eigene Figur, neue Pruefsumme; leer: unlesbar
	static std::string claim(const std::string& s, const std::string& me); // Stand von einem anderen Rechner: fehlt die eigene Figur, wird es die erste darin (die des Gastgebers); sonst unveraendert
	std::vector<std::string> later; // Zeilen einer neueren Fassung: unverstanden, aber beim Speichern wieder dabei
	std::string snapshot() const; bool applySnapshot(const std::string& s);
	void emit(EvKind k, int pl, V3 p, std::string a, std::string b = {}, float v = 0, V3 d = {}) { events.push_back({k, pl, p, std::move(a), std::move(b), v, d, -1}); }
	void errandHunt(const std::string& mob, V3 at); void errandBuy(int pl, const std::string& post, V3 at); void errandTick(); // Bitten: Jagd, Handel, Warten
private:
	friend struct GameTest;
	size_t baseTris = 0, baseDoors = 0, baseDyn = 0, baseNav = 0, baseLights = 0; std::vector<std::vector<int>> baseLinks; int nextId = 1; bool boxesDirty = true; uint64_t wacheHueter = 0; /* wer beim letzten Mal wach war: sein Schlafkasten muss weg, sobald er aufsteht */
	struct Undo { bool annex; int id; std::string cost; }; std::vector<Undo> undoStack; float prodT = 0; std::string lastStep; std::vector<Updraft> tmp;
	Geo structGeo; uint64_t keyStruct = 0, keyStock = 0; uint64_t modKey() const; using AddFn = std::function<void(const char*, const char*, V3, float, bool, float, const char*)>; using QuestFn = std::function<void(const char*, const char*, V3, float, float)>;
	bool seatFree(const Seat& s, int pl) const; void tickBath(float dt); void bathHours(float dh); void bathInteracts(int pl, const AddFn& add) const; bool bathUse(int pl, const std::string& id, V3 at, bool& ok);
	uint8_t potId = 0; void tickToss(float dt); void burst(Pot& q, V3 at, V3 n, const char* how); void hitDisc(Pot& q, int i); void rangeStart(int pl); void tickRange(float dt); void tossInteracts(int pl, const AddFn& add) const; bool tossUse(int pl, const std::string& id, V3 at, bool& ok);
	Rng faunaRng{5}; float watchT[4][size_t(Kin::Count)] = {}, bookT = 0; void tickFauna(float dt); void tickBeast(Beast& b, float dt); void flyBeast(Beast& b, float dt); void sense(Beast& b, float dt); void guard(Beast& b); void leadOn(Beast& b, float dt); void nextMood(Beast& b); void setMood(Beast& b, Mood m, float len); void flee(Beast& b, V3 from); void warnHerd(Beast& b, V3 from); bool caught(Beast& q);
	bool pad(const Beast& b, V3 q, V3& o) const; bool padNear(const Beast& b, V3 c, float r, V3& o); bool walkTo(Beast& b, V3 g, float speed, float dt); bool leapTo(Beast& b, V3 q, float high); void settle(Beast& b, float dt); void track(Beast& b); void strikeBeast(Beast& b, int pl, float dmg, V3 dir);
	void nyxInteracts(int pl, const AddFn& add) const; bool hallNear = false, hexBusy = false; void aurInteracts(int pl, const AddFn& add) const; bool crownNear = false;
	void errandNext(int pl, int i, V3 at); bool errandTalk(int pl, const std::string& name, V3 at); void errandInteracts(int pl, const AddFn& add) const; bool errandUse(int pl, const std::string& id, V3 at, bool& ok); // Bitten der Dorfleute, siehe Errand.cpp
	void tickGrove(float dt); void turnMirror(int pl, int i, float dt); void groveInteracts(int pl, const AddFn& add) const; bool groveUse(int pl, const std::string& id, V3 at, bool& ok); // Lichtbaum, siehe Grove.cpp
	void tickTale(float dt); void taleInteracts(int pl, const AddFn& add) const; bool taleUse(int pl, const std::string& id, V3 at, bool& ok);
	struct RegionWalk { float push = 0 /* Gegenwind am Tor, 0..1 */, stormT = 0, inT = 0; int at = -1; }; std::vector<RegionWalk> regionWalk; float regionT = 0; // Tore, Rastlichter, Entdecken: RegionRest.cpp
	void tickRegions(float dt); void regionHold(int pl, V3 from, float dt); void regionInteracts(int pl, const AddFn& add) const; bool regionUse(int pl, const std::string& id, V3 at, bool& ok); bool mapUse(int pl, const std::string& id, int sheet, V3 at); void tickMap(int pl); /* Karte.cpp */ bool regionTravel(int pl, int to);
	void tickStory(float dt); void storyInteracts(int pl, const AddFn& add) const; bool storyUse(int pl, const std::string& id, V3 at, bool& ok); bool storyEcho(int pl, V3 p);
	void tickRides(float dt); float lureAway = 0; void tickLure(float dt); Rng mobRng{977}; uint8_t mobId = 0, lootId = 0; std::vector<Contact> mobCs;
	void mobWind(int pl, V3 at, V3 d); void mobWater(int pl, V3 at, float q); void mobFrost(V3 at); void tickFighter(int pl, float dt); void strikeHits(int pl, float radius, V3 at); void tickCrescents(float dt); void tickMob(Mob& b, float dt); void moveMob(Mob& b, float dt); void spawnNight(float dt); void tickLoot(float dt); void addCrescent(int pl, float w, float reach, float dmg);
	void produce(float dh, bool skip); void tickCraft(float dh, bool skip); void craftWork(float dh, bool skip); void dryLoft(); void ildaArrives(); void startFeast(int pl); void craftWind(V3 chest, V3 d); void craftWater(V3 at, float q); bool craftFrost(V3 at); bool craftRoot(V3 at); int aditStone(V3 chest, V3 target, V3 dir); bool aditEcho(int pl, V3 p); void aditFrost(V3 chest, V3 target, float dt); void tickAdit(float dt); void tickParcel(float dt); void parcelCatch(int pl); void aditWork(float dh, bool skip); void aditInteracts(int pl, const AddFn& add) const; bool aditUse(int pl, const std::string& id, V3 at); void craftInteracts(int pl, const AddFn& add, const QuestFn& quest) const; bool craftUse(int pl, const std::string& id, V3 at, bool& ok);
	void tickWater(float dt); void tickWeather(float dt); void tickNpcs(float dt); void tickDoors(float dt); void tickProduction(float dt); void tickGondola(float dt); void tickBand(float dt); void bandBoxes(std::vector<DynBox>& B) const; void aditBoxes(std::vector<DynBox>& B) const; void syncBoxes(); void syncUpdrafts();
	void serialize(std::string& o, bool withPlayers) const; bool parse(const std::string& s, bool withPlayers); bool adopt(SaveText& t, bool withPlayers);
	bool probeAnnex(Annex& a, V3& at); void addAnnexGeo(const Annex& a, Geo& g); void npcSchedule(Npc& n, float dt); void tickFolk();
};

} // namespace aether
