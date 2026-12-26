// Fell als Netz mit Knochen: derselbe Koerper wie auf dem alten Weg, nur dass je Bild allein die Lagen hinuebergehen
#include "Aether/Aurelion.h"
#include "Aether/Boss.h"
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
std::vector<Vertex> worn(const Handed& h, const std::string& skip = "") { std::vector<Vertex> o; for (const BodyCall& c : h.body) { if (c.mesh->id == skip) continue; const size_t n = o.size(); skinDual(*c.mesh, c.pose, 0, c.scale.empty() ? nullptr : &c.scale, o); if (c.bent) for (size_t k = n; k < o.size(); ++k) o[k].p = at(c.bend, o[k].p); } return o; }
std::vector<Vertex> all(const Geo& g, Mat skip) { std::vector<Vertex> o; for (size_t m = 0; m < size_t(Mat::Count); ++m) if (Mat(m) != skip) o.insert(o.end(), g.m[m].v.begin(), g.m[m].v.end()); return o; }
TEST(peltskin_nyxar, "Fellnetz: Nyxar auf der Bühne deckt sich mit der alten Gestalt") {
	struct Case { NyxSt st; NyxMove mv; float t; int phase; const char* name; }; const Case cases[] = {{NyxSt::Hover, NyxMove::Sweep, 1, 1, "steht"}, {NyxSt::Act, NyxMove::Sweep, 1.2f, 2, "Hieb"}, {NyxSt::Act, NyxMove::Blades, .7f, 1, "Klingen"}, {NyxSt::Reel, NyxMove::Sweep, 1.5f, 3, "wankt"}, {NyxSt::Wake, NyxMove::Sweep, 3.f, 1, "erwacht"}};
	for (const Case& c : cases) { NyxState s; s.st = c.st; s.mv = c.mv; s.phase = c.phase; s.p = {3, -2, 0}; s.yaw = .8f; NyxView v; for (int i = 0; i < 40; ++i) { s.t = c.t - float(40 - i) / 60; nyxShow(v, s, 1 / 60.f, double(i) / 60); } Geo g; Mesh shell; nyxGeo(v, s, .7, {20, 5, 2}, 10, g, shell); Handed h; nyxBody(v, s, .7, {20, 5, 2}, 10, h); CHECK(!h.body.empty()); for (const BodyCall& q : h.body) { const char* f = q.mesh->fault(); CHECK(f == nullptr, "%s: %s", q.mesh->id.c_str(), f ? f : ""); CHECK(q.pose.size() == q.mesh->bones.size()); }
		const std::vector<Vertex> a = all(g, Mat::Hair), b = worn(h, "nyxar.schatten"); const Gap x = gap(a, b, .06f), y = gap(b, a, .12f); std::printf("  %-8s %zu Netze, %zu Dreiecke, alt zu neu %.3f m im Mittel, %.1f%% weiter als 6 cm, hoechstens %.2f; neu zu alt %.1f%% weiter als 12 cm\n", c.name, h.body.size(), h.body.back().mesh->triangles(0) + h.body[0].mesh->triangles(0), double(x.mean), double(x.part * 100), double(x.worst), double(y.part * 100)); CHECK(x.part < .05f, "%s", c.name); }
	NyxState s; s.st = NyxSt::Hover; s.p = {}; NyxView v; nyxShow(v, s, .016f, 0); using Clock = std::chrono::steady_clock; Geo g; Mesh shell; Handed h; auto ms = [&](auto fn) { const auto t = Clock::now(); for (int i = 0; i < 20; ++i) fn(i); return std::chrono::duration<double, std::milli>(Clock::now() - t).count() / 20; }; const double a = ms([&](int i) { g = {}; shell.clear(); nyxGeo(v, s, i * .1, {9, 0, 2}, 10, g, shell); }), n = ms([&](int i) { h.clear(); nyxBody(v, s, i * .1, {9, 0, 2}, 10, h); }); std::printf("  Nyxar nah: alt %.2f ms, neu %.3f ms\n", a, n); CHECK(n * 5 < a);
}
TEST(peltskin_aurelion, "Fellnetz: Aurelion auf der Bühne deckt sich mit der alten Gestalt") {
	struct Case { AurSt st; AurMove mv; float t; int phase; const char* name; }; const Case cases[] = {{AurSt::Hover, AurMove::Claw, 1, 1, "schwebt"}, {AurSt::Act, AurMove::Claw, .9f, 1, "Pranke"}, {AurSt::Act, AurMove::Beam, 1.9f, 2, "Strahl"}, {AurSt::Reel, AurMove::Claw, 2.2f, 1, "liegt"}, {AurSt::Act, AurMove::Wheel, 3.f, 3, "Rad"}};
	for (const Case& c : cases) { AurState s; s.st = c.st; s.mv = c.mv; s.phase = c.phase; s.p = {3, -2, 8}; s.yaw = .8f; AurView v; for (int i = 0; i < 60; ++i) { s.t = c.t - float(60 - i) / 60; aurShow(v, s, 1 / 60.f, double(i) / 60); } Geo g; Mesh shell; aurGeo(v, s, {20, 5, 2}, 10, g, shell); const std::vector<V3> tips = v.tips; Handed h; aurBody(v, s, {20, 5, 2}, h); CHECK(h.body.size() == 2); CHECK(tips.size() == v.tips.size()); for (size_t i = 0; i < tips.size(); ++i) CHECK(dist(tips[i], v.tips[i]) < .01f); for (const BodyCall& q : h.body) { const char* f = q.mesh->fault(); CHECK(f == nullptr, "%s: %s", q.mesh->id.c_str(), f ? f : ""); CHECK(q.pose.size() == q.mesh->bones.size()); }
		const std::vector<Vertex> b = worn(h); const Gap f = gap(g[Mat::Fur].v, b, .15f), r = gap(all(g, Mat::Fur), b, .10f), y = gap(b, all(g, Mat::Count), .30f); std::printf("  %-8s %zu Dreiecke, %zu Dornen; Gefieder %.3f m im Mittel, %.1f%% weiter als 15 cm, hoechstens %.2f; Uebriges %.3f m, %.1f%% weiter als 10 cm, hoechstens %.2f; neu zu alt %.1f%% weiter als 30 cm\n", c.name, h.body[0].mesh->triangles(0) + h.body[1].mesh->triangles(0), h.prop.size(), double(f.mean), double(f.part * 100), double(f.worst), double(r.mean), double(r.part * 100), double(r.worst), double(y.part * 100)); CHECK(f.part < .06f, "%s", c.name); }
	AurState s; s.st = AurSt::Hover; s.p = {0, 0, 8}; AurView v; aurShow(v, s, .016f, 0); using Clock = std::chrono::steady_clock; Geo g; Mesh shell; Handed h; auto ms = [&](auto fn) { const auto t = Clock::now(); for (int i = 0; i < 20; ++i) fn(i); return std::chrono::duration<double, std::milli>(Clock::now() - t).count() / 20; }; aurBody(v, s, {9, 0, 2}, h); const double a = ms([&](int) { g = {}; shell.clear(); aurGeo(v, s, {9, 0, 2}, 10, g, shell); }), n = ms([&](int) { h.clear(); aurBody(v, s, {9, 0, 2}, h); }); std::printf("  Aurelion nah: alt %.2f ms, neu %.3f ms\n", a, n); CHECK(n * 5 < a);
}
TEST(peltskin_cost, "Fellnetz: je Bild rechnet der Kern nur noch Lagen") {
	using Clock = std::chrono::steady_clock; const Beast b = animal(Kin::Fox, Mood::Flee); FaunaView w; w.step(b, .016f); Geo g; BodyCall c; beastBody(b, w, 1, {9, 0, 0}, kFlat, c); auto ms = [&](auto fn) { const auto t = Clock::now(); for (int i = 0; i < 60; ++i) fn(i); return std::chrono::duration<double, std::milli>(Clock::now() - t).count() / 60; };
	const double a = ms([&](int i) { g = {}; beastShape(b, w, float(i) * .1f, {9, 0, 0}, kFlat, 3, g); }), n = ms([&](int i) { beastBody(b, w, float(i) * .1f, {9, 0, 0}, kFlat, c); }); std::printf("  Fuchs nah: alt %.3f ms, neu %.4f ms\n", a, n); CHECK(n * 5 < a);
}
