// Szenen fuer das Licht: schreibt je Bild eine Vorschaudatei (sz_licht_<name>_<nr>) und daneben die Listen des Zeichners (.aef) samt Lampenraster und Streulicht.
// aether_licht <ordner> <szene> ...   Aufnahme: node Tools/Preview/probe.mjs 'bild/probe.html?welt=1&teil=lampen' out/x.png @sz_licht_nacht_0
#include "Aether/Boss.h"
#include "Aether/Folk.h"
#include "Aether/Frame.h"
#include "Aether/Grove.h"
#include "Aether/Hollow.h"
#include "shot.h"
#include <chrono>
#include <functional>
#include <map>
#include <memory>
using namespace aether; using namespace aether::layout;
struct Run {
	Game g; Show s; Options o; CamInput ci; MoveInput in; Frame f; std::string name, out; int nr = 0; const float dt = 1 / 60.f; double ms = 0, worst = 0; int frames = 0; std::vector<Light> more; std::function<void()> each;
	void start(V3 p, float yaw, float hour) { g.hour = hour; g.hoursPerSec = 0; g.wet = 0; Mover& m = g.players[0].m; m.teleport(p, yaw); for (int i = 0; i < 6; ++i) m.tick(dt, {}, g.env()); m.events.clear(); s.cam.reset(m); s.cam.yaw = yaw; }
	void step(int n = 1) { for (int i = 0; i < n; ++i) { Player& P = g.players[0]; P.aim = s.cam.aimDir(); P.eye = s.cam.out.p; MoveInput q = in; q.look = P.aim; P.in = q; P.m.events.clear(); g.events.clear(); g.tick(dt); s.tick(g, 0, dt, ci, o); if (each) each(); } }
	V3 ground(float x, float y, float h = .02f) const { return {x, y, g.world.terrain.height(x, y) + h}; }
	void frame(V3 from, V3 to, float fov) { const CamState keep = s.cam.out; s.cam.out.p = from; s.cam.out.q = lookQuat(to - from); s.cam.out.fov = fov; const size_t n = s.lights.size(); s.lights.insert(s.lights.end(), more.begin(), more.end()); const auto a = std::chrono::steady_clock::now(); f.build(g, s, 0, o, dt, 1280, 720); const double t = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count(); if (f.head.cut[0] < .5f) { ms += t; worst = std::max(worst, t); ++frames; } s.lights.resize(n); s.cam.out = keep; } // fov waagrecht
	void shot(V3 from, V3 to, float fov = 62, bool settle = true) { // fov senkrecht wie in den Vorschauszenen
		const float wide = 2 * std::atan(std::tan(rad(fov) * .5f) * 16 / 9) * 180 / kPi; if (settle) for (int i = 0; i < 90; ++i) frame(from, to, wide); frame(from, to, wide); const std::string id = "sz_licht_" + name + "_" + std::to_string(nr++); const size_t n = s.lights.size(); s.lights.insert(s.lights.end(), more.begin(), more.end()); writeShot(g, s, 0, out, id, &from, &to, wide); s.lights.resize(n);
		std::vector<uint8_t> b; writeFrame(f, s.stg, "{\"name\":\"" + id + "\"}", b, false); if (FILE* q = fopen((out + "/" + id + ".aef").c_str(), "wb")) { fwrite(b.data(), 1, b.size(), q); fclose(q); }
		printf("  %zu Lampen, %zu Raeume, hoechstens %d je Zelle, %zu in der Liste\n", f.rig.lamp.size(), f.rig.roomTex.size(), f.rig.grid.most, f.rig.grid.list.size()); }
};
int main(int argc, char** argv) {
	std::map<std::string, std::function<void(Run&)>> S; auto weather = [](Run& r, float rain) { r.g.weather = rain > 0 ? Weather::Rain : Weather::Clear; r.g.weatherT = 1e6f; r.g.rain = r.g.wet = r.g.cloud = rain; };
	auto dorf = [=](float hour, float rain) { return [=](Run& r) { for (const char* k : {"a.bank", "a.laternen"}) r.g.f.set(k, 1); r.g.rebuild(); r.start(r.ground(-2.5f, 13), 1.2f, hour); weather(r, rain); r.step(60); if (rain > 0) r.g.rain = r.g.wet = r.g.cloud = rain; r.shot(r.ground(-16, 4, 2.2f), kCarp + V3{6, 2, 1.6f}); r.shot(r.ground(9, 19, 1.8f), kMill + V3{-4, -2, 1.6f}); r.shot(r.ground(-34, -6, 15), {10, 26, 23}, 58); }; };
	S["nacht"] = dorf(22.6f, 0); S["regen"] = dorf(22.6f, 1); S["tag"] = dorf(10.5f, 0); S["abend"] = dorf(20.7f, 0);
	auto innen = [=](float hour) { return [=](Run& r) { for (const char* k : {"ilda.da", "ofen.lief", "a.toepferin", "a.laternen", "a.lehrling"}) r.g.f.set(k, 1); r.g.rebuild(); r.start(kPott + V3{2, 1.8f, .02f}, .3f, hour); weather(r, 0); r.step(60); r.shot(kPott + V3{-1, 1.6f, 1.7f}, kPott + V3{4.4f, -1.2f, .9f}, 72); r.shot(kPott + V3{3.4f, .2f, kPottF1 + 1.6f}, kPott + V3{.6f, 2.8f, kPottF1 + .8f}, 74); r.shot(kCarp + V3{-2.2f, -1.6f, 1.7f}, kCarp + V3{2, 1.4f, .9f}, 74); r.shot(kPott + V3{-9, -9, 2.2f}, kPott + V3{0, 0, 1.6f}, 62); }; };
	S["werkstatt"] = innen(22.6f); S["werkstatttag"] = innen(10.6f);
	S["grotte"] = [=](Run& r) { r.start(kGrotto + V3{-8, -1, .1f}, .1f, 12); weather(r, 0); r.step(30); r.shot(kGrotto + V3{-13, -1, 2}, kGrotto + V3{2, 1, 1.4f}, 66); r.shot(kGrotto + V3{-3, -3, 1.8f}, kGrotto + V3{6, 3, 1.6f}, 70); };
	S["halle"] = [=](Run& r) { r.g.f.set("umbrael.offen", 1); r.g.rebuild(); r.start(kThrone + V3{0, -8.5f, .1f}, kPi * .5f, 14); for (int i = 0; i < 60; ++i) { r.g.players[0].fight.light = 5; r.g.players[0].fight.safe = 1; r.step(); } r.shot(kThrone + V3{-1, -19, 1.8f}, kThrone + V3{0, 6, 5}, 70); uint32_t k = 7; auto u = [&] { k = k * 1664525u + 1013904223u; return float(k >> 8) / 16777216.f; }; static const Col c[4] = {{1, .22f, .10f, 1}, {.55f, .30f, 1, 1}, {.25f, .60f, 1, 1}, {1, .70f, .30f, 1}};
		for (int i = 0; i < 60; ++i) { Light l; const float a = u() * 2 * kPi, q = 4 + 24 * std::sqrt(u()); l.p = kThrone + V3{std::cos(a) * q, std::sin(a) * q, .4f + 3.5f * u()}; l.c = c[i & 3]; l.radius = 4 + 5 * u(); l.power = 1.6f; l.nightOnly = false; r.more.push_back(l); } r.shot(kThrone + V3{-1, -19, 1.8f}, kThrone + V3{0, 6, 5}, 70); r.shot(kThrone + V3{16, -17, 11}, kThrone + V3{-2, 4, 0}, 70); };
	auto weit = [](Run& r) { for (const char* k : {"umbrael.offen", "himmel.offen"}) r.g.f.set(k, 1); r.g.rebuild(); }; // die beiden anderen Welten: Pilze, Kristalle, Lichtadern ohne eigene Lampe
	S["tiefe"] = [=](Run& r) { weit(r); auto low = [](float x, float y, float h) { return V3{x, y, hollowFloor(x, y) + h}; }; const V3 c = villageMid(3); const float a = (villages()[3].houses[0].deg + villages()[3].houses[1].deg) * kPi / 360; r.start(c + yawDir(a + 2.6f) * 4.6f + V3{0, 0, .2f}, 0, 14); weather(r, 0); r.step(30); r.shot(c + yawDir(a + kPi) * 7 + V3{0, 0, 5.4f}, c + yawDir(a) * 4 + V3{0, 0, 1.6f}, 70); r.shot(low(136, 33, 2), low(163, 70, 9), 62); r.shot(low(160, 62, 3), low(214, 92, 4), 62); };
	S["himmel"] = [=](Run& r) { weit(r); const V3 c = villageMid(2); const float a = (villages()[2].houses[0].deg + villages()[2].houses[1].deg) * kPi / 360; r.start(c + yawDir(a + 2.6f) * 4.6f + V3{0, 0, .2f}, 0, 22.6f); weather(r, 0); r.step(30); r.shot(c + yawDir(a + kPi) * 7 + V3{0, 0, 5.4f}, c + yawDir(a) * 4 + V3{0, 0, 1.6f}, 70); r.shot(kLightTree + V3{-17, -20, 6}, kLightTree + V3{0, 0, 13}, 66); r.shot({374, 92, kRootHallZ + 3.4f}, {390, 86, kRootHallZ + 3}, 74); };
	S["gasse"] = [=](Run& r) { r.g.f.set("a.laternen", 1); r.g.rebuild(); r.start(r.ground(-2.5f, 13), 1.2f, 22.6f); weather(r, 0); r.step(30); const V3 a = r.ground(-26, 14, 1.7f), b = r.ground(20, 17, 1.7f); for (int i = 0; i < 12; ++i) { for (int n = 0; n < 24; ++n) { const float t = (float(i) + float(n) / 24) / 12; V3 p = mix(a, b, t); p.z = r.g.world.terrain.height(p.x, p.y) + 1.7f; r.frame(p, p + V3{8, .6f, -.1f}, 92); } const float t = float(i + 1) / 12; V3 p = mix(a, b, t); p.z = r.g.world.terrain.height(p.x, p.y) + 1.7f; r.shot(p, p + V3{8, .6f, -.1f}, 60, false); } };
	const std::string out = argc > 1 ? argv[1] : "out/preview"; for (int i = 2; i < argc; ++i) if (!S.count(argv[i])) { printf("Unbekannt: %s. Szenen:", argv[i]); for (auto& e : S) printf(" %s", e.first.c_str()); printf("\n"); return 1; }
	auto r = std::make_unique<Run>(); r->out = out; r->g.init(false); r->g.addPlayer("a", "A"); r->s.init(r->g); const auto fresh = r->g.f; // eine Welt fuer alle Szenen, der Aufbau dauert laenger als jedes Bild
	for (int i = 2; i < argc; ++i) { r->name = argv[i]; r->g.f = fresh; r->g.rebuild(); r->more.clear(); r->nr = r->frames = 0; r->ms = r->worst = 0; r->f.reset(); S[argv[i]](*r); printf("%s: im Mittel %.2f ms je Bild (alles, was Frame::build rechnet), hoechstens %.2f\n", argv[i], r->ms / std::max(1, r->frames), r->worst); fflush(stdout); }
	return 0;
}
