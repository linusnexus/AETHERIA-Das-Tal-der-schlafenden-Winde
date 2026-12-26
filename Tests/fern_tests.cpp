// Orte hinter den Portalen: durch den Rahmen hin und zurueck, der ganze Weg zu Fuss, Boden, Rettung, Kollision in jeder Hoehenschicht, Koop
#include "Aether/Arena.h"
#include "Aether/Fern.h"
#include "Aether/Region.h"
#include "Aether/Show.h"
#include "Aether/Sturm.h"
#include "lan.h"
#include "spiel.h"
#include <algorithm>

namespace {
Game& offen() { Game& g = fresh(); g.f.set("himmel.offen", 1); g.f.set("umbrael.offen", 1); for (const char* k : {"boss.vharok.siege", "boss.orun.siege"}) g.f.set(k, 1); g.refresh(); return g; }
const Interact* bietet(const Game& g, const std::string& id) { static std::vector<Interact> v; v.clear(); g.interacts(0, v); for (const Interact& i : v) if (i.id == id) return &i; return nullptr; }
size_t geht(Game& g, const std::vector<V3>& way, int& back, bool rennt = false) { Player& P = g.players[0]; size_t i = 0; float t = 0; back = 0; while (i < way.size() && t < 40) { const V3 d = flat(way[i] - P.m.p); if (len(d) < 1.3f) { ++i; t = 0; continue; } P.in = {}; P.in.wish = norm(d); P.in.sprint = rennt; P.m.events.clear(); g.tick(1 / 30.f); for (auto& e : P.m.events) back += e.e == Ev::Respawn; t += 1 / 30.f; } P.in = {}; return i; }
}
TEST(fern_schichten, "Ferne Orte: Kollision traegt in jeder Hoehenschicht, auch bei -1250 und -2100") {
	Collision c; std::vector<Tri> t; const float H[] = {-2100, -1250, -440, 20, 352, 920}; for (float z : H) for (float x : {-300.f, 12.f, 310.f}) { const V3 a{x - 5, -5, z}, b{x + 5, -5, z}, d{x + 5, 5, z}, e{x - 5, 5, z}; t.push_back({a, b, d, 0, 0}); t.push_back({a, d, e, 0, 0}); } c.build(nullptr, t);
	for (float z : H) for (float x : {-300.f, 12.f, 310.f}) { const RayHit h = c.ray({x, 0, z + 4}, {0, 0, -1}, 12); CHECK(h.hit && std::fabs(h.p.z - z) < .01f, "bei %.0f, x %.0f: %s", double(z), double(x), h.hit ? "falsche Hoehe" : "kein Boden"); }
}
TEST(fern_karte, "Ferne Orte: jeder Punkt gehoert zu hoechstens einem Ort, Tal, Elysara und Umbrael bleiben frei") {
	CHECK(fernAt({0, 0, 20}) == Fern::Kein && fernAt({536, 142, 352}) == Fern::Kein && fernAt({152, 284, -400}) == Fern::Kein && fernAt(kSturmAn) == Fern::Sturm, "Grenzen stimmen nicht"); for (const SturmInsel& i : sturmInseln()) CHECK(fernAt(i.c) == Fern::Sturm && fernAt(i.c - V3{0, 0, i.T * 1.5f}) == Fern::Sturm, "Insel bei %.0f", double(i.c.z)); for (const FernPlatz& p : fernPlaetze()) CHECK(fernAt(p.p) != Fern::Kein, "%s liegt nirgends", p.id);
}
TEST(sturm_boden, "Sturmreich: Boden der Regel und der Kollision stimmen ueberein, jeder Schritt des Wegs traegt") {
	const World& w = protoGame().world; const auto& W = sturmWeg(); for (size_t i = 1; i < W.size(); ++i) { const float L = distXY(W[i - 1], W[i]); for (float s = 0; s <= L; s += 1) { V3 p = mix(W[i - 1], W[i], s / std::max(L, .01f)); const float z = w.ground(p + V3{0, 0, 2.5f}); CHECK(std::fabs(z - p.z) < .9f, "Weg %zu bei (%.1f %.1f): Boden %.2f statt %.2f", i, double(p.x), double(p.y), double(z), double(p.z)); } }
	for (size_t i = 0; i < size_t(kSturmRing); ++i) { const SturmInsel& I = sturmInseln()[i]; for (int k = 0; k < 60; ++k) { const V3 p = I.c + yawDir(2.4f * float(k)) * (I.R * .75f * std::sqrt(float(k) / 60)); float z; if (!sturmGrund(p.x, p.y, z)) continue; const RayHit h = w.col.ray({p.x, p.y, z + 1.2f}, {0, 0, -1}, 3); CHECK(h.hit, "Insel %zu hat bei (%.1f %.1f) ein Loch", i, double(p.x), double(p.y)); } }
}
TEST(sturm_fussweg, "Sturmreich: durch das Portal, ganzer Rundweg zu Fuss hin und zurueck, Rastlicht, Rueckweg") {
	Game& g = offen(); Player& P = g.players[0]; const PortalDef& T = portals()[0]; int back = 0; tp(g, kCrownFore + V3{0, -2.f, .2f}, -kPi * .5f); run(g, .6f); const size_t n0 = geht(g, {T.p - yawDir(T.yaw) * 1.6f}, back); CHECK(n0 == 1 && back == 0 && P.m.grounded(), "vom Sonnenrad zum Rahmen: (%.1f %.1f %.1f)", double(P.m.p.x), double(P.m.p.y), double(P.m.p.z));
	const Interact* q = bietet(g, "portal.sturmreich"); CHECK(q, "kein Angebot am Rahmen"); CHECK(regionOpen(g.f, T.region), "Region zu: %s", regionWhy(g, T.region) ? regionWhy(g, T.region) : "?"); CHECK(g.use(0, "portal.sturmreich", 0) && fernAt(P.m.p) == Fern::Sturm, "das Portal fuehrt nicht hinueber"); run(g, .7f); CHECK(P.m.grounded() && std::fabs(P.m.p.z - 900) < .3f, "Ankunft auf %.2f", double(P.m.p.z));
	CHECK(regionAt(P.m.p) == kRegSturm, "falsches Gebiet"); geht(g, {{-6.5f, -198.f, 0}, {-8.2f, -197.4f, 0}}, back); CHECK(distXY(P.m.p, kSturmAn + V3{-9.5f, 3.f, 0}) < 2.2f, "Rastlicht nicht erreichbar"); CHECK(bietet(g, "rast.sturm.tor"), "kein Angebot am Rastlicht");
	for (int k = 0; k < 2; ++k) { std::vector<V3> W = sturmWeg(); if (k) std::reverse(W.begin(), W.end()); const size_t n = geht(g, W, back, k == 1); CHECK(n == W.size() && back == 0, "%s: haengt nach Punkt %zu von %zu bei (%.1f %.1f %.1f), %d Rettungen", k ? "zurueck, rennend" : "hin", n, W.size(), double(P.m.p.x), double(P.m.p.y), double(P.m.p.z), back); }
	for (const V3& z : {kSturmTurm, kSturmBaum, kSturmAmboss}) { const SturmInsel* I = &sturmInseln()[0]; for (const SturmInsel& s : sturmInseln()) if (distXY(s.c, z) < distXY(I->c, z)) I = &s; tp(g, I->c + V3{0, 0, .2f}); run(g, .5f); const float R = &z - &kSturmTurm == 0 ? 1.f : 7.5f; const V3 d = norm(flat(z - I->c)); CHECK(geht(g, {z - d * (R < 2 ? 3.4f : R)}, back) == 1, "%s: Wahrzeichen nicht erreichbar, steht bei (%.1f %.1f)", I->name, double(P.m.p.x), double(P.m.p.y)); }
	tp(g, kSturmAn + V3{0, 0, .2f}, -kPi * .5f); run(g, .4f); CHECK(geht(g, {kSturmTor + V3{0, 1.6f, 0}}, back) == 1 && bietet(g, "zurueck.sturmreich") && g.use(0, "zurueck.sturmreich", 0), "kein Rueckweg"); run(g, .7f); CHECK(realmAt(P.m.p) == Realm::Sky && fernAt(P.m.p) == Fern::Kein && P.m.grounded(), "Rueckweg endet bei (%.1f %.1f %.1f)", double(P.m.p.x), double(P.m.p.y), double(P.m.p.z));
}
TEST(sturm_turm, "Sturmreich: im Blitzfaenger zu Fuss die Wendeltreppe hinauf bis auf die Plattform") {
	Game& g = offen(); int back = 0; const float y = yawOf(flat(sturmInseln()[2].c - kSturmTurm)); std::vector<V3> W{kSturmTurm + yawDir(y) * 3.0f}; for (int i = 1; i <= 86; ++i) W.push_back(kSturmTurm + yawDir(y + .55f + .1507f * float(i)) * 2.8f); tp(g, kSturmTurm + yawDir(y) * 8.f + V3{0, 0, .3f}, y + kPi); run(g, .5f); const size_t n = geht(g, W, back); const V3 p = g.players[0].m.p; CHECK(n == W.size() && p.z > kSturmTurm.z + 15.5f, "haengt nach Stufe %zu bei Hoehe %.2f", n, double(p.z - kSturmTurm.z));
}
TEST(sturm_rettung, "Sturmreich: wer faellt, steht kurz darauf wieder auf einer Insel") {
	Game& g = offen(); Player& P = g.players[0]; tp(g, kSturmAn + V3{0, 0, .2f}); run(g, 1); for (const V3& d : {V3{60, 0, 0}, V3{-45, -60, 10}, V3{30, 190, 5}}) { P.m.p = kSturmAn + d; P.m.v = {}; bool auf = false; for (int i = 0; i < 1200 && !auf; ++i) { g.tick(1 / 30.f); auf = P.m.grounded() && fernSicher(P.m.p); } CHECK(auf && fernAt(P.m.p) == Fern::Sturm, "faellt von (%.0f %.0f) ins Leere, endet bei %.0f", double(d.x), double(d.y), double(P.m.p.z)); }
}
TEST(sturm_blitze, "Sturmreich: Blitze treffen Inseln oder Fangstangen, nie die Luft daneben") {
	Game& g = offen(); int n = 0, st = 0; for (int k = 0; k < 400; ++k) { g.time = 10 + 6.5 * k; std::vector<Strike2> v; strikesNear(g, {0, 0, 910}, 260, v); for (const Strike2& s : v) { ++n; float z; const bool stange = std::any_of(sturmStangen().begin(), sturmStangen().end(), [&](const V3& p) { return dist(p, s.at) < .1f; }); st += stange; CHECK(stange || (sturmGrund(s.at.x, s.at.y, z) && std::fabs(z - s.at.z) < .1f), "Einschlag in die Luft bei (%.0f %.0f %.0f)", double(s.at.x), double(s.at.y), double(s.at.z)); } } printf("  %d Einschlaege, %d in Stangen\n", n, st); CHECK(n > 20 && st > n / 6, "%d Einschlaege, %d in Stangen", n, st);
}
