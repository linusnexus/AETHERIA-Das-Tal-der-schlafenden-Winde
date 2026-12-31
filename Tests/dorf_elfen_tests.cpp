// Hochlaub, das Dorf der Elfen in den Riesenbaeumen: Leute, Wege ueber Bruecken und Treppen, Aufzug, Handel, das Licht der Hauptgeschichte.
#include "spiel.h"
#include "Aether/Hamlet.h"
#include "Aether/Laternenleute.h"
#include "Aether/Market.h"
#include <map>
#include <set>
extern World& theWorld(); extern bool walkTo(World& w, Mover& m, const std::string& id, float limit, bool run);
namespace {
size_t nr() { for (size_t h = 0; h < hamlets().size(); ++h) if (std::string(hamlets()[h].id) == "hochlaub") return h; return 0; }
size_t ort() { return villages().size() - hamlets().size() + nr(); }
std::vector<const FolkDef*> leute() { std::vector<const FolkDef*> o; for (const FolkDef& f : folkDefs()) if (f.village == int(ort())) o.push_back(&f); return o; }
std::string wo(const FolkDef& f, float h) { std::string s = f.steps.back().spot; for (const FolkStep& q : f.steps) if (q.hour <= h) s = q.spot; return s; }
}

TEST(elfen_plan, "Hochlaub: fuenf Baeume, Laden, Werkbank und Rast mit Mensch dahinter, zehn Leute mit Bett, kein Platz doppelt besetzt") {
	const HamletDef& H = hamlets()[nr()]; const HamletPlan& P = hamletPlan(nr()); CHECK(std::string(H.id) == "hochlaub" && H.houses.size() == 5 && H.schwank.size() == 5 && H.lifte.size() == 1, "%zu Baeume, %zu Bruecken", H.houses.size(), H.schwank.size());
	int n[4] = {}; for (const HamletTrade& t : P.trades) { ++n[size_t(t.kind) % 4]; CHECK(t.keeper >= 0 && tradePost(t.id) >= 0, "%s", t.id.c_str()); } CHECK(n[size_t(Trade::Shop)] == 1 && n[size_t(Trade::Smith)] == 1 && n[size_t(Trade::Rest)] == 1, "%d %d %d", n[size_t(Trade::Shop)], n[size_t(Trade::Smith)], n[size_t(Trade::Rest)]);
	const auto F = leute(); CHECK(F.size() >= 8 && F.size() <= 12, "%zu Leute", F.size()); std::set<std::string> betten; for (const FolkDef* f : F) { for (const FolkStep& s : f->steps) CHECK(P.spot(s.spot), "%s: «%s» gibt es nicht", f->name, s.spot); const HamletSpot *b = P.spot(f->steps.back().spot), *w = P.spot(f->wet); CHECK(b && b->act == Act::Sleep && betten.insert(b->id).second, "%s hat kein eigenes Bett", f->name); CHECK(w && w->dry, "%s: Regenplatz", f->name); }
	for (float h = 0; h < 24; h += .1f) { std::map<std::string, const char*> da; for (const FolkDef* f : F) { const auto r = da.insert({wo(*f, h), f->name}); CHECK(r.second, "um %.1f Uhr stehen %s und %s auf %s", double(h), r.first->second, f->name, wo(*f, h).c_str()); } }
}
TEST(elfen_wege, "Hochlaub: vom Tor zu Fuss in jede Stube und an jeden Platz auf allen Hoehen, und wieder hinunter in die Mitte") {
	World& w = theWorld(); std::vector<bool> war; for (DynBox& b : w.col.boxes) { war.push_back(b.on); b.on = false; } const int tor = w.nav.find("hochlaub.zugang"); CHECK(tor >= 0 && w.nav.find("hochlaub.mitte") >= 0, "Zugang oder Mitte fehlt"); if (tor < 0) return;
	Mover m; m.teleport(w.nav.n[size_t(tor)].p + V3{0, 0, .1f}, 0); std::set<std::string> ziel; for (const HamletSpot& s : hamletPlan(nr()).spots) ziel.insert(s.node); for (const auto& n : w.nav.n) if (n.id.rfind("hochlaub.", 0) == 0 && n.id.find(".innen") != std::string::npos) ziel.insert(n.id); int gut = 0; float hoch = 0;
	for (const std::string& z : ziel) { const int k = w.nav.find(z); CHECK(k >= 0, "%s fehlt", z.c_str()); if (k < 0) continue; if (!walkTo(w, m, z, 260, true)) { m.teleport(w.nav.n[size_t(k)].p + V3{0, 0, .1f}, 0); continue; } const V3 q = w.nav.n[size_t(k)].p; CHECK(dist(m.p, q) < 1.6f, "%s: %.1f m daneben", z.c_str(), double(dist(m.p, q))); ++gut; hoch = std::max(hoch, q.z - hamletPlan(nr()).at.p.z); }
	CHECK(walkTo(w, m, "hochlaub.mitte", 300, true), "nicht zurueck in die Mitte"); CHECK(distXY(m.p, hamletPlan(nr()).at.p) < 1.f, "Mitte liegt daneben"); CHECK(gut == int(ziel.size()) && hoch > 38, "%d von %zu, hoechster Platz %.0f m", gut, ziel.size(), double(hoch)); printf("  %d Ziele, hoechster Platz %.1f m\n", gut, double(hoch)); size_t i = 0; for (DynBox& b : w.col.boxes) b.on = war[i++];
}
TEST(elfen_buehne, "Hochlaub: die Mitte der Lichtung ist fuenf Meter weit eben und frei") {
	Game& g = fresh(); const V3 c = hamletPlan(nr()).at.p; for (int r = 1; r <= 5; ++r) for (int k = 0; k < 24; ++k) { const V3 q = c + yawDir(kTau * float(k) / 24) * float(r); const float z = g.world.ground(q + V3{0, 0, .5f}); CHECK(std::fabs(z - c.z) < .12f, "%d m, %d Grad: Boden %.2f", r, k * 15, double(z - c.z)); const RayHit h = g.world.col.ray(c + V3{0, 0, 1.2f}, yawDir(kTau * float(k) / 24), 5.f); CHECK(!h.hit, "etwas steht im Weg, %d Grad", k * 15); }
}
TEST(elfen_aufzug, "Hochlaub: der Aufzug haengt allein an der Spielzeit, traegt jemanden hinauf und ist im Koop bei allen gleich") {
	Game& g = fresh(); g.peaceful = true; g.f.set("tor.nebel", 1); g.rebuild(); /* sonst schickt das verschlossene Land die Figur heim */ const HamletLift& L = hamlets()[nr()].lifte[0]; for (double t : {0., 13.7, 500.25}) { const Xf a = liftLage(nr(), 0, t), b = liftLage(nr(), 0, t); CHECK(dist(a.p, b.p) == 0, "nicht gleich"); }
	for (int i = 0; i < 4000 && liftHoch(L, g.time) > .01f; ++i) run(g, .1f); const V3 u = liftLage(nr(), 0, g.time).p; tp(g, u + V3{0, 0, .1f}); float top = 0; for (int i = 0; i < 900; ++i) { run(g, .1f); top = std::max(top, g.players[0].m.p.z - u.z); if (top > L.hub - .2f) break; } CHECK(top > L.hub - .3f, "nur %.1f von %.1f m", double(top), double(L.hub));
}
TEST(elfen_handel, "Hochlaub: Laden, Werkbank und Rast bieten sich an") {
	Game& g = fresh(); for (const HamletTrade& t : hamletPlan(nr()).trades) { bool da = false; std::string s; for (int k = 0; k < 8 && !da; ++k) { tp(g, t.p + yawDir(kTau * float(k) / 8) * .9f + V3{0, 0, -1.f}); std::vector<Interact> b; g.interacts(0, b); for (const Interact& i : b) { da |= i.id == "handel." + t.id; s += i.id + " "; } } CHECK(da, "%s wird nicht angeboten (%s)", t.id.c_str(), s.c_str()); }
}
TEST(elfen_licht, "Hochlaub: hochlaub.licht loescht alles bis auf einen Rest, dann laeuft die Welle hinauf und die Laternen ziehen herunter; nach 0 ist es wie immer") {
	Game& g = fresh(); static Lichterzug z; z = Lichterzug{}; const V3 c = hamletPlan(nr()).at.p, tief = c + V3{12, 0, 2}, hoch = c + V3{12, 0, 60}, fern = c + V3{200, 0, 5}; const auto lauf = [&](float s) { for (float t = 0; t < s; t += .05f) z.tick(g, .05f); }; lauf(1); CHECK(z.an(tief) == 1 && z.kopf().rest == 1, "ohne Fakt veraendert");
	g.f.set("hochlaub.licht", 1); lauf(3); CHECK(z.an(tief) < kLichtRest + .01f && z.an(hoch) < kLichtRest + .01f && z.an(fern) == 1, "dunkel: %.2f %.2f %.2f", double(z.an(tief)), double(z.an(hoch)), double(z.an(fern))); g.f.set("hochlaub.licht", 2); lauf(2.5f); CHECK(z.an(tief) > .95f && z.an(hoch) < kLichtRest + .01f, "Welle: %.2f %.2f", double(z.an(tief)), double(z.an(hoch)));
	Geo a, b; z.bau(g, c, a); lauf(8); CHECK(z.an(hoch) > .99f, "oben %.2f", double(z.an(hoch))); z.bau(g, c, b); CHECK(b.triangles() > a.triangles() && b.triangles() < 40000, "%zu, dann %zu Dreiecke", a.triangles(), b.triangles()); CHECK(z.zug.size() == 5, "%zu Wege", z.zug.size());
	for (const auto& P : z.zug) { CHECK(P.size() > 4, "Weg fehlt"); for (size_t i = 0; i + 1 < P.size(); ++i) CHECK(std::fabs(P[i].z - P[i + 1].z) < 2.6f, "Sprung von %.1f m", double(P[i].z - P[i + 1].z)); } lauf(60); const auto wo = laternenleute(g, z); float nah = 99, eng = 99; int da = 0; for (size_t i = 0; i < wo.size(); ++i) { nah = std::min(nah, distXY(wo[i].p, c) - .6f); da += wo[i].tempo == 0; const RayHit u = g.world.col.ray(wo[i].p + V3{0, 0, .8f}, {0, 0, -1}, 3.f); const float bo = std::max(u.hit ? u.p.z : -1e9f, g.world.terrain.height(wo[i].p.x, wo[i].p.y)); CHECK(std::fabs(wo[i].p.z - bo) < .35f, "Traeger %u schwebt um %.2f m", wo[i].id, double(wo[i].p.z - bo)); if (!wo[i].tempo) for (size_t j = 0; j < i; ++j) if (!wo[j].tempo) eng = std::min(eng, distXY(wo[i].p, wo[j].p)); }
	CHECK(nah > 5.5f, "die Traeger stehen %.1f m vor der Mitte", double(nah)); CHECK(wo.size() > 60 && da > 20, "%zu unterwegs, %d am Kreis", wo.size(), da); CHECK(eng > .55f, "zwei stehen %.2f m auseinander", double(eng));
	lauf(.05f); const auto dann = laternenleute(g, z); CHECK(dann.size() == wo.size()); for (size_t i = 0; i < std::min(wo.size(), dann.size()); ++i) CHECK(dann[i].id == wo[i].id && dist(dann[i].p, wo[i].p) < .35f, "Traeger %u springt %.2f m", wo[i].id, double(dist(dann[i].p, wo[i].p))); printf("  %zu Traeger, %d am Kreis, engster Abstand %.2f m\n", wo.size(), da, double(eng));
	g.f.set("hochlaub.licht", 0); lauf(.2f); CHECK(z.an(tief) == 1 && z.an(hoch) == 1, "danach nicht wie immer"); Geo e; z.bau(g, c, e); CHECK(e.triangles() == 0, "Reste");
}
TEST(elfen_gabe, "Hochlaub: das Licht steht auf dem Sockel, bis es uebergeben ist") {
	Game& g = fresh(); const std::string id = "gabe." + std::to_string(nr()); bool da = false; for (const Dyn& d : g.world.dyn) da |= d.id == id; CHECK(da, "kein Licht"); Xf l; const V3 c = hamletPlan(nr()).at.p; CHECK(hamletLage(g, c, id, l), "nicht zu sehen"); g.f.set("gabe.elfen", 1); CHECK(!hamletLage(g, c, id, l), "steht noch da");
}
TEST(elfen_tag, "Hochlaub: ein ganzer Tag, alle erreichen ihre Plaetze zu Fuss ueber Treppen und Bruecken") {
	Game& g = fresh(); for (size_t k = 1; k < kLands; ++k) g.f.set(std::string("tor.") + landDef(Land(k)).id, 1); g.peaceful = true; const V3 at = hamletPlan(nr()).at.at({14, 3.5f, .3f}); tp(g, at); g.hour = 4.5f; g.hoursPerSec = 1 / 90.f; /* die Wege sind lang */ for (Npc& n : g.npcs) if (n.folk() >= 0 && !n.day.empty()) g.npcPlace(n);
	std::map<std::string, std::set<int>> da, soll; std::map<std::string, V3> vor; int spruenge = 0; std::string js; for (float t = 0; t < 90 * 19.5f; t += .05f) { g.tick(.05f); g.events.clear(); g.weatherT = 1e6f; g.weather = Weather::Clear; if (int(t * 20) % 40 == 0) tp(g, at);
		for (const Npc& n : g.npcs) if (const int i = n.folk(); i >= 0 && folkDefs()[size_t(i)].village == int(ort())) { if (soll[n.name].empty()) for (size_t k = 0; k < n.day.size(); ++k) if (n.day[k].act != Act::Play) soll[n.name].insert(int(k)); if (n.arrived && n.seated) da[n.name].insert(n.spot); const auto it = vor.find(n.name); if (it != vor.end() && dist(it->second, n.m.p) > 1.4f) { ++spruenge; if (js.size() < 500) { char b[120]; snprintf(b, sizeof b, "%s um %.1f; ", n.name.c_str(), double(g.hour)); js += b; } } vor[n.name] = n.m.p; } }
	CHECK(spruenge == 0, "%d Spruenge: %s", spruenge, js.c_str()); CHECK(soll.size() == leute().size(), "%zu unterwegs", soll.size()); for (const auto& q : soll) { std::string fehlt; for (int i : q.second) if (!da[q.first].count(i)) fehlt += std::to_string(i) + " "; CHECK(fehlt.empty(), "%s: Plaetze %s nie erreicht", q.first.c_str(), fehlt.c_str()); }
}
