// Oberflaeche: Spielanzeige, Gespraech, Tagebuch, Baumodus, Einstellungen, Spielstaende, Gemeinsames Spiel.
// Liest den Spielzustand, zeichnet in Ui und gibt Handlungen als Order (Spielregel) oder HostReq (Programm) zurueck.
#pragma once
#include "Aether/HudData.h"
#include "Aether/Show.h"
#include "Aether/Ui.h"

namespace aether {

enum class Page : uint8_t { None, Title, Menu, Journal, Options, Keys, Save, Load, Coop, Pattern, Trade, Talk /* Antwort in einer Szene */, Hero /* Baukasten, nur als Seite im Browser */, Land /* Grundstuecke */, End /* Abspann der Geschichte */, Map /* Karte */, Bag /* Tasche */, Traits /* Werte */, Skills /* Fertigkeiten, alle vier nur im Browser */, Board /* Dorfbrett mit den Kopfgeldern */, Kitchen /* Kochen am Feuer, nur im Browser */, Count };
inline bool inBook(Page p) { return p == Page::Journal || p == Page::Land || p == Page::Map || p == Page::Bag || p == Page::Traits || p == Page::Skills; } // Blaetter des Buchs: dazwischen wird geblaettert, die Welt laeuft weiter
AETHERIACORE_API const char* pageKey(Page p); AETHERIACORE_API bool pageOf(const std::string& key, Page& p); // Name einer Seite: titel, menue, tagebuch, einstellungen ... leer: keine
struct HudInput {
	V2 cursor; bool cursorMoved = false, click = false, held = false; int dx = 0, dy = 0, tab = 0; float wheel = 0;
	bool ok = false, back = false, pad = false, touch = false; // womit zuletzt gespielt wurde: Controller, Finger
	bool use = false, pause = false, journal = false, map = false, bag = false, build = false, compass = false, next = false, prev = false, rotate = false, undo = false, remove = false, tint = false;
	std::string key;                                    // gedrueckte Taste (fuer die Tastenbelegung)
	std::string typed; bool erase = false;              // Texteingabe
};
struct HostReq { enum K : uint8_t { New, Save, Load, Host, Join, Leave, Quit, Options, ToTitle } k; std::string s; };
struct SaveInfo { std::string slot, name, text; bool used = false, ok = true; };
struct NetInfo { int role = 0; /* 0 allein, 1 Gastgeber, 2 Gast */ std::string address, status; bool busy = false; };

struct AETHERIACORE_API Hud {
	Ui ui; Page page = Page::None; bool build = false, telescope = false, compass = true /* Ziel und Kompass stehen immer da, K blendet sie aus */, atPlans = false;
	float halten = 0; /* 0..1: so weit ist die Taste zum Ueberspringen gehalten */ void film(const Game& g);
	std::vector<Order> orders; std::vector<HostReq> req; std::vector<SaveInfo> saves; NetInfo net; Ghost ghost;
	std::string ask; /* Szene, deren Frage noch offen ist */ std::string board; /* Dorf, dessen Brett offen ist */ std::string post; /* Stelle der Handelsseite, laden.<dorf> */ int lot = -1; /* Grundstueck, an dessen Schild die Seite aufging, -1: Liste aus dem Tagebuch */ std::string useId; bool useHold = false; int lines() const { return int(dialog.size()); } int partner(const Game& g, int pl); // wer gerade mit der Figur spricht, -1 niemand

	void open(Page p); void close();
	void event(const Game& g, const GameEvent& e, int pl);
	void cue(const Cue& c, const Show& s);
	void toast(const std::string& t);
	void tick(const Game& g, const Show& s, Options& o, int pl, const HudInput& in, float dt, float W, float H);
	bool modal() const { return page != Page::None; }                 // Eingaben gehen an die Seite, nicht an die Figur
	int eyeView() const { return annexView() ? eyeSpot : 0; }             // 0 Vogelperspektive, 1 vor der Tuer, 2 im geplanten Raum
	bool wantsText() const { return typing != 0; }
	float scale = 1;                                                  // Zuschlag des Geraets: kleine Bildschirme brauchen groessere Schrift
	uint32_t outside = 0; bool isOut(Page p) const { return outside >> int(p) & 1; } // Bit je Seite: zeigt eine Oberflaeche ausserhalb (HTML im Browser), hier wird nur mitgerechnet. Page::None ist die Anzeige im Spiel
	bool annexView() const { return build && pick < kAnnexKinds; }              // Vogelperspektive statt Schulterblick
	bool placing() const { return build; }
	bool asking(const Game& g, int pl) const;                         // eine Szene wartet auf die Antwort dieser Figur
	const std::string& focused() const { return focus; }
	struct Item { std::string id; float x, y, w, h; bool horiz; bool vis = true; };
	const std::vector<Item>& items() const { return last; }
	int pick = 0;                                                     // Auswahl im Baumodus: 0..5 Anbauten und Haeuser, danach Moebel
	bool outBuild = false; std::string planText, planDrop;            // Baumodus zeichnet die Oberflaeche ausserhalb; was zur Stelle zu sagen ist, was die Schere treffen wuerde
	float yaw = 0; int tint = 0, eyeSpot = 0; std::string address = "192.168.0.10"; bool capture = false;

