// Ormund: die Glockenbank laesst sich betreten, samt Kapelle. Kampf, Schutz und Gestalt pruefen hueter_tests und gestalt_tests.
#include "../test.h"
#include "Aether/Arena.h"
#include "Aether/Game.h"
#include "Aether/Mover.h"
#include "Aether/Outland.h"
using namespace aether;

TEST(ormund_bank, "Ormund: die Glockenbank ist frei begehbar, die Kapelle hat Tuer, Innenraum und Rueckweg") {
	World w = protoGame().world; const ArenaDef* a = arenaOf("ormund"); if (!a) { CHECK(false, "kein Kampfplatz"); return; } size_t n = 0; for (const Geo& q : w.geos) if (q.id == "glockenbank") n = q.triangles(); CHECK(n > 10000 && n <= 61000, "%zu Dreiecke", n);
	MoveEnv e; e.world = &w; const Quat q = qYaw(a->yaw + kPi); const V3 c{a->p.x, a->p.y, a->z}; auto ort = [&](V3 l) { V3 p = c + rot(q, l); p.z = w.ground(p + V3{0, 0, 3.0f}); return p; }; Mover m; m.teleport(ort({0, 0, 0}) + V3{0, 0, .1f}, 0);
	auto geh = [&](V3 l, const char* wo) { const V3 z = ort(l); float t = 0; for (; t < 25 && len(flat(z - m.p)) > .35f; t += 1 / 30.f) { MoveInput in; in.wish = norm(flat(z - m.p)); in.look = in.wish; m.tick(1 / 30.f, in, e); } CHECK(len(flat(z - m.p)) <= .35f, "%s: haengt bei %.1f %.1f %.1f, noch %.1f m", wo, double(m.p.x), double(m.p.y), double(m.p.z), double(len(flat(z - m.p)))); };
	geh({28, 0, 0}, "vor die Tuer"); geh({32, 0, 0}, "durch die Tuer"); geh({35.5f, 0, 0}, "in die Kapelle"); geh({39.6f, 0, 0}, "durch die Bresche in den Turmsockel"); geh({35.5f, 0, 0}, "zurueck"); geh({28, 0, 0}, "hinaus");
	for (int i = 0; i < 12; ++i) { const float w0 = kTau * float(i) / 12; geh(rot(q.inv(), yawDir(w0) * 26.f), "rund um den Kampfkreis"); }
	int wege = 0; for (const LandWay& l : landWays()) for (size_t i = 1; i < l.pts.size(); ++i) { const V2 u = l.pts[i - 1] - a->p, v = l.pts[i] - a->p; if ((len(u) < 31) == (len(v) < 31)) continue; ++wege; const V2 innen = len(u) < len(v) ? u : v, aussen = len(u) < len(v) ? v : u; const V3 d = norm(V3{innen.x + aussen.x, innen.y + aussen.y, 0}); geh(rot(q.inv(), d * 26.f), "zum Tor"); geh(rot(q.inv(), d * 35.f), "durch das Ankertor"); geh(rot(q.inv(), d * 26.f), "wieder herein"); } CHECK(wege > 0, "kein Weg fuehrt hin");
}
