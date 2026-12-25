// Fell als Netz mit Knochen: derselbe Koerper wie auf dem alten Weg, nur dass je Bild allein die Lagen hinuebergehen
#include "Aether/Fauna.h"
#include "Aether/PeltSkin.h"
#include "test.h"
#include <array>
#include <chrono>
#include <map>
using namespace aether;

namespace {
struct Gap { float mean = 0, worst = 0, part = 0; }; // mittlerer und groesster Abstand, Anteil ueber lim
Gap gap(const std::vector<Vertex>& a, const std::vector<Vertex>& b, float lim, bool eyes = true) { // jeder Punkt aus a zum naechsten aus b
	const float g = lim * 4; std::map<std::array<int, 3>, std::vector<V3>> grid; auto cell = [&](V3 p) { return std::array<int, 3>{int(std::floor(p.x / g)), int(std::floor(p.y / g)), int(std::floor(p.z / g))}; }; for (const Vertex& q : b) grid[cell(q.p)].push_back(q.p);
	Gap r; size_t n = 0; for (const Vertex& q : a) { if (!eyes && q.u > 14) continue; float d = g; const auto c = cell(q.p); for (int x = -1; x < 2; ++x) for (int y = -1; y < 2; ++y) for (int z = -1; z < 2; ++z) if (const auto it = grid.find({c[0] + x, c[1] + y, c[2] + z}); it != grid.end()) for (const V3& p : it->second) d = std::min(d, dist(p, q.p)); r.mean += d; r.worst = std::max(r.worst, d); r.part += d > lim; ++n; } r.mean /= float(std::max<size_t>(1, n)); r.part /= float(std::max<size_t>(1, n)); return r;
}
const GroundFn kFlat = [](float, float, float) { return 0.f; };
Beast animal(Kin k, Mood m) { Beast b; b.id = 3; b.kin = k; b.mood = m; b.scale = 1.1f; b.p = {4, -2, k == Kin::Eagle && m != Mood::Perch ? 9.f : 0.f}; b.yaw = .7f; b.t = 1; b.speed = m == Mood::Flee ? kinDef(k).run : m == Mood::Soar ? 9.f : 0; b.v = yawDir(b.yaw) * b.speed; b.turn = .4f; b.phase = .3f; return b; }
}
TEST(peltskin_same, "Fellnetz: Tiere auf der Bühne stehen, laufen und schlafen wie auf dem alten Weg") {
	for (int k = 0; k < int(Kin::Count); ++k) for (Mood m : {Mood::Alert, Mood::Flee, Mood::Sleep, Mood::Threat}) {
		const bool bird = Kin(k) == Kin::Eagle; if (bird) m = m == Mood::Alert ? Mood::Soar : m == Mood::Sleep ? Mood::Perch : m; const Beast b = animal(Kin(k), m); FaunaView w; w.step(b, .016f); w.beat = .37f; w.bristle = 0; /* das Straeuben macht das Eckenprogramm */ BodyCall c; CHECK(beastBody(b, w, 12.3f, {20, 3, 1}, kFlat, c)); const char* f = c.mesh->fault(); CHECK(f == nullptr, "%s: %s", kinDef(Kin(k)).key, f ? f : ""); if (f) continue; CHECK(c.pose.size() == c.mesh->bones.size());
		Geo old; beastShape(b, w, 12.3f, {20, 3, 1}, kFlat, .5f, old); std::vector<Vertex> now; skinDual(*c.mesh, c.pose, 0, &c.scale, now); const float lim = kinDef(Kin(k)).h * .02f; Gap g = gap(old[Mat::Fur].v, now, lim), h = gap(now, old[Mat::Fur].v, lim);
		std::printf("  %-10s %-8s %6zu Dreiecke, alt zu neu %.4f m im Mittel, %.1f%% weiter als %.3f m, hoechstens %.3f; neu zu alt %.1f%% %.3f\n", kinDef(Kin(k)).key, moodName(m), c.mesh->triangles(0), double(g.mean), double(g.part * 100), double(lim), double(g.worst), double(h.part * 100), double(h.worst)); CHECK(g.part < .04f, "%s: %.3f", kinDef(Kin(k)).key, g.part);
	}
}
TEST(peltskin_cost, "Fellnetz: je Bild rechnet der Kern nur noch Lagen") {
	using Clock = std::chrono::steady_clock; const Beast b = animal(Kin::Fox, Mood::Flee); FaunaView w; w.step(b, .016f); Geo g; BodyCall c; beastBody(b, w, 1, {9, 0, 0}, kFlat, c); auto ms = [&](auto fn) { const auto t = Clock::now(); for (int i = 0; i < 60; ++i) fn(i); return std::chrono::duration<double, std::milli>(Clock::now() - t).count() / 60; };
	const double a = ms([&](int i) { g = {}; beastShape(b, w, float(i) * .1f, {9, 0, 0}, kFlat, 3, g); }), n = ms([&](int i) { beastBody(b, w, float(i) * .1f, {9, 0, 0}, kFlat, c); }); std::printf("  Fuchs nah: alt %.3f ms, neu %.4f ms\n", a, n); CHECK(n * 5 < a);
}
