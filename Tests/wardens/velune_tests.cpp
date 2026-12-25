// Velune: Netze, Laternen im Schutz, Nachtkreis, begehbarer Leuchtturm
#include "kampf.h"
#include "Aether/Arena.h"
#include "../../Source/AetheriaCore/Private/Wardens/VeluneNetz.h"
using namespace kampf;

TEST(velune_netz, "Hueter Velune: Leib und Schwingen heil, Stufen leichter, nichts ueber der Grenze") {
	size_t summe = 0; for (const auto& m : {velune::leib(), velune::schwingenNetz(0), velune::schwingenNetz(1)}) { CHECK(!m->fault(), "%s", m->fault()); CHECK(m->lod.size() >= 3, "%zu Stufen", m->lod.size()); summe += m->triangles(0); for (size_t i = 1; i < m->lod.size(); ++i) CHECK(m->triangles(int(i)) * 10 < m->triangles(int(i) - 1) * 7, "Stufe %zu zu schwer", i); }
	CHECK(summe > 60000 && summe < 140000, "%zu Dreiecke", summe);
}
TEST(velune_laternen, "Hueter Velune: Schutz sind drei Laternen, die stehen bleiben und nacheinander brennen") {
	const int i = wardenIndex("velune"); const WKit* k = wardenKit(i); CHECK(k && k->phases == 3 && k->guard.size() >= 2, "kein Regelsatz"); if (!k) return;
	bool reihe = false, trinkt = false; for (const WGuard& g : k->guard) { reihe |= g.art == WSeal::Order && g.n == 3; trinkt |= g.art == WSeal::Lure; CHECK(g.aide >= 0 && k->aides[size_t(g.aide)].speed <= 0, "eine Laterne laeuft"); } CHECK(reihe && trinkt, "Schutz fehlt");
	for (const WAideDef& a : k->aides) CHECK(a.h > 2.6f && a.speed <= 0, "%s zu klein oder beweglich", a.name);
}
TEST(velune_turm, "Hueter Velune: Leuchtturm zu Fuss vom Kampfplatz bis auf den Umgang und zurueck") {
	Game& g = fresh(); World& w = g.world; const int a = w.nav.find("velune.kreis"), b = w.nav.find("velune.see"); CHECK(a >= 0 && b >= 0, "Wegpunkte fehlen"); if (a < 0 || b < 0) return;
	for (bool lauf : {false, true}) { Mover m; m.teleport(w.nav.n[size_t(a)].p + V3{0, 0, .2f}, 0); for (int ziel : {b, a}) { const std::vector<int> r = w.nav.route(w.nav.nearest(m.p), ziel); CHECK(!r.empty(), "kein Weg"); std::vector<V3> p; for (int n : r) p.push_back(w.nav.n[size_t(n)].p); Walker k; k.start(p); MoveEnv e; e.world = &w; float t = 0; while (!k.done() && !k.failed && t < 240) { m.tick(1 / 30.f, k.drive(m, 1 / 30.f, lauf), e); t += 1 / 30.f; } CHECK(k.done(), "haengt bei %s (%.1f %.1f %.1f)", w.nav.n[size_t(r[std::min(k.i, r.size() - 1)])].id.c_str(), double(m.p.x), double(m.p.y), double(m.p.z)); CHECK(std::fabs(m.p.z - w.nav.n[size_t(ziel)].p.z) < .5f, "falsche Hoehe %.2f", double(m.p.z)); } }
}
