// Heimweh: verrammelt haelt es dicht, nur ausser Atem steht die Tuer offen
#include "kampf.h"
using namespace kampf;

TEST(heimweh_atem, "Heimweh: verrammelt oeffnet es die Tuer nur nach Hinsetzen, Rennen und Einsaugen") {
	const int i = wardenIndex("heimweh"); const WKit& k = *wardenKit(i); int offen = 0;
	for (size_t mv = 0; mv < k.moves.size(); ++mv) { const WMove& M = k.moves[mv]; if (M.tags & kWAide) continue; Game& g = arena(i, wardenLevel(i, 1)); WardenFight& w = *g.mod.hueter.find(i); w.phase = 3; w.hp = w.full * .3f; w.seal = 2; w.need = 5; w.target = 0; V3 s = w.home + V3{11, 0, 0}; s.z = g.world.ground(s + V3{0, 0, 40}); tp(g, s, 0); w.yaw = 0; g.mod.hueter.act(g, w, int(mv)); w.hold = 0; w.folge = 99; bool atem = false; float tuer = 0;
		for (float t = 0; t < M.len() - .1f; t += 1 / 60.f) { g.players[0].fight.light = g.maxLight(); g.events.clear(); g.tick(1 / 60.f); const WardenFight* q = g.mod.hueter.find(i); if (!q || q->st != WSt::Act) { CHECK(false, "heimweh.%s bricht nach %.2f s ab", M.key, double(t)); break; } atem |= q->gap(); tuer = std::max(tuer, q->x[2]); }
		const bool soll = M.tags & kWGap; offen += soll; CHECK(atem == soll, "heimweh.%s: Luecke %d, erwartet %d", M.key, int(atem), int(soll)); CHECK(soll ? tuer > .8f : tuer < .2f, "heimweh.%s: Tuer %.2f", M.key, double(tuer)); }
	CHECK(offen == 5, "%d Zuege kosten Atem", offen);
}

TEST(heimweh_frisst, "Heimweh: Herdgeister vor der Tuer frisst es beim Einsaugen selbst, seitlich bleiben sie stehen") {
	const int i = wardenIndex("heimweh"); const WKit& k = *wardenKit(i); for (int seite = 0; seite < 2; ++seite) { Game& g = arena(i, wardenLevel(i, 1)); WardenFight& w = *g.mod.hueter.find(i); w.phase = w.called = 2; w.hp = w.full * .6f; w.target = 0; V3 s = w.home + V3{12, 0, 0}; s.z = g.world.ground(s + V3{0, 0, 40}); tp(g, s, 0); w.yaw = 0; g.mod.hueter.summon(g, w, k.guard[0]); const int n = w.guards(); CHECK(n == 4, "%d Herdgeister", n); for (WAide& a : w.aides) { a.st = WSt::Idle; a.t = 0; a.rest = 99; a.p = w.home + yawDir(seite ? 2.4f + .3f * float(a.id % 4) : -.3f + .2f * float(a.id % 4)) * 9.f; }
		g.mod.hueter.act(g, w, k.move("sog")); w.hold = 0; w.folge = 99; for (float t = 0; t < 3.4f; t += 1 / 60.f) { g.players[0].fight.light = g.maxLight(); g.players[0].fight.safe = 1; g.events.clear(); g.tick(1 / 60.f); } const WardenFight* q = g.mod.hueter.find(i); CHECK(q && (seite ? q->guards() == n : q->guards() <= 1), "seite %d: %d von %d uebrig", seite, q ? q->guards() : -1, n); }
}
TEST(heimweh_gier, "Heimweh: wer im Kampf trinkt, bekommt fast immer die Zunge") {
	const int i = wardenIndex("heimweh"); int zunge = 0; for (int r = 0; r < 12; ++r) { Game& g = arena(i, wardenLevel(i, 1)); WardenFight& w = *g.mod.hueter.find(i); g.mod.hueter.rng = Rng(uint32_t(5 + r * 13)); w.st = WSt::Idle; w.t = 0; w.rest = 9; w.target = 0; w.wait.fill(3); g.players[0].fight.safe = 1e9f; g.players[0].fight.light = 1.5f; V3 s = w.home + V3{10, 0, 0}; s.z = g.world.ground(s + V3{0, 0, 40}); tp(g, s, 0); w.yaw = 0; for (int c = 0; c < 10; ++c) g.tick(1 / 60.f); g.players[0].fight.light += 1.2f; for (int c = 0; c < 40; ++c) g.tick(1 / 60.f); const WardenFight* q = g.mod.hueter.find(i); zunge += q && q->act("zunge"); } CHECK(zunge >= 9, "nur %d von 12 Mal die Zunge", zunge);
}
