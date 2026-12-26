#include "spiel.h"
#include "Aether/Saga.h"
TEST(zz, "Sagaort") { Game& g = fresh(); for (const char* k : {"a.bank", "a.laternen", "a.tafel", "a.garten", "a.toepferin", "a.windrad", "a.tonrohr", "a.kuehlrinne", "a.badehaus", "a.gondel", "glocke.1", "glocke.2", "glocke.3", "faden.ende"}) g.f.set(k, 1); g.rebuild();
	auto frei = [&](V3 p) { float m = 9; for (float z : {.5f, 1.3f, 2.2f, 3.f}) for (int i = 0; i < 32; ++i) { const V3 d = rot(qYaw(kTau * i / 32), V3{1, 0, 0}); const RayHit h = g.world.col.ray(p + V3{0, 0, z}, d, 9); if (h.hit) m = std::min(m, h.t); } return m; };
	for (float y = 36; y >= 23; y -= 1) { printf("%4.0f ", y); for (float x = -8; x <= 12; x += 1) { const float z = g.world.terrain.height(x, y); printf(" %4.1f/%.0f", z, g.world.ground({x, y, z + 6}) > z + .3f ? 0.f : frei({x, y, z})); } printf("\n"); }
	const auto& N = g.world.nav.n; for (size_t i = 0; i < N.size(); ++i) for (int j : N[i].to) if (j > int(i)) { const V3 a = N[i].p, b = N[size_t(j)].p; if (len(V2{a.x - 1.5f, a.y - 30}) < 14 || len(V2{b.x - 1.5f, b.y - 30}) < 14) printf("%s %.1f %.1f -> %s %.1f %.1f\n", N[i].id.c_str(), a.x, a.y, N[size_t(j)].id.c_str(), b.x, b.y); } }
