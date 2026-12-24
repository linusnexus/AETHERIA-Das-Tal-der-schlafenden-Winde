// Buehne: Koerper mit Knochen, Effekte mit Zeitleiste, Grenzen
#include "Aether/FxKit.h"
#include "Aether/Game.h"
#include "test.h"
using namespace aether;

static std::shared_ptr<SkinMesh> arm() { // zwei Glieder, in der Mitte weich gemischt
	auto m = std::make_shared<SkinMesh>(); m->id = "probe"; m->bones = {{"a", -1, {{0, 0, 0}, {}}}, {"b", 0, {{1, 0, 0}, {}}}}; SkinLod L; for (int i = 0; i <= 20; ++i) for (int k = 0; k < 6; ++k) { SkinVertex q; const float x = float(i) * .1f, a = kTau * float(k) / 6; q.p = {x, .1f * std::cos(a), .1f * std::sin(a)}; q.n = {0, std::cos(a), std::sin(a)}; const float w = smooth(.8f, 1.2f, x); q.b[1] = 1; q.w[0] = 1 - w; q.w[1] = w; L.v.push_back(q); }
	for (uint32_t i = 0; i < 20; ++i) for (uint32_t k = 0; k < 6; ++k) { const uint32_t a = i * 6 + k, b = i * 6 + (k + 1) % 6; for (uint32_t e : {a, b, b + 6, a, b + 6, a + 6}) L.i.push_back(e); } L.parts = {{Mat::Stone, 0, uint32_t(L.i.size()), 0}}; m->lod.push_back(std::move(L)); m->bound(); return m;
}
TEST(stage_skin, "Bühne: Körper folgt seinen Knochen, Fehler im Netz fallen auf") {
	const auto m = arm(); CHECK(m->fault() == nullptr); Geo rest, bent; skinTo(*m, m->restPose(), 0, {}, rest); CHECK(rest[Mat::Stone].v.size() == m->lod[0].v.size()); float d = 0; for (size_t i = 0; i < rest[Mat::Stone].v.size(); ++i) d = std::max(d, dist(rest[Mat::Stone].v[i].p, m->lod[0].v[m->lod[0].i.empty() ? 0 : i].p)); CHECK(rest.triangles() == m->triangles());
	std::vector<Xf> pose = m->restPose(); pose[1].q = qYaw(kPi * .5f); skinTo(*m, pose, 0, {}, bent); float far = 0; for (const Vertex& q : bent[Mat::Stone].v) far = std::max(far, q.p.y); CHECK(far > .98f && far < 1.15f, "Ende bei %.2f", far); // das vordere Glied zeigt jetzt nach +Y
	auto bad = *m; bad.lod[0].v[3].w[0] = .2f; bad.lod[0].v[3].w[1] = .2f; CHECK(bad.fault() != nullptr); bad = *m; bad.lod[0].i[5] = 9999; CHECK(bad.fault() != nullptr);
}
TEST(stage_table, "Bühne: gleiche Netze belegen nur einen Platz, die Knochen liegen lückenlos") {
	Stage s; const auto a = arm(), b = arm(); s.begin(.016f); s.body(a, a->restPose(), {}, 1); s.body(a, a->restPose(), {}, 2); s.body(b, b->restPose(), {}, 3); CHECK(s.skins.size() == 2); CHECK(s.bodies.size() == 3); CHECK(s.bodies[0].mesh == s.bodies[1].mesh); CHECK(s.bodies[2].bone0 == 4); CHECK(s.bones.size() == 6); for (float x : s.bones[3].m) CHECK(std::isfinite(x)); s.begin(.016f); CHECK(s.bodies.empty() && s.bones.empty() && s.skins.size() == 2);
}
TEST(stage_fx, "Bühne: Effekte laufen gestaffelt, enden von selbst und achten auf die Einstellungen") {
	Stage s; int late = 0; float t = 0; for (int i = 0; i < 90; ++i) { s.begin(1 / 60.f); FxKit f(s); f.rng = s.rng; if (i == 0) { f.flare({0, 0, 1}, 2, .2f, hex(0xffd27a)); f.after(.5f, [&late](FxKit& q) { ++late; q.ring({}, {0, 0, 1}, .5f, 4, .4f, .5f, hex(0xffffff)); q.after(.25f, [&late](FxKit&) { ++late; }); }); } f.run(1 / 60.f); s.rng = f.rng; t += 1 / 60.f; if (t < .48f) CHECK(late == 0); if (i == 0) CHECK(!s.born.empty()); if (i == 10) CHECK(!s.lights.empty(), "das Licht klingt nach"); } CHECK(late == 2); CHECK(s.later.empty(), "%zu Schritte bleiben haengen", s.later.size()); CHECK(s.lights.empty());
	FxKit f(s); Burst b; f.density = 1; s.sparks.clear(); f.burst({}, {0, 0, 1}, 100, b); const size_t full = s.sparks.size(); s.sparks.clear(); f.density = .2f; f.burst({}, {0, 0, 1}, 100, b); CHECK(full == 100 && s.sparks.size() <= 21, "%zu, %zu", full, s.sparks.size()); s.sparks.clear(); f.density = 0; f.burst({}, {0, 0, 1}, 9, b, true); CHECK(s.sparks.size() == 9, "Kernformen fallen nie weg"); f.reduced = true; f.kick(1); CHECK(s.kick.trauma < .4f);
	for (const Shape& q : s.born) CHECK(std::isfinite(q.p.x + q.d.x + q.s0 + q.s1)); CHECK(fxPack("allgemein") == 0); CHECK(fxPack("vharok") > 0); CHECK(fxPack("scythe") > fxPack("sword"));
}
