// Eine laufende Spielsitzung: Eingabe, Spiel, Darstellung, Oberflaeche, Spielstaende. Die Engine liefert nur Tasten,
// Bildgroesse und Dateien und zeigt danach, was hier entstanden ist.
#pragma once
#include "Aether/HeroStudio.h"
#include "Aether/Hud.h"
#include "Aether/Net.h"
#include <functional>
#include <memory>
#include <set>

namespace aether {

struct InputState {
	std::vector<std::string> press, release;   // Tastenkennungen dieses Bildes (Unreal-Namen)
	V2 mouse;                                  // Mausbewegung in Bildpunkten, y nach oben positiv
	V2 cursor; bool cursorMoved = false;       // Zeiger in Bildpunkten, falls sichtbar
	V2 left, right;                            // Controllersticks, y nach vorn/oben positiv
	bool touch = false;                        // die Eingaben dieses Bildes kommen vom Finger. Knoepfe melden «Finger_<Schluessel>» wie Finger_hieb, unabhaengig von der Tastenbelegung
	std::string typed; bool lost = false;      // lost: Fenster hat den Fokus verloren, alle Tasten loslassen
};
struct Files { std::function<bool(const std::string&, std::string&)> read; std::function<bool(const std::string&, const std::string&)> write; };

struct AETHERIACORE_API Session {
	Game g; Show s; Hud hud; Options o; Net net; Files files; std::string userId = "spieler", userName = "Du"; int local = 0;
	HeroStudio hero;                           // Baukasten: laeuft auf dem Titel in der leeren Welt, kein Spielstand ist dabei offen
	static constexpr float kFilmHalten = .85f; std::string filmK; float filmT = 0; void filmtaste(const InputState& in, float dt); // Taste waehrend einer Filmszene
	std::vector<HostReq> sys;                  // Wuensche an das Programm: Host, Join, Leave, Quit
	uint32_t epoch = 0;                        // steigt, wenn ein anderer Spielstand geladen wurde
	bool title = true; float fade = 1, wegT = 0;         // 1 schwarz

	void start(bool withAO, const Game* world = nullptr); // world: schon gebaute Welt uebernehmen, statt sie neu zu bauen
	void frame(float dt, const InputState& in, float w, float h);
	void newGame(const HeroDraft* d = nullptr); void studio(const std::string& slot = {}); /* leer: neues Spiel, sonst alter Stand ohne Held */ void named(); /* Name aus den Einstellungen an die eigene Figur */ bool save(const std::string& slot); bool load(const std::string& slot); void toTitle(); void saveOptions();
	bool wantsCursor() const { return hud.modal() && !pad; } bool wantsText() const { return hud.wantsText(); } // Textfeld aktiv: Zeichen nach typed, Buchstaben nicht als Tasten melden
	bool paused() const { return !title && hud.net.role == 0 && hud.modal() && !inBook(hud.page) && hud.page != Page::Pattern && hud.page != Page::Trade && hud.page != Page::Board && hud.page != Page::Kitchen && !(hud.page == Page::Talk && frageT < 1.3f); }
	bool kehrt = false; /* die eigene Figur dreht sich gerade zum Gegenueber */ float frageT = 0; // so lange liegt die Antwortseite schon offen: erst rueckt die Kamera die Gesichter darueber, dann haelt die Welt an
	bool down(Do d) const; bool usesPad() const { return pad; } bool usesTouch() const { return touch; }
	float sinceSave() const { return saveT; }
	MoveInput move; bool castHeld = false, castPress = false, strikeHeld = false, strikePress = false; FightKeys fk; // zuletzt gebildete Eingabe (Koop, Tests)
	void enterGuest(int index, V3 at, float yaw); void welcomed(); // vom Netz: Platz zugewiesen, Welt angekommen
	bool give(const std::string& order);         // Handlung aus der Oberflaeche in Textform (packOrder), gleicher Weg wie im Spiel
	bool command(const std::string& name, const std::string& value); // SessionCommand.cpp: alles aus der Oberflaeche, was keine Spielregel ist
	static const char* const kSlots[4];

private:
	std::set<std::string> held; bool pad = false, sprintOn = false; std::string blank; float rep = 0, saveT = 0, playT = 0; int repX = 0, repY = 0; bool castWas = false, strikeOn = false, touch = false, tossWas = false, tossArm = false, tossGo = false; int after = 0; std::string afterSlot; float quietT = 0; std::vector<std::string> late; /* im selben Bild gedrueckt und losgelassen: gilt ein Bild lang als gehalten */ std::vector<Cue> said; /* Klaenge der Steuerung, kommen nach Show::tick dazu */ float flick = 0, lockRest = 0; bool lockFree = true;
	std::string oldSlot; bool needsHero(const std::string& slot) const; void studioDone(); bool loadText(const std::string& t);
	void enter(); void fresh(); void slots(); void requests(); void apply(const Order& ord); HudInput hudInput(const InputState& in, float dt); bool hit(const InputState& in, Do d) const; bool aimAt(const InputState& in, float dt, bool free, LockView& foe);
};

} // namespace aether
