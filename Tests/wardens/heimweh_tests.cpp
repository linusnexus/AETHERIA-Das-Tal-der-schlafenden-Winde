// Heimweh: verrammelt haelt es dicht, nur ausser Atem steht die Tuer offen
#include "kampf.h"
using namespace kampf;

TEST(heimweh_atem, "Heimweh: verrammelt oeffnet es die Tuer nur nach Hinsetzen, Rennen und Einsaugen") {
	const int i = wardenIndex("heimweh"); const WKit& k = *wardenKit(i); int offen = 0;
	for (size_t mv = 0; mv < k.moves.size(); ++mv) { const WMove& M = k.moves[mv]; if (M.tags & kWAide) continue; Game& g = arena(i, wardenLevel(i, 1)); WardenFight& w = *g.mod.hueter.find(i); w.phase = 3; w.hp = w.full * .3f; w.seal = 2; w.need = 4; w.target = 0; V3 s = w.home + V3{11, 0, 0}; s.z = g.world.ground(s + V3{0, 0, 40}); tp(g, s, 0); w.yaw = 0; g.mod.hueter.act(g, w, int(mv)); w.hold = 0; w.folge = 99; bool atem = false; float tuer = 0;
		for (float t = 0; t < M.len() - .1f; t += 1 / 60.f) { g.players[0].fight.light = g.maxLight(); g.events.clear(); g.tick(1 / 60.f); const WardenFight* q = g.mod.hueter.find(i); if (!q || q->st != WSt::Act) { CHECK(false, "heimweh.%s bricht nach %.2f s ab", M.key, double(t)); break; } atem |= q->gap(); tuer = std::max(tuer, q->x[2]); }
		const bool soll = M.tags & kWGap; offen += soll; CHECK(atem == soll, "heimweh.%s: Luecke %d, erwartet %d", M.key, int(atem), int(soll)); CHECK(soll ? tuer > .8f : tuer < .2f, "heimweh.%s: Tuer %.2f", M.key, double(tuer)); }
	CHECK(offen == 4, "%d Zuege kosten Atem", offen);
}
