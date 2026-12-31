// Ein Spieler am Rechner: Tasten hinein, Bild und Dateien heraus. Fuer Oberflaechen- und Mehrspielertests.
#pragma once
#include "Aether/Session.h"
#include "test.h"
#include <map>
#include <memory>
using namespace aether;
struct Desk { // ein Spieler am Rechner
	std::unique_ptr<Session> S = std::make_unique<Session>(); std::map<std::string, std::string> disk; bool full = false; float W = 1920, H = 1080; InputState in;
	Desk() { S->files.read = [this](const std::string& k, std::string& t) { const auto i = disk.find(k); if (i == disk.end()) return false; t = i->second; return true; }; S->files.write = [this](const std::string& k, const std::string& t) { if (full) return false; disk[k] = t; return true; }; S->start(false, &protoGame()); }
	Game& g() { return S->g; } Hud& hud() { return S->hud; } Facts& f() { return S->g.f; } Mover& m() { return S->g.players[size_t(S->local)].m; }
	void step(int k = 1) { for (int i = 0; i < k; ++i) { S->frame(1.f / 60.f, in, W, H); in.press.clear(); in.release.clear(); in.mouse = {}; in.typed.clear(); in.cursorMoved = false; } }
	void hold(const std::string& k) { in.press.push_back(k); step(); } void let(const std::string& k) { in.release.push_back(k); step(); } void tap(const std::string& k) { hold(k); let(k); step(); }
	void play(V3 p, float yaw = 0, float hour = 10) { S->newGame(); g().intro = false; g().hour = hour; g().hoursPerSec = 0; to(p, yaw); step(30); S->fade = 0; }
	void to(V3 p, float yaw) { m().teleport(p + V3{0, 0, .05f}, yaw); S->s.cam.reset(m()); S->s.cam.yaw = yaw; step(12); }
	void film() { for (int k = 0; k < 12 && g().mod.film.an; ++k) { hold("SpaceBar"); step(120); let("SpaceBar"); step(60); } } // laeuft ein Film, haelt man eine Taste, bis er uebersprungen ist
	bool text(const std::string& t) { for (const UiCmd& c : hud().ui.cmd) if (c.text.find(t) != std::string::npos) return true; return false; }
};
