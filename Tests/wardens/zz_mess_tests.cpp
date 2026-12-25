#include "kampf.h"
using namespace kampf;
TEST(eldorn_mess, "Mess: Eldorn") {
	const int i = wardenIndex("eldorn"); std::map<std::string, std::pair<int, float>> weh; int won = 0; float sum = 0; const int N = std::getenv("NN") ? atoi(std::getenv("NN")) : 8;
	for (int r = 0; r < N; ++r) { Game& g = arena(i, 100); g.mod.hueter.rng = Rng(uint32_t(100 + r)); Bot b; b.skill = .95f; b.rng = Rng(uint32_t(r + 1)); float t = 0, alt = g.players[0].fight.light; std::string ph; int p0 = 1;
		for (; t < 600; t += 1 / 60.f) { WardenFight* w = g.mod.hueter.find(i); if (!w || w->st == WSt::Down || g.players[0].fight.down > 0) break; if (w->phase != p0) { p0 = w->phase; ph += " P" + std::to_string(p0) + "@" + std::to_string(int(t)); } std::map<int, std::string> zs; for (auto& z : w->zones) if (z.t > -.05f) zs[z.id] = std::string(w->kit().moves[z.mv].key) + (z.by ? "*" : ""); act(b, g, 0, *w, 1 / 60.f); g.players[0].m.events.clear(); g.events.clear(); const std::string mv = w->move() ? w->move()->key : "-"; g.tick(1 / 60.f); const float l = g.players[0].fight.light; for (auto& e : g.events) if (e.a == "getroffen") { std::string s = zs.empty() ? "?" + mv : zs.begin()->second; auto& q = weh[s]; ++q.first; q.second += alt - l; } alt = l; }
		WardenFight* w = g.mod.hueter.find(i); const bool win = w && w->st == WSt::Down; won += win; sum += t; printf("  %s %.0f s Rest %.2f Phase %d%s\n", win ? "SIEG" : "tot", double(t), double(w ? w->share() : -1), w ? w->phase : 0, ph.c_str()); }
	printf("  %d von %d, %.0f s, Licht %.1f\n", won, N, double(sum / float(N)), double(arena(i, 100).maxLight())); for (auto& q : weh) printf("   %-10s %d mal, %.2f Licht\n", q.first.c_str(), q.second.first, double(q.second.second / float(q.second.first)));
}
