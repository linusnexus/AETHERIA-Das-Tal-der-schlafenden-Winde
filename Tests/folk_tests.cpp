#include "spiel.h"
#include "Aether/Hamlet.h"
#include <map>
#include <set>
extern World& theWorld(); extern bool walkTo(World& w, Mover& m, const std::string& id, float limit, bool run);

TEST(folk_houses, "Doerfer: jedes Haus zu Fuss betretbar, bis ans Bett und zurueck") {
	World& w = theWorld(); for (DynBox& b : w.col.boxes) b.on = false;
	for (size_t v = 0; v < villages().size(); ++v) { const VillageDef& V = villages()[v]; const std::string id = V.id, ring = id + ".r0"; for (size_t h = 0; h < V.houses.size(); ++h) { const std::string base = id + ".h" + std::to_string(h), deep = base + (V.houses[h].kind == 1 ? ".og" : ".mitte"); Mover m; m.teleport(w.nav.n[size_t(w.nav.find(ring))].p + V3{0, 0, .1f}, 0); if (!walkTo(w, m, deep, 60, false)) continue; CHECK(std::fabs(m.p.z - w.nav.n[size_t(w.nav.find(deep))].p.z) < .4f, "%s falsche Ebene", deep.c_str()); walkTo(w, m, ring, 60, false); }
		for (size_t p = 0; p < V.posts.size(); ++p) { Mover m; m.teleport(w.nav.n[size_t(w.nav.find(ring))].p + V3{0, 0, .1f}, 0); walkTo(w, m, id + ".p" + std::to_string(p), 60, false); } }
	for (DynBox& b : w.col.boxes) b.on = true;
}
TEST(folk_floor, "Doerfer: kein Gelaende ragt durch die Dielen, kein Haus schwebt") {
	const World& w = theWorld(); for (size_t v = 0; v < villages().size(); ++v) for (size_t h = 0; h < villages()[v].houses.size(); ++h) { const HouseSpec s = homeSpec(villages()[v].houses[h].kind, villages()[v].biome); const Xf X = villageHouse(v, h); int bad = 0; for (float x = -s.hx + .4f; x < s.hx - .3f; x += .35f) for (float y = -s.hy + .4f; y < s.hy - .3f; y += .35f) { const RayHit r = w.col.ray(X.at({x, y, 2.2f}), {0, 0, -1}, 2.5f); bad += !r.hit || r.mat == uint8_t(Mat::Terrain) || r.mat == uint8_t(Mat::Rock); } CHECK(bad == 0, "%s Haus %zu: %d Stellen", villages()[v].id, h, bad); for (float x : {-1.f, 1.f}) for (float y : {-1.f, 1.f}) { const V3 q = X.at({x * (s.hx + .3f), y * (s.hy + .3f), .5f}); const RayHit r = w.col.ray(q, {0, 0, -1}, 9.f); CHECK(r.hit && r.p.z > X.p.z - 2.7f, "%s Haus %zu steht %.1f m ueber dem Boden", villages()[v].id, h, r.hit ? double(X.p.z - r.p.z) : 99.); } }
}
static void villageDay(size_t v) {
	Game& g = fresh(); for (const char* k : {"himmel.offen", "umbrael.offen"}) g.f.set(k, 1); g.rebuild(); g.peaceful = true; const VillageDef& V = villages()[v]; const V3 at = g.world.nav.n[size_t(g.world.nav.find(std::string(V.id) + ".r3"))].p; tp(g, at); g.hour = 5.f; g.hoursPerSec = 1 / 40.f; for (Npc& n : g.npcs) if (n.folk() >= 0 && !n.day.empty()) g.npcPlace(n);
	std::map<std::string, std::set<int>> acts, spots; std::map<std::string, V3> last; int jumps = 0; std::string js; for (float t = 0; t < 40 * 19; t += .05f) { g.tick(.05f); g.events.clear(); g.weatherT = 1e6f; g.weather = Weather::Clear; if (int(t * 20) % 40 == 0) tp(g, at); for (const Npc& n : g.npcs) if (const int i = n.folk(); i >= 0 && folkDefs()[size_t(i)].village == int(v)) { acts[n.name].insert(int(n.act)); if (n.arrived && n.seated) spots[n.name].insert(n.spot); const auto it = last.find(n.name); if (it != last.end() && dist(it->second, n.m.p) > 1.4f) { ++jumps; if (js.size() < 700) { char b[160]; snprintf(b, sizeof b, "%s %.1fh nach (%.1f %.1f %.1f) Spot %d; ", n.name.c_str(), double(g.hour), double(n.m.p.x), double(n.m.p.y), double(n.m.p.z), n.spot); js += b; } } last[n.name] = n.m.p; } }
	CHECK(jumps == 0, "%s: %d Spruenge: %s", V.id, jumps, js.c_str()); CHECK(acts.size() == 5, "%zu Leute", acts.size()); for (const auto& a : acts) CHECK(a.second.size() >= 4 && spots[a.first].size() >= 9, "%s: %zu Taetigkeiten, %zu Plaetze", a.first.c_str(), a.second.size(), spots[a.first].size()); CHECK(g.f.has(std::string("dorf.") + V.id), "Ankunft nicht gemeldet");
}
TEST(folk_day0, "Valdoria: ein ganzer Tag, alle erreichen ihre Plaetze zu Fuss") { villageDay(0); }
TEST(folk_day1, "Dreistegen: ein ganzer Tag, alle erreichen ihre Plaetze zu Fuss") { villageDay(1); }
TEST(folk_day2, "Seraphina: ein ganzer Tag, alle erreichen ihre Plaetze zu Fuss") { villageDay(2); }
TEST(folk_day3, "Nocthollow: ein ganzer Tag, alle erreichen ihre Plaetze zu Fuss") { villageDay(3); }
TEST(folk_names, "Dorfleute: jeden Namen gibt es nur einmal, sonst antwortet der Falsche") {
	std::set<std::string> da; for (const FolkDef& q : folkDefs()) CHECK(da.insert(q.name).second, "%s gibt es zweimal", q.name);
}
TEST(folk_words, "Dorfleute: jeder hat eigene Worte, erste Begegnung, Neuigkeiten, Nacht und Regen") {
	std::set<std::string> all; for (size_t i = 0; i < folkDefs().size(); ++i) { const FolkDef& q = folkDefs()[i]; const bool dry = q.village >= 2; Facts f; auto hear = [&](float h, float rain) { std::vector<DialogLine> d = talk(f, q.name, h, rain, false); std::string s; for (const DialogLine& l : d) { CHECK(l.who == q.name && l.text.size() > 8 && l.text.find("ß") == std::string::npos, "%s: «%s»", q.name, l.text.c_str()); s += l.text; } return s; };
		std::set<std::string> own; own.insert(hear(12, 0)); for (size_t k = 0; k < q.talk.size(); ++k) own.insert(hear(12, 0)); own.insert(hear(23, 0)); if (!dry) own.insert(hear(12, 1)); for (const FolkWord& n : q.news) { f.set(n.fact, 1); own.insert(hear(12, 0)); } CHECK(own.size() == 1 + q.talk.size() + 1 + size_t(!dry) + q.news.size(), "%s: nur %zu verschiedene Antworten", q.name, own.size()); for (const std::string& s : own) CHECK(all.insert(s).second, "%s wiederholt «%s»", q.name, s.c_str()); }
	CHECK(all.size() > 190, "%zu", all.size());
}
TEST(folk_biome, "Haeuser: jede Landschaft hat ihre eigene Bauart") {
	theWorld(); std::set<std::pair<float, float>> look; for (int b = 0; b < int(Biome::Count); ++b) { const HouseSpec s = homeSpec(1, Biome(b)); look.insert({s.pitch, s.tile.r + 7 * s.face.b}); } CHECK(look.size() == size_t(Biome::Count), "nur %zu Bauarten", look.size()); for (const VillageDef& V : villages()) if (hamletOf(size_t(&V - villages().data())) < 0) CHECK(biomeAt(villageMid(size_t(&V - villages().data()))) == V.biome, "%s", V.id); CHECK(biomeAt(kSquare) == Biome::Larch && biomeAt(kPlot) == Biome::Larch, "Laerchenfall");
}
TEST(folk_move, "Zuzug: neue Haeuser fuellen sich, die Leute kommen zu Fuss, bleiben im Spielstand und schlafen im eigenen Bett") {
	Game& g = fresh(); g.f.set("bretter", 60); BuildProblem why; const bool up = [&] { for (int i = 0; i < 120; ++i) { const float yaw = float(i % 8) * .785f; const V3 p = g.snapAnnex(3, kPlot + yawDir(float(i) * 2.4f) * (std::sqrt(float(i)) * 1.6f), yaw); std::vector<BuildProblem> pr; g.checkAnnex(3, p, yaw, pr); if (pr.empty() && g.placeAnnex(0, 3, p, yaw, &why)) return true; } return false; }(); CHECK(up, "kein Bauplatz: %s", why.text.c_str()); if (!up) return; CHECK(g.f.get("bretter") == 52, "Kosten"); const Npc& a = g.npcs[size_t(g.npcIndex("Selma"))]; const Npc& c = g.npcs[size_t(g.npcIndex("Tove"))]; CHECK(!g.npcHere(a), "schon da, bevor das Haus steht"); tp(g, kSquare + V3{-6, 0, 0}); g.hour = 9; run(g, 20); CHECK(g.npcHere(a) && !g.npcHere(c), "nach dem Bau: %d %d", g.npcHere(a), g.npcHere(c)); CHECK(a.act == Act::Walk && dist(a.m.p, kPlot) > 30, "Selma kommt nicht gelaufen"); bool rang = false; for (const GameEvent& e : g.events) rang |= e.kind == EvKind::Step && e.a == "Selma zieht ein"; CHECK(rang, "keine Meldung");
	run(g, 130, 1 / 20.f); CHECK(a.arrived && a.seated, "Selma ist um %.1f unterwegs bei (%.0f %.0f)", double(g.hour), double(a.m.p.x), double(a.m.p.y)); g.hour = 22.5f; run(g, 100, 1 / 20.f); CHECK(a.act == Act::Sleep && g.annexAt(a.m.p) == g.annexes[0].id, "Selma schlaeft nicht daheim: Tun %d bei (%.1f %.1f %.1f)", int(a.act), double(a.m.p.x), double(a.m.p.y), double(a.m.p.z));
	const std::string s = g.save(); std::string e; CHECK(g.load(s, &e), "%s", e.c_str()); CHECK(g.npcHere(a) && g.annexAt(a.m.p) == g.annexes[0].id, "nach dem Laden weg"); tp(g, kSquare); CHECK(g.removeAnnex(0, g.annexes[0].id), "Abriss"); CHECK(!g.npcHere(a), "wohnt noch im abgerissenen Haus");
}
TEST(build_overlap, "Bauen: auf einer Baustelle laesst sich kein zweites Haus setzen, daneben schon") {
	Game& g = fresh(); g.f.set("bretter", 99); BuildProblem why; V3 p; float yaw = 0; bool up = false; for (int i = 0; i < 200 && !up; ++i) { yaw = float(i % 8) * .785f; p = g.snapAnnex(4, kPlot + V3{4, -6, 0} + yawDir(float(i) * 2.4f) * (std::sqrt(float(i)) * 1.7f), yaw); std::vector<BuildProblem> pr; g.checkAnnex(4, p, yaw, pr); up = pr.empty() && g.placeAnnex(0, 4, p, yaw, &why); } CHECK(up, "%s", why.text.c_str()); if (!up) return;
	for (int v = 0; v < kAnnexKinds; ++v) for (float a = 0; a < 6; a += .7f) for (float d : {0.f, 2.f, 3.5f}) { std::vector<BuildProblem> pr; g.checkAnnex(v, g.snapAnnex(v, p + yawDir(a) * d, yaw + a), yaw + a, pr); CHECK(!pr.empty(), "Art %d im Rohbau erlaubt, %.1f m daneben", v, double(d)); }
	int free_ = 0; for (float a = 0; a < 6.2f; a += .2f) for (float d : {9.f, 11.f, 14.f}) { std::vector<BuildProblem> pr; g.checkAnnex(3, g.snapAnnex(3, p + yawDir(a) * d, yaw), yaw, pr); free_ += pr.empty(); } CHECK(free_ > 0, "daneben ist nirgends Platz");
}
