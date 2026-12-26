#include "spiel.h"
#include "Aether/Saga.h"
#include "Aether/Market.h"
#include "Aether/Craft.h"
TEST(zz, "Sagaort") { Game& g = fresh(); for (const char* k : {"a.bank", "a.laternen", "a.tafel", "a.garten", "a.toepferin", "a.windrad", "a.tonrohr", "a.kuehlrinne", "a.badehaus", "a.gondel", "glocke.1", "glocke.2", "glocke.3", "faden.ende"}) g.f.set(k, 1); g.rebuild();
	for (const auto& t : tradePosts()) if (len(V2{t.p.x, t.p.y}) < 120) printf("%s %.1f %.1f\n", t.id, t.p.x, t.p.y);
	auto frei = [&](V3 p) { float m = 9; for (float z : {.5f, 1.3f, 2.2f, 3.f}) for (int i = 0; i < 32; ++i) { const V3 d = rot(qYaw(kTau * i / 32), V3{1, 0, 0}); const RayHit h = g.world.col.ray(p + V3{0, 0, z}, d, 9); if (h.hit) m = std::min(m, h.t); } return m; };
	for (float y = 40; y >= 0; y -= 2) { printf("%4.0f ", y); for (float x = -26; x <= 30; x += 2) { const float z = g.world.terrain.height(x, y); const float gr = g.world.ground({x, y, z + 6}); float sl = 0; for (float a = 0; a < 6; a += 1.57f) sl = std::max(sl, std::fabs(g.world.terrain.height(x + 3 * std::cos(a), y + 3 * std::sin(a)) - z)); const float m = gr > z + .3f ? 0 : frei({x, y, z}); printf("%c", m < 1 ? '#' : sl > .5f ? '~' : '0' + int(m)); } printf("\n"); } printf("quer -26..30\n"); }