	HudFeed feed;                                                     // Daten fuer die HTML-Oberflaeche

private:
	friend struct HudFeed; friend int uiBefehl(Session&, const std::string&, const std::string&); V3 promptPos;
	std::vector<Item> cur, last; std::string focus, active, stepId, wantFocus; Page from = Page::None; int tab = 0; Do capDo = Do::Forward; int capSlot = 0; float openT = 0, threadY = -1, scroll = 0, scrollMax = 0, stepT = 0, powerT = 0, buildT = 0; V2 promptAt; float aimK = 0, promptK = 0; std::string promptId, promptText, promptWhy; Power lastSel = Power::Count; int typing = 0; /* 1 Adresse, 2 Name */ std::string confirm;
	struct Line { std::string who, text; V3 at; }; std::vector<Line> dialog; int gegen = -1; struct Note { std::string text; float t = 0; }; std::vector<Note> toasts, subs; struct Big { std::string title, text; float t = 0; }; std::vector<Big> bigs;
	std::string hint; float hintT = 0, lostT = 0, bestD = 1e9f, airT = 0, walk = 0; bool kicked = false, glided = false, climbed = false, cast = false; V3 lastP; float dtc = 0;
	FootSearch way; V3 wayAt; float wayYaw = 0; int wayPick = -1; uint32_t wayRev = 0; const HudInput* in = nullptr; Options* o = nullptr; bool calm = false;
	int item(const std::string& id, float x, float y, float w, float h, bool horiz = false); // Bit 0 Fokus, Bit 1 ausgeloest
	void nav(); std::string keyFor(Do d) const; float hintRow(const std::vector<std::pair<Do, std::string>>& k, float x, float y, float size, int align); float rich(const std::string& t, float x, float y, float size, bool mid);
	bool project(const Show& s, V3 p, V2& q) const; void hintText(const std::string& id, const std::string& text);
	float bossBar = 1, lockT = 0; float occR = 0, stackY = 1e9f, stackX = 0; float notes(float base); struct Gain { std::string item; int n = 0; float t = 0; }; std::vector<Gain> gains; struct Pop { V3 p; int n = 0; bool hot = false; float t = 0; }; std::vector<Pop> pops; float pouchK = 0, pouchPing = 9; int pouchWas = 0; /* Lichtkruege in der Tasche */ void tossBar(const Game& g, const Show& s, int pl, float x); float fightK = 0, sideR = 0, sideTop = 1e9f, nudge = 0; /* rechter Rand und Oberkante der Zeilen unten links; der Handlung weicht nudge aus */ int dashed = 0, struck = 0, spun = 0; float fightBar(const Game& g, const Show& s, int pl); void powers(const Game& g, int pl);
	void play(const Game& g, const Show& s, int pl); void compassBar(const Game& g, const Show& s, int pl); void buildBar(const Game& g, const Show& s, int pl); void hints(const Game& g, int pl); void glass(const Game& g, const Show& s, int pl);
	void pages(const Game& g, const Show& s, int pl); bool menuRow(const std::string& id, const std::string& t, float x, float& y, float w, float size, bool on = true);
	void pageTitle(); void pageTalk(const Game& g, int pl); void pageEnd(const Game& g); void pageBook(const Game& g, float x, float y0, float w, float y1); /* HudSaga.cpp */ void pageJournal(const Game& g, int pl, float x, float y, float w, float h); void pageAsks(const Game& g, int pl, float x, float y0, float w, float y1); void pageNature(const Game& g, float x, float y0, float w, float y1); void pageBuild(const Game& g, int pl, float x, float y0, float w, float y1); void pageOptions(float x, float y, float w, float h); void pageKeys(float x, float y, float w, float h); void pageSaves(bool save, float x, float y, float w, float h); void pageCoop(const Game& g, float x, float y, float w, float h); void pagePattern(const Game& g);
	void pattern(int i, float x, float y, float w, float h); bool shown(float y, float h, float y0, float y1) const { return y >= y0 - .5f && y + h <= y1 + .5f; }
};
AETHERIACORE_API const char* annexName(int variant); AETHERIACORE_API std::string costText(const std::string& cost);  // "4 Lärchenbretter, 1 Brückenseil"
AETHERIACORE_API std::string clockText(float hour);
// Listen des Tagebuchs, fuer beide Oberflaechen (HudPages.cpp)
AETHERIACORE_API const std::vector<std::pair<const char*, const char*>>& milestones(); // Fakt, Satz
AETHERIACORE_API const char* kinTrace(Kin k); AETHERIACORE_API std::string kinHabit(Kin k);

} // namespace aether
