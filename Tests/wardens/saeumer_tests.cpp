// Der letzte Saeumer: Nebelleib (tote Laternen anzuenden, ihn in ihr Licht locken) und die begehbare Wechselstation
#include "../kampf.h"
#include "Aether/Arena.h"
#include "../../Source/AetheriaCore/Private/Wardens/Saeumer.h"
extern bool walkTo(World& w, Mover& m, const std::string& id, float limit, bool run);
using namespace kampf;

TEST(saeumer_nebel, "Säumer: Schläge gehen durch den Nebelleib, erst das Licht einer Laterne reisst ihn auf") {
	const int i = wardenIndex("saeumer"); Game& g = arena(i, 12); Wardens& H = g.mod.hueter; g.players[0].fight.safe = 1e9f; run(g, wardenKit(i)->wake + .4f); { WardenFight* w = H.find(i); CHECK(w && !w->warded(), "Schutz schon im ersten Abschnitt"); w->hp = w->full * wardenKit(i)->share(1) - 1; H.hurt(g, *w, 0, 5, 1, w->p, {1, 0, 0}); }
	auto halt = [&](float s, V3 wo) { int an = 0; for (float t = 0; t < s; t += 1 / 60.f) { WardenFight* w = H.find(i); if (!w) break; w->rest = 99; g.players[0].fight.safe = 1e9f; if (w->st == WSt::Act) { w->st = WSt::Idle; w->t = 0; } tp(g, wo, 0); g.events.clear(); g.tick(1 / 60.f); for (const GameEvent& e : g.events) an += e.a == "hueter.dampf" && e.b.rfind("saeumer.an.", 0) == 0; } return an; };
	const V3 fern = H.find(i)->home + V3{0, -20, .3f}; for (int k = 0; k < 20 && !(H.find(i)->warded()); ++k) halt(1, fern); WardenFight& w = *H.find(i); CHECK(w.warded() && w.art() == WSeal::Own, "kein Nebelleib im zweiten Abschnitt"); const float vorher = w.hp; H.hurt(g, w, 0, 50, 1, w.p, {1, 0, 0}); CHECK(w.hp > vorher - 26, "Schlaege treffen den Nebel voll: %.0f", double(vorher - w.hp));
	const int need = w.need; w.p = w.home; CHECK(halt(3, fern) == 0, "eine Laterne brennt von selbst"); const V3 l = saeumerLampe(w, 0); CHECK(halt(kLampeWarm + .3f, l + V3{.6f, 0, .2f}) == 1 && w.x[1] >= 2, "die Laterne geht nicht an: %.2f", double(w.x[1])); CHECK(w.need == need, "Licht allein bricht ihn schon");
	w.p = l + V3{1.5f, 0, 0}; for (int k = 0; k < 90 && w.need == need; ++k) { w.p = {l.x + 1.5f, l.y, w.p.z}; halt(1 / 30.f, fern); } CHECK(w.need == need - 1 && w.x[1] < 0, "im Licht verliert er nichts: noch %d", int(w.need));
}
TEST(saeumer_stall, "Wechselstation: vom Hof in den Stall und in die Kammer und zurück, gehend und rennend") {
	Game& g = fresh(); World& w = g.world; for (DynBox& b : w.col.boxes) b.on = false; const ArenaDef* a = arenaOf("saeumer"); CHECK(a, "kein Kampfplatz"); for (bool fast : {false, true}) { Mover m; m.teleport(w.nav.n[size_t(w.nav.find("saeumer.hof"))].p + V3{0, 0, .2f}, 0); for (const char* id : {"saeumer.tor", "saeumer.stall", "saeumer.kammer", "saeumer.tor", "land.saeumer"}) { if (!walkTo(w, m, id, 90, fast)) break; CHECK(std::fabs(m.p.z - w.nav.n[size_t(w.nav.find(id))].p.z) < .45f, "%s: Hoehe %.2f statt %.2f", id, double(m.p.z), double(w.nav.n[size_t(w.nav.find(id))].p.z)); } }
	const Geo* s = nullptr; for (const auto& q : w.geos) if (q.id == "wechselstation") s = &q; CHECK(s, "Netz fehlt"); if (s) { size_t n = 0; for (const Mesh& m : s->m) n += m.i.size() / 3; printf("  Wechselstation: %zu Dreiecke\n", n); CHECK(n < 60000, "%zu Dreiecke", n); }
}
