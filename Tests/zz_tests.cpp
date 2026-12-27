#include "spiel.h"
#include "desk.h"
#include "Aether/Arena.h"
#include "Aether/Fernwelt.h"
#include "Aether/Region.h"
#include "Aether/Saga.h"
#include "Aether/Warden.h"
TEST(zz_silber, "zzprobe Silber") {
	Desk d; d.play(layout::kSquare + V3{0, 0, .3f}, 0, 11); for (const ArenaDef& a : arenas()) { d.f().set(std::string("boss.") + a.warden + ".siege", 1); } d.g().rebuild();
	for (size_t i = 0; i < wardenDefs().size(); ++i) { const ArenaDef* a = arenaOf(wardenDefs()[i].id); if (!a || !wardenKit(int(i))) continue; const WardenSpot s = wardenSpot(d.g(), int(i)); const V3 w = s.p + yawDir(a->yaw) * std::min(12.f, a->r - 3); d.to(w + V3{0, 0, .3f}, wrapPi(a->yaw + kPi)); const float z0 = d.g().world.ground(s.p + V3{0, 0, 2}); float m = z0; for (int k = 0; k < 60; ++k) { d.step(1); m = std::max(m, d.g().world.ground(s.p + V3{0, 0, 2})); } const RayHit h = d.g().world.col.ray(s.p + V3{0, 0, 3}, {0, 0, -1}, 20.f);
		printf("zz %s platz %.2f boden %.2f nach 1 s %.2f strahl %.2f fern %d\n", a->warden, double(s.p.z), double(z0), double(m), double(h.hit ? h.p.z : -9999), int(fernAt(s.p))); }
}
