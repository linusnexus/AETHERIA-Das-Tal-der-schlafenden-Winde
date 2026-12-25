// Gespraech im Bild: Zeilen in lesbarem Takt, Antworten, Verlauf, Kamera ueber die Schulter, Sprechfahnen im Vorbeigehen.
// Nur Darstellung: Was gesagt wird und was eine Antwort bewirkt, entscheiden Quest, Folk, Story und Saga. Zurueck geht immer eine Order.
#pragma once
#include "Aether/Game.h"
#include <map>
#include <set>

namespace aether {
struct Show; struct Options; struct CamState; struct Barks;

// ------------------------------------------------------------------ Zeilen und Antworten
struct TalkLine { std::string who /* leer: Fund oder Brief */, text; V3 at; bool mine = false; /* die eigene Figur spricht */ };
struct TalkChoice { std::string text /* das sagt man */, hint /* leise darunter, darf leer sein */, why /* warum es gerade nicht geht, leer: geht */; Order ord; /* geht an Game::order, sobald gewaehlt; s darf leer sein: nur gesagt */ };
// Antwort anbieten: gehoert zu den eben gesagten Zeilen und erscheint, wenn sie gelesen sind. Reist als EvKind::Dialog und damit auch zum Gast.
AETHERIACORE_API void offer(Game& g, int pl, V3 at, const TalkChoice& c);
AETHERIACORE_API bool offered(const GameEvent& e, TalkChoice* out = nullptr); // ist dieses Ereignis eine Antwort und keine Zeile

// ------------------------------------------------------------------ Kamera
enum class TalkCut : uint8_t { None, Over /* ueber die eigene Schulter */, Near /* nah am Gesicht */, Back /* Gegenschuss: ueber die andere Schulter auf die eigene Figur */, Side /* von der Seite, beide im Bild */ };
struct TalkShot { bool on = false; TalkCut cut = TalkCut::None; V3 me, you; /* Augenpunkte beider Figuren */ uint32_t no = 0; /* steigt bei jedem Schnitt */ std::vector<V3> others; /* Koepfe daneben, die nicht im Weg stehen sollen */ };
struct AETHERIACORE_API TalkCam { // haengt am Ende von CamRig::tick, blendet hinein und heraus, schneidet dazwischen
	float k = 0; V3 pos; Quat rot; float fov = 40; TalkCut shown = TalkCut::None; float side = 1; // side: auf welcher Seite der Achse die Kamera bleibt
	void tick(float dt, const World& w, const TalkShot& in, const Options& o, CamState& out, bool& hideLocal);
	static bool frame(const World& w, const TalkShot& in, TalkCut cut, float side, float drift, V3& pos, Quat& rot, float& fov); // false: verstellt
private:
	uint32_t no = 0; float t = 0; V3 a, b;
};

// ------------------------------------------------------------------ Gespraech
constexpr int kTalkLog = 240;                 // so viele Zeilen merkt sich der Verlauf
constexpr float kTalkRate = 46.f;             // Zeichen je Sekunde, dazu kleine Pausen an Satzzeichen
struct TalkInput { bool ok = false, back = false, up = false, down = false; int choose = -1; }; // choose: Antwort unmittelbar angetippt
struct AETHERIACORE_API Talk {
	bool film = false;                        // der Browser schaltet es ein: Kamera, Halten, Antworten. Ohne bleibt das alte Gespraech der Hud
	std::vector<TalkLine> lines;              // lines[0] wird gerade gesagt
	std::vector<TalkChoice> choices; int pick = 0;
	struct Said { std::string who, text; int day = 0; float hour = 0; bool mine = false; }; std::vector<Said> log; // Verlauf, die neueste Zeile zuletzt
	float t = 0, open = 0;                    // Sekunden seit Beginn der Zeile; Oeffnung 0..1 der Anzeige
	int shown = 0, total = 0;                 // Zeichen (nicht Bytes), die schon dastehen
	uint32_t id = 0;                          // steigt mit jeder Zeile
	TalkShot shot; int npc = -1;              // wer gerade spricht oder zuhoert, -1: niemand im Bild

	bool on() const { return !lines.empty() || !choices.empty(); }
	bool asks() const { return lines.empty() && !choices.empty(); }          // wartet auf eine Antwort
	bool holds() const { return film && on(); }                              // haelt die Figur fest
	bool event(const Game& g, const GameEvent& e, int pl);                   // true: Zeile oder Antwort uebernommen
	void tick(const Game& g, const Show& s, const Options& o, int pl, const TalkInput& in, float dt, std::vector<Order>& out);
	void stage(Game& g, Show& s, int pl, const Barks& b, bool host, float dt) const; // Blick, Mund und Haltung beider Figuren
	void tap(int choice = -1) { tapped = choice < 0 ? 0 : choice + 1; }      // Finger oder Maus auf der Seite: weiter oder diese Antwort
	void end();                                                              // alles weg, der Verlauf bleibt
	static float when(const std::string& text, int glyph);                   // Sekunde, in der dieses Zeichen dasteht
	static int glyphs(const std::string& text);
private:
	int tapped = -1; float cutT = 9, farT = 0, light = -1; int nth = 0; bool wasMine = false; void next(const Game& g); void remember(const Game& g, const TalkLine& l); void turn(TalkCut c);
};

// ------------------------------------------------------------------ Sprechfahnen: ein Satz ueber dem Kopf, im Vorbeigehen
struct Bark { int npc = -1; std::string text; float t = 0, life = 3; V3 p; float k = 0; /* sichtbar 0..1 */ uint32_t id = 0; };
AETHERIACORE_API std::string barkFor(const Game& g, int npc, int pl, uint32_t seed); // passt zu Wetter, Stunde, Arbeit, Ereignissen; leer: schweigt
struct AETHERIACORE_API Barks {
	std::vector<Bark> now;                    // hoechstens zwei zugleich
	void tick(const Game& g, const Show& s, int pl, bool quiet, float dt); // quiet: Gespraech, Kampf oder Seite offen
private:
	std::map<int, double> last; std::map<int, uint32_t> turn; std::set<uint32_t> told; double hushed = 0; uint32_t ids = 0; std::vector<uint8_t> near_;
};

// JSON fuer Web/ui/gespraech.js. b, h: Bildgroesse in Punkten; Fahnen kommen als Bildanteile
AETHERIACORE_API std::string talkJson(const Talk& t);
AETHERIACORE_API std::string barksJson(const Barks& b, const Show& s, float w, float h);
AETHERIACORE_API std::string talkLogJson(const Talk& t);
} // namespace aether
