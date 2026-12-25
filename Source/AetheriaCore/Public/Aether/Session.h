// Eine laufende Spielsitzung: Eingabe, Spiel, Darstellung, Oberflaeche, Spielstaende. Die Engine liefert nur Tasten,
// Bildgroesse und Dateien und zeigt danach, was hier entstanden ist.
#pragma once
#include "Aether/Hud.h"
#include "Aether/Net.h"
#include <functional>
#include <map>
#include <memory>
#include <set>

namespace aether {

struct InputState {
	std::vector<std::string> press, release;   // Tastenkennungen dieses Bildes (Unreal-Namen)
	V2 mouse;                                  // Mausbewegung in Bildpunkten, y nach oben positiv
	V2 cursor; bool cursorMoved = false;       // Zeiger in Bildpunkten, falls sichtbar
	V2 left, right;                            // Controllersticks, y nach vorn/oben positiv
	std::string typed; bool lost = false;      // lost: Fenster hat den Fokus verloren, alle Tasten loslassen
	bool touch = false;                        // die Eingaben dieses Bildes kommen vom Finger; Knoepfe melden Controllertasten
};
enum class Device : uint8_t { Keys, Pad, Touch }; // womit zuletzt gespielt wurde: bestimmt Hinweise und Zeiger
struct Files { std::function<bool(const std::string&, std::string&)> read; std::function<bool(const std::string&, const std::string&)> write; };

struct AETHERIACORE_API Session {
	Game g; Show s; Hud hud; Options o; Net net; Files files; std::string userId = "spieler", userName = "Du"; int local = 0;
	std::vector<HostReq> sys;                  // Wuensche an das Programm: Host, Join, Leave, Quit
	uint32_t epoch = 0;                        // steigt, wenn ein anderer Spielstand geladen wurde
	bool title = true; float fade = 1;         // 1 schwarz

	void start(bool withAO, const Game* world = nullptr); // world: schon gebaute Welt uebernehmen, statt sie neu zu bauen
	void frame(float dt, const InputState& in, float w, float h);
	void newGame(); bool save(const std::string& slot); bool load(const std::string& slot); void toTitle(); void saveOptions();
	bool wantsCursor() const { return hud.modal() && !pad; } bool wantsText() const { return hud.wantsText(); } // Textfeld aktiv: Zeichen nach typed, Buchstaben nicht als Tasten melden
	bool paused() const { return !title && hud.net.role == 0 && hud.modal() && !still() && hud.page != Page::Journal && hud.page != Page::Pattern; }
	bool still() const { return !title && hud.net.role == 0 && (hud.page == Page::Map || hud.page == Page::Bag); } // die Welt haelt an, das Bild lebt weiter: Man sieht sich beim Anziehen zu
	bool down(Do d) const; bool usesPad() const { return pad; } Device device() const { return touch ? Device::Touch : pad ? Device::Pad : Device::Keys; }
	void give(const Order& o) { apply(o); }      // Handlung aus der Oberflaeche, gleicher Weg wie im Spiel
	bool command(const std::string& name, const std::string& value); // SessionCommand.cpp: alles aus der Oberflaeche, was keine Spielregel ist
	float sinceSave() const { return saveT; }
	MoveInput move; bool castHeld = false, castPress = false, strikeHeld = false, strikePress = false, wavePress = false; // zuletzt gebildete Eingabe (Koop, Tests)
	void enterGuest(int index, V3 at, float yaw); void welcomed(); // vom Netz: Platz zugewiesen, Welt angekommen
	static const char* const kSlots[4];

private:
	std::set<std::string> held; std::vector<std::string> late; /* im selben Bild gedrueckt und losgelassen: gilt ein Bild lang als gehalten */ std::map<std::string, std::string> as; /* Controllertaste -> Kennung, unter der sie gedrueckt wurde */ bool pad = false, touch = false, shift = false, sprintOn = false, strikeOn = false, heavyOn = false; uint8_t skillOn = 0; std::vector<Cue> said; /* Klaenge der Steuerung, kommen nach Show::tick dazu */ float flick = 0, lockRest = 0; bool lockFree = true; std::string blank; float rep = 0, saveT = 0, playT = 0; int repX = 0, repY = 0; bool castWas = false, tossWas = false, tossArm = false, tossGo = false; int after = 0; std::string afterSlot; float quietT = 0;
	void enter(); void fresh(); void slots(); void requests(); void apply(const Order& ord); HudInput hudInput(const InputState& in, float dt); bool hit(const InputState& in, Do d) const; void layer(InputState& in); bool aimAt(const InputState& in, float dt, bool free, FoeView& foe);
};

} // namespace aether
