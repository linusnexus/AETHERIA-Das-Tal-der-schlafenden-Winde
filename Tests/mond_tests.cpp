// Der Mondgarten: Mena und die drei Tropfen, das Licht, das hebt, die Treppe aus Brocken, das Haus. Weg und Rueckweg stehen in fern_tests.cpp, Reviere, Schaetze und Schwere in fernland_tests.cpp
#include "spiel.h"
#include "Aether/Fernland.h"
#include "Aether/Mond.h"
#include "Aether/Quest.h"

namespace {
V3 ort(float x, float y, float h = .1f) { V3 p = kMondMitte + V3{x, y, 0}; fernwelt(Fern::Mond)->grund(p.x, p.y, p.z); p.z += h; return p; }
std::vector<Interact> bietet(const Game& g) { std::vector<Interact> b; g.interacts(0, b); return b; }
Game& hier(V3 p, float yaw = 0) { Game& g = fresh(); g.peaceful = true; g.hour = 12; g.hoursPerSec = 0; tp(g, p, yaw); run(g, 1.2f); return g; }
bool nimmt(Game& g, const std::string& id) { for (const Interact& i : bietet(g)) if (i.id == id) return g.use(0, id, 0); return false; }
}
TEST(mond_licht, "Mondgarten: wer im Lichtkrater ins Licht tritt und springt, wird bis zum ersten Tropfen gehoben und kommt heil wieder herunter") {
	const V3 L = kMondMitte + V3{-62, -106, -13}; Game& g = hier(ort(-62, -106, .3f)); Player& P = g.players[0]; float hoch = 0; bool da = false; for (int i = 0; i < 60 * 25 && !da; ++i) { P.in = {}; P.in.jump = P.m.grounded() && i % 30 == 0; P.in.jumpHeld = P.in.jump; g.tick(1 / 60.f); hoch = std::max(hoch, P.m.p.z - L.z); da = P.m.p.z - L.z > 27 && nimmt(g, "mond.tropfen1"); }
	printf("  %.1f m hoch, Tropfen %s, zuletzt (%.1f %.1f %.1f) Art %d\n", double(hoch), da ? "gefangen" : "verpasst", double(P.m.p.x), double(P.m.p.y), double(P.m.p.z), int(P.m.mode)); CHECK(da && g.f.has("mond.tropfen1"), "der Tropfen ist nicht zu erreichen, hoch %.1f", double(hoch)); int weg = 0; for (int i = 0; i < 60 * 40; ++i) { P.in = {}; P.in.wish = P.m.grounded() ? V3{} : V3{1, 0, 0}; P.m.events.clear(); g.tick(1 / 60.f); for (auto& e : P.m.events) weg += e.e == Ev::Respawn; if (P.m.grounded() && distXY(P.m.p, L) > 8) break; } CHECK(!weg && P.m.grounded() && fernAt(P.m.p) == Fern::Mond && g.players[0].fight.down <= 0, "nach dem Licht nicht heil unten");
}
TEST(mond_treppe, "Mondgarten: jeder Brocken der Treppe zum haengenden Garten ist mit einem Sprung zu erreichen, oben steht man") {
	const V3 K = kMondMitte + V3{72, 92, 27}; auto stein = [&](int i) { const float t = float(i) / 12, a = std::atan2(-13.f, -15.f) - .33f - float(i) * .37f, d = mix(18.f, 11.6f, t); return V3{K.x + std::cos(a) * d, K.y + std::sin(a) * d, kMondMitte.z + 2.6f + 23.2f * t}; };
	Game& g = hier(stein(0) + V3{0, 0, 2.5f}); Player& P = g.players[0]; int fehlt = 0; for (int i = 0; i < 13; ++i) { const V3 a = stein(i), b = i < 12 ? stein(i + 1) : K + V3{-1.5f, -1.5f, .2f}; bool da = false; for (float warte : {0.f, .25f, .5f}) { if (da) break; tp(g, a + V3{0, 0, 2.2f}, yawOf(b - a)); run(g, 1.6f); if (!P.m.grounded()) continue; for (int k = 0; k < 60 * 6 && !da; ++k) { P.in = {}; const V3 q = flat(b - P.m.p); const float l = len(q); if (float(k) / 60 >= warte && l > .5f) P.in.wish = norm(q) * std::min(1.f, l * .6f); P.in.jump = k == 0; P.in.jumpHeld = k < 40; P.in.sprint = true; g.tick(1 / 60.f); da = k > 20 && P.m.grounded() && l < 2.6f && std::fabs(P.m.p.z - b.z) < 2.6f; if (P.m.p.z < std::min(a.z, b.z) - 4) break; } } if (!da) { ++fehlt; printf("  Brocken %d -> %d: %.1f m weit, %.1f m hoeher, nicht geschafft\n", i, i + 1, double(distXY(a, b)), double(b.z - a.z)); } }
	CHECK(!fehlt, "%d Spruenge gehen nicht", fehlt);
}
TEST(mond_mena, "Mondgarten: Mena ist da, spricht, nimmt die drei Tropfen und gibt den Lohn genau einmal") {
	Game& g = hier(ort(-58, 48)); g.mod.rpg.grant(g, 0, 78); g.mod.tasche.grant(g, 0); run(g, 2); const Npc* h = nullptr; for (const Npc& n : g.npcs) if (n.name == "Mena") h = &n; CHECK(h && dist(h->m.p, kMondMitte + V3{-58, 55, 2}) < 26, "Mena steht nicht bei Haus und Beet: %s (%.1f %.1f %.1f)", h ? "da" : "fehlt", h ? double(h->m.p.x) : 0, h ? double(h->m.p.y) : 0, h ? double(h->m.p.z) : 0); auto rede = [&] { std::vector<DialogLine> d; CHECK(fernTalk(g.f, "Mena", 12, d) && !d.empty()); for (const DialogLine& l : d) CHECK(l.who == "Mena" && l.text.find("ß") == std::string::npos); };
	rede(); rede(); CHECK(g.f.has("mond.bitte") && !g.f.has("mond.wasser")); tp(g, kMondMitte + V3{68.2f, 93.5f, 27.6f}); run(g, 1.5f); CHECK(g.players[0].m.grounded() && nimmt(g, "mond.tropfen2"), "im haengenden Garten"); rede(); tp(g, ort(124 + 15.5f, -52.6f, .5f)); run(g, 1.f); CHECK(nimmt(g, "mond.tropfen3"), "am Kraterrand"); rede(); g.f.set("mond.tropfen1", 1); tp(g, ort(-58, 48)); run(g, 1.f);
	rede(); CHECK(g.f.has("mond.wasser")); const size_t vor = g.mod.tasche.drops.size(); run(g, .5f); const size_t nach = g.mod.tasche.drops.size(); CHECK(nach > vor && g.f.has("mond.wasser.lohn"), "kein Lohn: vorher %zu, nachher %zu", vor, nach); run(g, 1); CHECK(g.mod.tasche.drops.size() <= nach + 1); for (int i = 0; i < 20; ++i) rede();
}
TEST(mond_haus, "Mondgarten: ins Rundhaus geht man zu Fuss, durch die Tuer hinein und hinten ins Glashaus") {
	const V3 h = kMondMitte + V3{-58, 62, 2}; Game& g = hier(ort(-58, 49)); Player& P = g.players[0]; const V3 ziele[] = {h + V3{0, -8.5f, 0}, h + V3{0, -4.f, 0}, h + V3{2.4f, -1.5f, 0}, h + V3{2.4f, 2.f, 0}, h + V3{0, 5.f, 0}, h + V3{0, 9.f, 0}, h + V3{0, 14.f, 0}}; int n = 0; for (V3 z : ziele) { bool da = false; for (int k = 0; k < 60 * 8 && !da; ++k) { P.in = {}; const V3 q = flat(z - P.m.p); P.in.wish = norm(q); g.tick(1 / 60.f); da = len(q) < .5f; } if (!da) { printf("  Ziel %d nicht erreicht, steht (%.1f %.1f %.1f)\n", n, double(P.m.p.x - h.x), double(P.m.p.y - h.y), double(P.m.p.z - h.z)); break; } ++n; } CHECK(n == 7, "%d von 7", n);
}
TEST(mond_gezahnt, "Mondgarten: am grossen Krater zieht es im Sprung zur Mitte, solange der Hungermond lebt, sonst nicht") {
	for (int tot = 0; tot < 2; ++tot) { Game& g = hier(ort(124 - 10, 58, .2f)); if (tot) g.f.set("boss.hungermond.siege", 1); Player& P = g.players[0]; const V3 a = P.m.p; for (int i = 0; i < 90; ++i) { P.in = {}; P.in.jump = i == 0; P.in.jumpHeld = i < 30; g.tick(1 / 60.f); } const float s = distXY(a, kMondHunger) - distXY(P.m.p, kMondHunger); printf("  %s: %.2f m zur Mitte\n", tot ? "besiegt" : "hungrig", double(s)); CHECK(tot ? std::fabs(s) < .3f : s > .4f && s < 4); }
}
