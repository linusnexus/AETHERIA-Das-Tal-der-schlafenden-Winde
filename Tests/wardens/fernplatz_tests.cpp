// Eclipse, der Riss und der Doppelgaenger an ihren Plaetzen hinter den Portalen: Lage, Wecken, Beute, Speichern vor Ort, Kampf im Kreis, der dort wirklich Platz hat
#include "kampf.h"
#include "Aether/Arena.h"
#include "Aether/Fernwelt.h"
#include "Aether/Items.h"
#include "Aether/Region.h"
using namespace kampf;

namespace {
Game& vorOrt(const char* id, int stufe) { // alle anderen besiegt, geruestet, einen Schritt vor der Weckstelle
	Game& g = fresh(); g.f.set("himmel.offen", 1); g.f.set("umbrael.offen", 1); for (const WardenDef& d : wardenDefs()) if (std::string(d.id) != id) g.f.set(std::string("boss.") + d.id + ".siege", 1); g.mod.rpg.grant(g, 0, stufe); g.f.set("p.a.klinge", 1); Pack& p = g.mod.tasche.grant(g, 0); Gear q; q.def = std::string("arm.") + armKey(Arm::Sword); q.level = stufe; q.plus = 3; q.rar = Rarity::Fine; p.on[0] = g.mod.tasche.put(g, 0, q); p.hand = 0; g.refresh();
	const FernPlatz* F = fernPlatz(id); const ArenaDef* A = arenaOf(id); if (F && A) { tp(g, F->p + yawDir(A->yaw) * (std::max(A->heap.x, A->heap.y) + 1.4f) + V3{0, 0, .2f}, A->yaw + kPi); run(g, .6f); } return g; }
const Interact* angebot(const Game& g, const std::string& id) { static std::vector<Interact> v; v.clear(); g.interacts(0, v); for (const Interact& i : v) if (i.id == id) return &i; return nullptr; }
constexpr struct { const char* id; Fern f; } kDrei[] = {{"doppel", Fern::Spiegel}, {"eclipse", Fern::Leere}, {"riss", Fern::Leere}};
}

TEST(fernplatz_wecken, "Fernplatz: Doppelgaenger, Eclipse und Riss schlafen auf ihren Plaetzen, wachen dort auf, bleiben dort und lassen ihre Waffe fallen") {
	for (const auto& D : kDrei) { const int i = wardenIndex(D.id); if (!nur(i)) continue; const FernPlatz* F = fernPlatz(D.id); const ArenaDef* A = arenaOf(D.id); CHECK(F && A && fernAt(F->p) == D.f, "%s hat keinen Platz", D.id); if (!F || !A) continue; Game& g = vorOrt(D.id, wardenLevel(i, 1)); const WardenSpot s = wardenSpot(g, i); CHECK(s.ok && dist(s.p, F->p) < .5f, "%s liegt nicht auf seinem Platz", D.id);
		const std::string w = std::string("hueter.") + D.id; const Interact* o = angebot(g, w); CHECK(o && o->enabled, "%s: %s", D.id, o ? o->why.c_str() : "kein Angebot"); CHECK(g.use(0, w, 0) && g.mod.hueter.find(i), "%s wacht nicht auf", D.id); g.players[0].fight.safe = 1e6f; run(g, 14); const WardenFight* k = g.mod.hueter.find(i); CHECK(k && fernAt(k->p) == D.f && std::fabs(k->p.z - s.p.z) < 6 && distXY(k->p, s.p) < k->R + 1, "%s ist nach vierzehn Sekunden weg vom Platz", D.id); if (k) printf("  %-9s Platz %.0f m, nach 14 s %.1f m von der Mitte, Hoehe %+.1f\n", D.id, double(k->R), double(distXY(k->p, s.p)), double(k->p.z - s.p.z)); g.mod.hueter.fights.clear();
		Pack& p = g.mod.tasche.grant(g, 0); int eigen = 0, satz = 0; for (int n = 0; n < 40; ++n) { p.all.resize(1); g.mod.tasche.drops.clear(); g.mod.tasche.spoils(g, {Source::Main, D.id, wardenLevel(i, 1), 1, g.players[0].m.p, -1}); for (const Drop& d : g.mod.tasche.drops) { const SetDef* z = setOf(d.gear.def); eigen += d.gear.def == std::string("eigen.") + D.id; satz += z && std::string(z->from) == D.id; } } CHECK(eigen > 0 && satz > 0, "%s: %d Mal die eigene Waffe, %d Ruestungsteile", D.id, eigen, satz); printf("  %-9s 40 Siege: %d Mal die Waffe, %d Ruestungsteile\n", D.id, eigen, satz); }
}
TEST(fernplatz_speichern, "Fernplatz: Speichern auf dem Kampfplatz, vor dem Wecken und mitten im Kampf, laedt wieder dort und der Hueter laesst sich wecken") {
	for (const auto& D : kDrei) for (int kampf_ = 0; kampf_ < 2; ++kampf_) { const int i = wardenIndex(D.id); if (!nur(i)) continue; Game& g = vorOrt(D.id, wardenLevel(i, 1)); const std::string w = std::string("hueter.") + D.id; if (kampf_) { CHECK(g.use(0, w, 0), "%s wacht nicht auf", D.id); g.players[0].fight.safe = 1e6f; run(g, 6); } const std::string s = g.save(); Game& h = fresh(); std::string e; CHECK(h.load(s, &e), "%s: %s", D.id, e.c_str()); const V3 a = h.players[0].m.p; int weg = 0; for (int k = 0; k < 60; ++k) { h.players[0].m.events.clear(); h.tick(1 / 30.f); for (auto& v : h.players[0].m.events) weg += v.e == Ev::Respawn; }
		CHECK(fernAt(a) == D.f && !weg && h.players[0].m.grounded() && dist(h.players[0].m.p, a) < 1.5f, "%s: nach dem Laden %.1f m daneben, %d Rettungen", D.id, double(dist(h.players[0].m.p, a)), weg); h.mod.hueter.fights.clear(); const FernPlatz* F = fernPlatz(D.id); const ArenaDef* A = arenaOf(D.id); tp(h, F->p + yawDir(A->yaw) * (std::max(A->heap.x, A->heap.y) + 1.4f) + V3{0, 0, .2f}, A->yaw + kPi); run(h, .6f); CHECK(h.use(0, w, 0) && h.mod.hueter.find(i), "%s wacht nach dem Laden nicht auf", D.id); h.mod.hueter.fights.clear(); }
}
TEST(fernplatz_kampf, "Fernplatz: auch im engeren Kreis des echten Platzes gewinnt ein guter Spieler auf gleicher Stufe") {
	for (const auto& D : kDrei) { const int i = wardenIndex(D.id); if (!nur(i)) continue; const float R = arenaOf(D.id)->r; int won = 0; for (int r = 0; r < 4; ++r) { Game& g = arena(i, wardenLevel(i, 1), Arm::Sword, 1, 3, R); g.mod.hueter.rng = Rng(uint32_t(100 + r)); Bot b; b.skill = .95f; b.rng = Rng(uint32_t(r + 1)); const Verlauf v = spiele(g, b, i, 600); won += v.won; printf("  %-9s Kreis %.0f m: %s nach %.0f s, %d Treffer, Rest %.0f %%\n", D.id, double(R), v.won ? "gewonnen" : "verloren", double(v.t), v.bites, double(v.light * 100)); } CHECK(won >= 2, "%s: im Kreis von %.0f m nur %d von 4 gewonnen", D.id, double(R), won); }
}
