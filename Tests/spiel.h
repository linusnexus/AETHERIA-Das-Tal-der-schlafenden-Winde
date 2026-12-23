// Handgriffe fuer Spieltests: frischer Stand, laufen lassen, hinstellen, benutzen, zielen, wirken
#pragma once
#include "test.h"
#include "Aether/Game.h"
#include "Aether/Layout.h"
using namespace aether; using namespace aether::layout;
inline Game& fresh(bool withPlayer = true) { static Game g; static std::string s0; if (s0.empty()) { g = protoGame(); s0 = g.save(); } g.players.clear(); std::string e; if (!g.load(s0, &e)) CHECK(false, "Grundzustand: %s", e.c_str()); for (float& q : g.bellSwing) q = 0; g.events.clear(); g.hoursPerSec = 1 / 60.f; g.authority = true; g.intro = false; g.windmill = g.windmillV = g.flash = g.gateCold = 0; g.peaceful = true; /* Nachtwesen nur, wo ein Test sie ruft */ /* steht nicht im Spielstand; unter Windows laufen alle Tests im selben Prozess */ if (withPlayer) g.addPlayer("tester", "Tester"); return g; }
inline void run(Game& g, float s, float dt = 1 / 30.f) { for (float t = 0; t < s; t += dt) g.tick(dt); }
inline void tp(Game& g, V3 p, float yaw = 0, int pl = 0) { g.players[size_t(pl)].m.teleport(p + V3{0, 0, .05f}, yaw); g.players[size_t(pl)].in = {}; for (int i = 0; i < 12; ++i) g.players[size_t(pl)].m.tick(1 / 60.f, {}, g.env()); }
inline bool step(Game& g, V3 p, const char* id, int arg = 0) { tp(g, p); const bool ok = g.use(0, id, arg); if (!ok) { std::vector<Interact> b; g.interacts(0, b); std::string s; for (auto& i : b) s += i.id + (i.enabled ? " " : "(" + i.why + ") "); CHECK(false, "%s nicht moeglich bei (%.1f %.1f %.1f). Angebot: %s", id, g.players[0].m.p.x, g.players[0].m.p.y, g.players[0].m.p.z, s.c_str()); } return ok; }
inline void aimAt(Game& g, V3 t, int pl = 0) { Player& p = g.players[size_t(pl)]; const V3 c = p.m.p + V3{0, 0, 1.6f}; const V3 d = norm(t - c); p.eye = c - d * 1.f; p.aim = d; p.m.yaw = yawOf(d); }
inline bool cast(Game& g, Power pw, V3 t, float hold) { g.players[0].cast.sel = pw; aimAt(g, t); const float dt = 1 / 30.f; bool act = false; g.castInput(0, true, true, dt); for (float s = 0; s < hold; s += dt) { aimAt(g, t); g.castInput(0, false, true, dt); act |= g.players[0].cast.st == Cast::Active; g.tick(dt); } for (float s = 0; s < 1.f; s += dt) { g.castInput(0, false, false, dt); g.tick(dt); } return act; }
inline std::string shared(const std::string& s) { std::string o; size_t i = 0; while (i < s.size()) { size_t e = s.find('\n', i); if (e == std::string::npos) e = s.size(); const char k = s[i]; if (k != 'b' && k != 'p' && k != 'h') o += s.substr(i, e - i + 1); i = e + 1; } return o; } // ohne Figuren und Pruefsumme // Spielstand ohne Figuren und Pruefsumme
