// Das Gerippe: der Atem des Wals, Hedda und ihre drei Knoechelchen. Weg und Rueckweg stehen in fern_tests.cpp, Reviere und Schaetze in fernland_tests.cpp
#include "spiel.h"
#include "Aether/Fernland.h"
#include "Aether/Gerippe.h"
#include "Aether/Quest.h"
#include "lan.h"

namespace {
V3 ort(float x, float y, float h = .1f) { V3 p = kGerippeMitte + V3{x, y, 0}; fernwelt(Fern::Gerippe)->grund(p.x, p.y, p.z); p.z += h; return p; }
std::vector<Interact> bietet(const Game& g) { std::vector<Interact> b; g.interacts(0, b); return b; }
Game& hier(V3 p, double phase) { Game& g = fresh(); g.peaceful = true; g.hour = 12; g.hoursPerSec = 0; tp(g, p, kPi); run(g, 1.2f); g.time = std::floor(g.time / 40 + 1) * 40 + phase; g.tick(1 / 60.f); return g; }
}
TEST(gerippe_atem, "Gerippe: alle vierzig Sekunden ein Stoss, fuenf Sekunden vorher angesagt, dazwischen Ruhe") {
	float an = 0, sog = 0, ruhe = 0; for (int i = 0; i < 4000; ++i) { const float a = gerippeAtem(i * .01); an += a > .05f; sog += a < 0; ruhe += a == 0; CHECK(a <= 1 && a >= -1 && std::fabs(a - gerippeAtem(i * .01 + 40000)) < 1e-3f, "bei %.2f", i * .01); } printf("  Stoss %.1f s, Ansage %.1f s, Ruhe %.1f s\n", double(an * .01f), double(sog * .01f), double(ruhe * .01f)); CHECK(an > 400 && an < 650 && sog > 480 && ruhe > 2500);
}
TEST(gerippe_stoss, "Gerippe: der Stoss reisst um, wer frei steht, laesst Kampfplatz und Haus in Ruhe, und niemand faellt hinaus") {
	{ Game& g = hier(ort(-22, 10), 38); Player& P = g.players[0]; const V3 a = P.m.p; int luft = 0; for (int i = 0; i < 60 * 9; ++i) { g.tick(1 / 60.f); luft += !P.m.grounded(); } printf("  im Schiff %.1f m Richtung Schlund, %.1f s in der Luft\n", double(a.x - P.m.p.x), double(luft) / 60); CHECK(a.x - P.m.p.x > 5 && a.x - P.m.p.x < 45 && luft > 20 && P.m.grounded() && fernAt(P.m.p) == Fern::Gerippe); }
	for (V3 p : {kGerippeGallrich + V3{12, 5, .1f}, kGerippeMeister + V3{-14, 6, .1f}, kGerippeRast + V3{1, 1, .1f}, ort(80, 42)}) { Game& g = hier(p, 38); Player& P = g.players[0]; const V3 a = P.m.p; run(g, 9); CHECK(dist(a, P.m.p) < .6f, "(%.0f %.0f): %.1f m verschoben", double(p.x), double(p.y + 800), double(dist(a, P.m.p))); }
	for (V2 q : {V2{-140, 0}, {-112, 6}, {-62, 2.3f}, {-29, 1}, {70, 10}, {92, -26}, {20, -59}, {-60, -43}, {-108, -19}}) { Game& g = hier(ort(q.x, q.y, 2.6f), 38); Player& P = g.players[0]; int weg = 0; for (int i = 0; i < 60 * 14; ++i) { P.m.events.clear(); g.tick(1 / 60.f); for (auto& e : P.m.events) weg += e.e == Ev::Respawn; } CHECK(!weg && fernAt(P.m.p) == Fern::Gerippe && P.m.p.z > kGerippeMitte.z - 6, "vom Weg (%.0f %.0f) hinausgeworfen", double(q.x), double(q.y)); }
}
TEST(gerippe_segel, "Gerippe: der Stoss aus dem Atemloch traegt mit offenem Segel zum Korb, und vom Korb kommt man heil hinunter") {
	const V3 korb = kGerippeMitte + V3{-62, -72, 21}; Game& g = hier(ort(-36, -78, .3f), 38.5); Player& P = g.players[0]; float top = -1e9f; bool da = false; for (int i = 0; i < 60 * 24 && !da; ++i) { P.in = {}; P.in.jump = i > 60 * 2 && P.m.grounded() && i % 20 == 0; P.in.jumpHeld = P.in.jump; P.in.glide = P.m.mode == Move::Air && P.m.v.z < 7 && i % 6 == 0; const V3 q = flat(korb - P.m.p); if (P.m.p.z > korb.z + 1.5f || P.m.mode != Move::Glide) P.in.wish = P.m.p.z > korb.z + 1.5f ? norm(q) : V3{}; if (P.m.mode == Move::Glide && len(q) < 2.4f) P.in.drop = i % 6 == 0; g.tick(1 / 60.f); top = std::max(top, P.m.p.z - kGerippeMitte.z); da = P.m.grounded() && P.m.p.z > korb.z - .5f && len(q) < 4; }
	printf("  %.1f m hoch, steht bei (%.1f %.1f %.1f)\n", double(top), double(P.m.p.x), double(P.m.p.y + 800), double(P.m.p.z + 440)); CHECK(top > 22 && da, "der Korb ist nicht zu erreichen");
	const V3 z = kGerippeMitte + V3{-89.2f, -57.6f, 19.2f}; tp(g, z); run(g, 1); CHECK(P.m.grounded() && std::fabs(P.m.p.z - z.z) < .6f, "im hinteren Korb steht man nicht"); P.in = {}; P.in.wish = {0, 1, 0}; run(g, 8); P.in = {}; run(g, 2); CHECK(fernAt(P.m.p) == Fern::Gerippe && P.m.grounded(), "unter dem Korb");
}
TEST(gerippe_hedda, "Gerippe: Hedda ist da, spricht, nimmt die drei Knoechelchen und gibt den Lohn genau einmal") {
	Game& g = hier(ort(80, 34), 10); run(g, 2); const Npc* h = nullptr; for (const Npc& n : g.npcs) if (n.name == "Hedda") h = &n; CHECK(h && dist(h->m.p, kGerippeMitte + V3{80, 42, 0}) < 14, "Hedda steht nicht am Wirbelhaus"); auto rede = [&] { std::vector<DialogLine> d; CHECK(fernTalk(g.f, "Hedda", 12, d) && !d.empty()); std::string s; for (const DialogLine& l : d) { CHECK(l.who == "Hedda" && l.text.find("ß") == std::string::npos); s += l.text; } return s; };
	rede(); rede(); CHECK(g.f.has("gerippe.bitte") && !g.f.has("gerippe.ohr")); const FernLeben& L = *fernLeben(Fern::Gerippe); int n = 0; for (V3 p : {kGerippeMitte + V3{-91.9f, -59.6f, 19.3f}, ort(106.5f, -42.5f)}) { tp(g, p); run(g, .6f); for (const Interact& i : bietet(g)) if (i.id.rfind("gerippe.ohr", 0) == 0) { CHECK(g.use(0, i.id, 0)); ++n; break; } } CHECK(n == 2, "%d von zwei gefunden", n);
	{ tp(g, L.schaetze[0].p + V3{2, 0, .4f}, kPi); run(g, .8f); CHECK(g.players[0].m.grounded(), "in der Kajuete"); int k = 0; for (const Interact& i : bietet(g)) { if (i.id == "gerippe.ohr1") k |= 1; if (i.id == "fernland.gerippe.kajuete") k |= 2; } CHECK(k == 3, "Kajuete bietet %d", k); CHECK(g.use(0, "gerippe.ohr1", 0)); }
	rede(); CHECK(g.f.has("gerippe.ohr")); const size_t vor = g.mod.tasche.drops.size(); run(g, .5f); const size_t nach = g.mod.tasche.drops.size(); CHECK(nach > vor && g.f.has("gerippe.ohr.lohn"), "kein Lohn"); run(g, 1); CHECK(g.mod.tasche.drops.size() <= nach + 1); for (int i = 0; i < 20; ++i) rede();
}
TEST(gerippe_netz, "Gerippe im Koop: der Stoss trifft auch den Gast, zur selben Zeit") {
	Lan L(1); L.joinAll(); if (!L.all()) { CHECK(false, "nicht angekommen"); return; } Game &h = L.g(0), &c = L.g(1); const int gm = L.me(1); h.time = std::floor(h.time / 40 + 1) * 40 + 30; for (int i = 0; i < 60; ++i) L.step(); const V3 p = ort(-22, 10, .3f); c.players[size_t(gm)].m.teleport(p, 0); for (int i = 0; i < 90; ++i) L.step(); const float x0 = c.players[size_t(gm)].m.p.x; const double dt = std::fabs(h.time - c.time); for (int i = 0; i < 60 * 14; ++i) L.step(); const V3 a = c.players[size_t(gm)].m.p, b = h.players[size_t(gm)].m.p; printf("  Uhren %.2f s auseinander, Gast %.1f m verschoben, beim Gastgeber %.1f m daneben\n", dt, double(x0 - a.x), double(dist(a, b))); CHECK(x0 - a.x > 5 && dist(a, b) < 1.5f && dt < .5);
}
