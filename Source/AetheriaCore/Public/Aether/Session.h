// Eine laufende Spielsitzung: Eingabe, Spiel, Darstellung, Oberflaeche, Spielstaende. Die Engine liefert nur Tasten,
// Bildgroesse und Dateien und zeigt danach, was hier entstanden ist.
#pragma once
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
	std::string typed; bool lost = false;      // lost: Fenster hat den Fokus verloren, alle Tasten loslassen
};
struct Files { std::function<bool(const std::string&, std::string&)> read; std::function<bool(const std::string&, const std::string&)> write; };

struct AETHERIACORE_API Session {
	Game g; Show s; Hud hud; Options o; Net net; Files files; std::string userId = "spieler", userName = "Du"; int local = 0;
	std::vector<HostReq> sys;                  // Wuensche an das Programm: Host, Join, Leave, Quit
	uint32_t epoch = 0;                        // steigt, wenn ein anderer Spielstand geladen wurde
	bool title = true; float fade = 1;         // 1 schwarz

	void start(bool withAO, const Game* world = nullptr); // world: schon gebaute Welt uebernehmen, statt sie neu zu bauen
	void frame(float dt, const InputState& in, float w, float h);
	void newGame(); bool save(const std::string& slot); bool load(const std::string& slot); void toTitle(); void saveOptions();
	bool wantsCursor() const { return hud.modal() && !pad; }
	bool paused() const { return !title && hud.net.role == 0 && hud.modal() && hud.page != Page::Journal && hud.page != Page::Pattern; }
	bool down(Do d) const; bool usesPad() const { return pad; }
	float sinceSave() const { return saveT; }
	MoveInput move; bool castHeld = false, castPress = false, strikeHeld = false, strikePress = false, wavePress = false; // zuletzt gebildete Eingabe (Koop, Tests)
	void enterGuest(int index, V3 at, float yaw); void welcomed(); // vom Netz: Platz zugewiesen, Welt angekommen
	static const char* const kSlots[4];

private:
	std::set<std::string> held; bool pad = false, sprintOn = false, ready = false; std::string blank; float rep = 0, saveT = 0, playT = 0; int repX = 0, repY = 0; bool wasUse = false, castWas = false, strikeWas = false, tossWas = false, tossArm = false, tossGo = false; int after = 0; std::string afterSlot; float quietT = 0;
	void enter(); void fresh(); void slots(); void requests(); void apply(const Order& ord); HudInput hudInput(const InputState& in, float dt); bool hit(const InputState& in, Do d) const;
};

} // namespace aether
