// Ormund: die Glockenbank laesst sich betreten, samt Kapelle. Kampf, Schutz und Gestalt pruefen hueter_tests und gestalt_tests.
#include "../kampf.h"
#include "../test.h"
#include "Aether/Arena.h"
#include "Aether/Game.h"
#include "Aether/Mover.h"
#include "Aether/Outland.h"
using namespace aether;

TEST(ormund_bank, "Ormund: die Glockenbank ist frei begehbar, die Kapelle hat Tuer, Innenraum und Rueckweg") {
	World w = protoGame().world; const ArenaDef* a = arenaOf("ormund"); if (!a) { CHECK(false, "kein Kampfplatz"); return; } size_t n = 0; for (const Geo& q : w.geos) if (q.id == "glockenbank") n = q.triangles(); CHECK(n > 10000 && n <= 61000, "%zu Dreiecke", n);
	MoveEnv e; e.world = &w; const Quat q = qYaw(a->yaw + kPi); const V3 c{a->p.x, a->p.y, a->z}; auto ort = [&](V3 l) { V3 p = c + rot(q, l); p.z = w.ground(p + V3{0, 0, 3.0f}); return p; }; Mover m; m.teleport(ort({0, 0, 0}) + V3{0, 0, .1f}, 0);
	auto geh = [&](V3 l, const char* wo) { const V3 z = ort(l); float t = 0; for (; t < 25 && len(flat(z - m.p)) > .35f; t += 1 / 30.f) { MoveInput in; in.wish = norm(flat(z - m.p)); in.look = in.wish; m.tick(1 / 30.f, in, e); } CHECK(len(flat(z - m.p)) <= .35f, "%s: haengt bei %.1f %.1f %.1f, noch %.1f m", wo, double(m.p.x), double(m.p.y), double(m.p.z), double(len(flat(z - m.p)))); };
	geh({28, 0, 0}, "vor die Tuer"); geh({32, 0, 0}, "durch die Tuer"); geh({35.5f, 0, 0}, "in die Kapelle"); geh({39.6f, 0, 0}, "durch die Bresche in den Turmsockel"); geh({35.5f, 0, 0}, "zurueck"); geh({28, 0, 0}, "hinaus");
	for (int i = 0; i < 12; ++i) { const float w0 = kTau * float(i) / 12; geh(rot(q.inv(), yawDir(w0) * 26.f), "rund um den Kampfkreis"); }
	int wege = 0; for (const LandWay& l : landWays()) for (size_t i = 1; i < l.pts.size(); ++i) { const V2 u = l.pts[i - 1] - a->p, v = l.pts[i] - a->p; if ((len(u) < 31) == (len(v) < 31)) continue; ++wege; const V2 innen = len(u) < len(v) ? u : v, aussen = len(u) < len(v) ? v : u; const V3 d = norm(V3{innen.x + aussen.x, innen.y + aussen.y, 0}); geh(rot(q.inv(), d * 26.f), "zum Tor"); geh(rot(q.inv(), d * 35.f), "durch das Ankertor"); geh(rot(q.inv(), d * 26.f), "wieder herein"); } CHECK(wege > 0, "kein Weg fuehrt hin");
}
TEST(ormund_strafe, "Ormund: wer nur wegrollt oder sich fern erholt, den holt die Kette, aufgerichtet schlaegt es zwoelf") {
	const int i = wardenIndex("ormund"); const WKit& k = *wardenKit(i); auto kampf_ = [&](int phase) -> Game& { Game& g = kampf::arena(i, wardenLevel(i, 1)); WardenFight& w = *g.mod.hueter.find(i); w.st = WSt::Idle; w.t = 0; w.rest = 99; w.phase = phase; w.called = uint8_t(phase); return g; };
	auto kommt = [&](Game& g, float zeit, const std::function<void(Player&, float)>& tut, const char* zug) { for (float t = 0; t < zeit; t += 1 / 60.f) { WardenFight* w = g.mod.hueter.find(i); if (!w) return false; if (w->act(zug)) return true; if (w->st == WSt::Idle) w->rest = std::max(w->rest, zug == std::string("fang") ? 99.f : 0.f); tut(g.players[0], t); g.events.clear(); g.tick(1 / 60.f); } return false; };
	CHECK(!kommt(kampf_(1), 6, [](Player& P, float) { P.fight.safe = 9; }, "fang"), "die Kette kommt ohne Grund");
	CHECK(kommt(kampf_(1), 6, [](Player& P, float t) { P.fight.safe = 9; if (std::fmod(t, .7f) < .017f) P.m.dashT = 0; }, "fang"), "dauerndes Ausweichen bleibt ohne Strafe");
	Game& g = kampf_(1); CHECK(kommt(g, 8, [&](Player& P, float) { P.fight.safe = 9; P.fight.calm = 9; P.fight.light = 2; const V3 c = g.mod.hueter.find(i)->p; P.m.p.x = c.x + 14; P.m.p.y = c.y; }, "fang"), "Erholen in der Ferne bleibt ohne Strafe");
	Game& h = kampf_(4); WardenFight& w = *h.mod.hueter.find(i); w.wait.fill(20); w.rest = .1f; int n = 0; for (int r = 0; r < 6; ++r) { WardenFight& q = *h.mod.hueter.find(i); h.mod.hueter.rng = Rng(uint32_t(r + 1)); q.st = WSt::Idle; q.t = 1; q.rest = .1f; q.wait.fill(20); n += kommt(h, 2, [](Player& P, float) { P.fight.safe = 9; }, "mitternacht"); } CHECK(n >= 4, "zwoelf Schlaege kamen nur %d von 6 Mal zu Beginn", n);
	int kette = 0; for (int r = 0; r < 24; ++r) { Game& q = kampf_(4); q.mod.hueter.rng = Rng(uint32_t(r + 1)); WardenFight& v = *q.mod.hueter.find(i); q.mod.hueter.act(q, v, k.move("rueckhand")); for (int t = 0; t < 150; ++t) { q.players[0].fight.safe = 9; q.events.clear(); q.tick(1 / 60.f); WardenFight& u = *q.mod.hueter.find(i); CHECK(!u.act("ramme"), "er rammt mit einem Turm, den es nicht mehr gibt"); if (u.st == WSt::Act && !u.act("rueckhand")) { ++kette; break; } } } CHECK(kette > 8 && kette < 24, "die Kette ist nicht wechselhaft: %d von 24", kette);
}
