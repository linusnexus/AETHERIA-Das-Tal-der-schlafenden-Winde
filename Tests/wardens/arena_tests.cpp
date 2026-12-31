// Kampfplaetze in der Welt: Lage, Wege, Schlaf, Wecken, Sieg
#include "kampf.h"
#include "Aether/Arena.h"
#include "Aether/Fern.h"
extern bool walkTo(World& w, Mover& m, const std::string& id, float limit, bool run);
using namespace kampf;

namespace {
const Interact* bietet(const Game& g, const std::string& id) { static std::vector<Interact> v; v.clear(); g.interacts(0, v); for (const Interact& i : v) if (i.id == id) return &i; return nullptr; }
void bewaffnet(Game& g, int level) { g.mod.rpg.grant(g, 0, level); g.f.set("p.a.klinge", 1); Pack& p = g.mod.tasche.grant(g, 0); Gear q; q.def = std::string("arm.") + armKey(Arm::Sword); q.level = level; q.plus = 3; q.rar = Rarity::Fine; p.on[0] = g.mod.tasche.put(g, 0, q); p.hand = 0; g.refresh(); g.players[0].fight.light = g.maxLight(); }
}

TEST(arena_boden, "Kampfplaetze: eben, trocken, frei von Baeumen, und rundum gibt es Land") {
	Game& g = fresh(); World& w = g.world;
	for (const ArenaDef& a : arenas()) { const int i = wardenIndex(a.warden); CHECK(i >= 0 && wardenKit(i), "%s gibt es nicht", a.warden); if (fernAt({a.p.x, a.p.y, a.z}) != fernAt(g.players[0].m.p)) { tp(g, {a.p.x, a.p.y, a.z + .3f}, 0); for (int k = 0; k < 240 && !(g.fernDa(g.players[0].m.p) && !g.fernReist(0)); ++k) g.tick(1 / 30.f); g.tick(1 / 30.f); } for (DynBox& b : w.col.boxes) b.on = false; /* der Schlafende selbst zaehlt nicht */ const WardenSpot s = wardenSpot(g, i); CHECK(s.ok && std::fabs(s.p.z - a.z) < .4f, "%s: Mitte auf %.2f statt %.2f", a.warden, double(s.p.z), double(a.z)); float lo = 1e9f, hi = -1e9f; int nass = 0; const bool fern = fernAt({a.p.x, a.p.y, a.z}) != Fern::Kein;
		for (int k = 0; k < 64; ++k) for (float r = 1; r <= a.r; r += 1.5f) { const V3 p = s.p + yawDir(kTau * float(k) / 64) * r; const float z = fern ? w.ground({p.x, p.y, a.z + 2}) : w.terrain.height(p.x, p.y); if (r < a.r - 1) { lo = std::min(lo, z); hi = std::max(hi, z); } CHECK(!fern || std::fabs(z - a.z) < .5f, "%s: Boden auf %.2f statt %.2f", a.warden, double(z), double(a.z)); nass += w.waterAt({p.x, p.y, z + .1f}).in; } CHECK(hi - lo < .9f && nass == 0, "%s: %.2f m Gefaelle, %d nasse Stellen", a.warden, double(hi - lo), nass);
		for (const Inst& t : w.inst) if (distXY(t.x.p, s.p) < a.r + 1.5f && std::fabs(t.x.p.z - s.p.z) < 60) { float hoch = 9; if (fern) { hoch = 0; for (const Mesh& m : w.protos[t.proto].m) for (const Vertex& v : m.v) hoch = std::max(hoch, v.p.z * t.scale); } /* in den fernen Welten gehoert flaches Geroell zum Boden, nur Hohes stoert */ CHECK(hoch < .55f, "%s: Pflanze %d (%s), %.2f m hoch, bei %.0f %.0f", a.warden, int(t.proto), w.protos[t.proto].id.c_str(), double(hoch), double(t.x.p.x), double(t.x.p.y)); }
		int frei = 0; for (int k = 0; k < 48; ++k) { const V3 d = yawDir(kTau * float(k) / 48); const RayHit h = w.col.ray(s.p + d * 2.f + V3{0, 0, .7f}, d, a.r - 2.5f); frei += !h.hit; } CHECK(frei == 48, "%s: etwas steht im Kampfplatz, %d von 48 Richtungen frei", a.warden, frei); }
}
TEST(arena_wege, "Untere Muehle: vom Dorfplatz zu Fuss hin, durch die Tuer hinein und zurueck, gehend und rennend") {
	Game& g = fresh(); World& w = g.world; for (DynBox& b : w.col.boxes) b.on = false;
	for (bool fast : {false, true}) { Mover m; m.teleport(w.nav.n[size_t(w.nav.find("platz"))].p + V3{0, 0, .1f}, 0); for (const char* id : {"muehle.ost", "muehle.west", "muehle.innen", "muehle.rad", "platz"}) { if (!walkTo(w, m, id, 260, fast)) break; CHECK(std::fabs(m.p.z - w.nav.n[size_t(w.nav.find(id))].p.z) < .35f, "%s: Hoehe %.2f statt %.2f", id, double(m.p.z), double(w.nav.n[size_t(w.nav.find(id))].p.z)); } }
	std::vector<BuildProblem> pr; const V3 q = g.snapAnnex(0, {kMuehlX + 4, kMuehlY, 0}, 0); g.checkAnnex(0, q, 0, pr); CHECK(!pr.empty(), "mitten im Kampfplatz laesst sich bauen");
}
TEST(arena_mahlgast, "Mahlgast: schlaeft an der Unteren Muehle, meldet sich nach der ersten Glocke, laesst sich wecken und besiegen") {
	Game& g = fresh(); const int i = wardenIndex("mahlgast"); const WardenSpot s = wardenSpot(g, i); const std::string id = "hueter.mahlgast"; tp(g, s.p + V3{2.6f, 0, .2f}, kPi); run(g, .5f);
	{ std::vector<DynBox> b; g.mod.hueter.boxes(g, b); CHECK(b.size() == arenas().size() && dist(b[0].c, s.p) < 1, "der Schlafende hat keinen Koerper"); } const Interact* q = bietet(g, id); CHECK(q && !q->enabled && q->why.find("Glocke") != std::string::npos, "vor der Glocke: %s", q ? q->why.c_str() : "kein Angebot"); CHECK(!g.use(0, id, 0) && g.mod.hueter.fights.empty(), "vor der Glocke geweckt");
	auto ruf = [&](float lim) { int n = 0; for (float t = 0; t < lim; t += 1 / 30.f) { g.events.clear(); g.tick(1 / 30.f); for (const GameEvent& e : g.events) n += e.kind == EvKind::Toast && e.a == arenas()[0].call; } return n; }; CHECK(ruf(60) == 0, "ruft vor der Glocke"); g.f.set("glocke.1", 1); g.refresh(); CHECK(ruf(60) == 1, "ruft nicht nach der Glocke"); CHECK(ruf(60) == 0, "ruft zweimal");
	{ const std::string st = g.save(); static Game h = protoGame(); std::string e; CHECK(h.load(st, &e), "%s", e.c_str()); int n = 0; for (int k = 0; k < 1800; ++k) { h.events.clear(); h.tick(1 / 30.f); for (const GameEvent& v : h.events) n += v.kind == EvKind::Toast && v.a == arenas()[0].call; } CHECK(n == 0, "ruft nach dem Laden noch einmal"); }
	q = bietet(g, id); CHECK(q && !q->enabled && q->why.find("Waffe") != std::string::npos, "ohne Waffe: %s", q ? q->why.c_str() : "kein Angebot"); bewaffnet(g, 8); tp(g, s.p + V3{2.6f, 0, .2f}, kPi); q = bietet(g, id); CHECK(q && q->enabled && q->label.find("Stufe 5") != std::string::npos, "%s", q ? (q->label + " / " + q->why).c_str() : "kein Angebot"); CHECK(g.use(0, id, 0), "wacht nicht auf");
	const WardenFight* w = g.mod.hueter.find(i); CHECK(w && w->st == WSt::Wake && std::fabs(w->yaw - arenas()[0].yaw) < .01f && std::fabs(w->R - arenas()[0].r) < .01f, "liegt anders als im Schlaf"); CHECK(!bietet(g, id), "Angebot im Kampf"); Bot b; b.skill = 1; const Verlauf v = spiele(g, b, i, 240); printf("  Kampf an der Muehle: %s nach %.0f s, %d Treffer eingesteckt\n", v.won ? "gewonnen" : "nicht gewonnen", double(v.t), v.bites); CHECK(v.won, "Stufe 8 verliert an der Muehle");
	run(g, 9); CHECK(g.mod.hueter.fights.empty() && wardenBeaten(g.f, "mahlgast") && g.mod.hueter.openRank(g.f, i) == 2, "Sieg zaehlt nicht"); tp(g, s.p + V3{2.6f, 0, .2f}, kPi); q = bietet(g, id); CHECK(q && q->enabled && q->label.find("Rang II") != std::string::npos, "danach: %s", q ? q->label.c_str() : "kein Angebot"); CHECK(!wardenWhy(g.f, wardenIndex("glimmrachen")), "der Weg zu Glimmrachen bleibt zu"); CHECK(wardenWhy(g.f, wardenIndex("eldorn")) && wardenWhy(g.f, wardenIndex("saeumer")), "ein Endboss steht schon nach dem Muehlstein offen");
}
TEST(arena_schlaf_boden, "Arena: jeder schlafende oder besiegte Hueter liegt auf dem Boden seines Platzes, nie auf seinem eigenen Koerperkasten") {
	Game& g = fresh(); g.f.set("himmel.offen", 1); g.f.set("umbrael.offen", 1); for (const ArenaDef& a : arenas()) g.f.set(std::string("boss.") + a.warden + ".siege", 1); g.refresh(); int n = 0;
	for (const ArenaDef& a : arenas()) { const int i = wardenIndex(a.warden); if (!wardenKit(i)) continue; const WardenSpot s = wardenSpot(g, i); tp(g, s.p + yawDir(a.yaw) * (std::max(a.heap.x, a.heap.y) + 2.f) + V3{0, 0, .3f}, 0); run(g, .3f); const float z = wardenBoden(g, s, s.p), soll = fernAt(s.p) == Fern::Kein ? g.world.terrain.height(s.p.x, s.p.y) : a.z; ++n; CHECK(std::fabs(z - soll) < .5f, "%s liegt %.2f m ueber dem Boden", a.warden, double(z - soll)); }
	CHECK(n > 25, "nur %d Hueter geprueft", n);
}
