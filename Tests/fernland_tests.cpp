// Leben hinter den Portalen Gerippe, Tintenarchiv und Mondgarten: was fuer alle drei Welten gleich gilt. Eigenes steht in gerippe_tests.cpp, archiv_tests.cpp, mond_tests.cpp
#include "spiel.h"
#include "Aether/Fernland.h"
#include "Aether/Fernwelt.h"
#include "Aether/Nightfolk.h"
#include "Aether/Region.h"
#include "lan.h"

static const Fern kDrei[] = {Fern::Gerippe, Fern::Archiv, Fern::Mond};
static Game& dort(Fern f) { Game& g = fresh(); g.peaceful = false; g.hour = 12; g.hoursPerSec = 0; g.f.set("nacht.hinweis", 1); g.mod.rpg.grant(g, 0, 85); g.players[0].fight.light = g.maxLight(); tp(g, fernwelt(f)->an + V3{0, 0, .2f}, fernwelt(f)->anYaw); run(g, 1.f); return g; }

TEST(fernland_tabelle, "Fernland: Reviere und Schaetze stehen auf dem Boden ihrer Welt, neben den Kampfplaetzen, Stufen in der Spanne des Gebiets") {
	std::set<std::string> ids; for (Fern f : kDrei) { const FernLeben& L = *fernLeben(f); const Fernwelt& W = *fernwelt(f); const int reg = int(kRegGerippe) + int(f) - int(Fern::Gerippe); const RegionDef& R = regions()[size_t(reg)]; CHECK(L.f == f && !L.reviere.empty(), "%s: keine Reviere", W.id); std::set<int> art;
		for (const FernRevier& r : L.reviere) { float z = 0; CHECK(fernAt(r.p) == f && W.grund(r.p.x, r.p.y, z) && std::fabs(z - r.p.z) < 1.5f, "%s: Revier (%.0f %.0f %.0f) steht nicht auf dem Boden %.1f", W.id, double(r.p.x), double(r.p.y), double(r.p.z), double(z)); CHECK(nightRegion(r.kind) == reg && r.stufe >= R.lo && r.stufe <= R.hi && r.n > 0 && r.n <= 5, "%s: %s Stufe %d", W.id, mobDef(r.kind).name, r.stufe); CHECK(!nightBarred(r.p), "%s: Revier auf einem Kampfplatz", W.id); art.insert(int(r.kind)); }
		CHECK(art.size() == 3, "%s: %zu von drei Arten", W.id, art.size()); for (const FernSchatz& s : L.schaetze) { float z = 0; CHECK(ids.insert(s.id).second && *s.name && *s.text, "Schatz %s doppelt oder stumm", s.id); CHECK(fernAt(s.p) == f && W.grund(s.p.x, s.p.y, z), "Schatz %s liegt nirgends", s.id); CHECK(s.stufe >= R.lo && s.stufe <= R.hi, "Schatz %s Stufe %d", s.id, s.stufe); } }
}
TEST(fernland_reviere, "Fernland: am hellen Tag wartet das Revier, nach dem Sieg ist Ruhe, und Beute faellt") {
	for (Fern f : kDrei) { Game& g = dort(f); const FernLeben& L = *fernLeben(f); const FernRevier& R = L.reviere[0]; CHECK(g.fernDa(R.p), "der Ort steht nicht"); V3 da0 = R.p + norm(flat(fernwelt(f)->an - R.p)) * (R.r + 14); float gz = da0.z; CHECK(fernwelt(f)->grund(da0.x, da0.y, gz), "%s: kein Boden vor dem Revier", fernwelt(f)->id); da0.z = gz + .3f; /* der Boden steigt an: auf der Hoehe des Reviers stuende man darunter */ tp(g, da0, 0); g.players[0].fight.safe = 1e6f; run(g, 2.f); int n = 0; for (const Mob& b : g.mobs) n += b.kind == R.kind && (b.mal & kMalFern) && b.lvl == R.stufe; CHECK(n == R.n, "%s: %d statt %d Wesen", fernwelt(f)->id, n, R.n); run(g, 3.f); int m = 0; for (const Mob& b : g.mobs) m += b.st != MobSt::Fade; CHECK(m >= n, "%s: das Tageslicht vertreibt sie", fernwelt(f)->id);
		for (int k = 0; k < 40; ++k) { for (Mob& b : g.mobs) if (b.st != MobSt::Fade) { g.strikeMob(b, 0, 1e6f, {1, 0, 0}, 1); break; } g.tick(1 / 30.f); } run(g, 3.f); int da = 0; for (const Mob& b : g.mobs) da += b.kind == R.kind; CHECK(da == 0, "%s: %d kommen sofort wieder", fernwelt(f)->id, da); g.players[0].fight.safe = 0; }
}
TEST(fernland_platz, "Fernland: an jedem Revier ist Platz fuer alle seine Wesen, keine Lampe und kein Dach haelt sie fern") {
	for (Fern f : kDrei) { Game& g = dort(f); int i = 0; for (const FernRevier& R : fernLeben(f)->reviere) { int gut = 0; for (int k = 0; k < 24; ++k) { V3 q; gut += g.mobSpot(R.p, 0, R.r, q); } CHECK(gut >= 20, "%s: Revier %d (%s, %.0f %.0f) findet nur %d von 24 mal Platz", fernwelt(f)->id, i, mobDef(R.kind).name, double(R.p.x), double(R.p.y), gut); ++i; } }
}
TEST(fernland_schwere, "Fernland: im Mondgarten springt man hoch und faellt langsam, ueberall sonst wie immer") {
	float hoch[3], zeit[3]; for (int i = 0; i < 3; ++i) { Game& g = dort(kDrei[i]); g.peaceful = true; Player& P = g.players[0]; run(g, .5f); const float z = P.m.p.z; P.in.jump = P.in.jumpHeld = true; float top = 0; int n = 0; for (; n < 60 * 8; ++n) { g.tick(1 / 60.f); P.in.jump = false; top = std::max(top, P.m.p.z - z); if (n > 10 && P.m.grounded()) break; } P.in.jumpHeld = false; hoch[i] = top; zeit[i] = float(n) / 60; }
	printf("  Sprung: Gerippe %.2f m in %.2f s, Archiv %.2f m in %.2f s, Mond %.2f m in %.2f s\n", double(hoch[0]), double(zeit[0]), double(hoch[1]), double(zeit[1]), double(hoch[2]), double(zeit[2])); CHECK(std::fabs(hoch[0] - hoch[1]) < .05f && hoch[2] > hoch[0] * 1.9f && zeit[2] > zeit[0] * 1.6f, "keine geringe Schwere"); for (V3 p : {layout::kHome, V3{0, 0, 900}, V3{0, 0, -400}, V3{0, 0, -2100}, kTurmMid}) CHECK(fernSchwere(p) == 1, "Schwere ausserhalb des Mondes veraendert");
}
TEST(fernland_netz, "Fernland im Koop: Wesen der neuen Arten kommen beim Gast mit Art, Stufe und Mal an") {
	Lan L(1); L.joinAll(); if (!L.all()) { CHECK(false, "nicht angekommen"); return; } Game &h = L.g(0), &c = L.g(1); h.peaceful = false; h.mobs.clear(); const V3 p = h.players[0].m.p; for (int i = 0; i < 9; ++i) { const MobKind k = MobKind(int(kFernFirst) + i); Mob* b = h.spawnMob(k, p + yawDir(float(i) * .7f) * 9.f); if (!b) { CHECK(false, "erscheint nicht"); return; } b->mal = kMalFern; b->lvl = uint8_t(120 + i % 2); b->job = 1; b->hp = b->full(); } bool ok = false; for (int t = 0; t < 40 && !ok; ++t) { L.step(1); std::set<int> s; bool gut = true; for (const Mob& b : c.mobs) { s.insert(int(b.kind)); gut &= (b.mal & 127) == kMalFern && b.lvl >= 120 && b.lvl <= 121; } ok = s.size() == 9 && *s.begin() == int(kFernFirst) && gut; } CHECK(ok, "beim Gast stehen %zu Wesen", c.mobs.size());
}
