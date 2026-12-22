// Szenen: spielt Ablaeufe mit echter Eingabe in der echten Welt und legt Bilder aus der Spielkamera ab.
// Aufruf: aether_scene <ausgabeordner> <szene> ...      danach: node Tools/Preview/shoot.mjs <bilder> sz_<szene>_<n>
#include "Aether/Show.h"
#include "Aether/Layout.h"
#include "dump.h"
#include <functional>
#include <memory>
#include <set>
using namespace aether; using namespace aether::layout;

struct Run {
	Game g; Show s; Options o; CamInput ci; MoveInput in; std::string name, out; int shotN = 0; const float dt = 1.f / 60.f; bool cast = false, down = false; 
	void start(V3 p, float yaw, float hour = 15.5f) { g.hour = hour; g.hoursPerSec = 0; g.wet = 0; Mover& m = g.players[0].m; m.teleport(p, yaw); for (int i = 0; i < 6; ++i) m.tick(dt, {}, g.env()); m.events.clear(); s.cam.reset(m); s.cam.yaw = yaw; }
	void step(int n = 1) { for (int i = 0; i < n; ++i) { Player& P = g.players[0]; P.aim = s.cam.aimDir(); P.eye = s.cam.out.p; MoveInput q = in; q.look = P.aim; P.in = q; P.m.events.clear(); g.events.clear(); if (cast || down || P.cast.st != Cast::Idle || P.cast.swinging) g.castInput(0, down, cast, dt); down = false; g.tick(dt); in.jump = in.glide = in.drop = false; s.tick(g, 0, dt, ci, o); ci.yaw = ci.pitch = ci.zoom = 0; } }
	void face(V3 t) { const V3 d = t - s.cam.out.p; s.cam.yaw = yawOf(d); s.cam.pitch = std::atan2(d.z, len(flat(d))); }
	void shot(const V3* from = nullptr, const V3* to = nullptr, float fov = 0) {
		const std::string id = "sz_" + name + "_" + std::to_string(shotN++); Dump d(out + "/" + id); auto put = [&](const Geo& a, const Xf& x, const std::string& nm) { Geo q; q.id = nm; for (size_t m = 0; m < size_t(Mat::Count); ++m) if (!a.m[m].empty()) q.m[m].append(a.m[m], x); d.geo(q); };
		for (size_t i = 0; i < s.pl.size(); ++i) if (g.players[i].used && !(i == 0 && s.cam.hideLocal && !from)) { Geo a; s.pl[i].build(a); put(a, {s.pl[i].origin, {}}, "figur"); } for (size_t i = 0; i < s.np.size(); ++i) if (s.npVisible[i] && dist(g.npcs[i].m.p, s.cam.out.p) < 90) { Geo a; s.np[i].build(a); put(a, {s.np[i].origin, {}}, "figur"); }
		for (size_t i = 0; i < g.world.dyn.size(); ++i) if (s.dynOn[i]) put(g.world.dyn[i].geo, s.dynX[i], "teil"); for (const Part& p : s.parts) for (const Xf& x : p.at) put(p.geo, x, p.id); d.geo(s.canal); d.geo(g.buildGeo); { Geo a; a.id = "fest"; s.fx.solids(g, a); d.geo(a); } CamState c = s.cam.out; if (from) { c.p = *from; c.q = lookQuat(*to - *from); c.fov = fov; } { Geo a; s.fx.build(g, s.pl, c, a); put(a, {s.fx.origin, {}}, "effekte"); }
		const V3 t = c.p + rot(c.q, {8, 0, 0}); const Mover& m = g.players[0].m; char b[900]; const float vf = 2 * std::atan(std::tan(rad(c.fov) * .5f) * 720.f / 1280.f) * 180.f / kPi;
		snprintf(b, sizeof b, "],\"shot\":{\"from\":[%g,%g,%g],\"to\":[%g,%g,%g],\"fov\":%g,\"hour\":%g,\"rain\":%g,\"wet\":%g,\"over\":%g,\"t\":%g,\"exp\":%g,\"push\":[%g,%g,%g,%g],\"body\":[%g,%g,%g],\"sunv\":[%g,%g,%g],\"under\":%g,\"hide\":[\"dyn:\"%s],\"lights\":[", c.p.x, c.p.y, c.p.z, t.x, t.y, t.z, vf, g.hour, g.rain, g.wet, sat(g.rain * .9f + (g.cloud - .3f) * .45f), std::fmod(g.time, 3600.0), s.exposure, s.fx.push.x, s.fx.push.y, s.fx.push.z, s.fx.pushT, m.p.x, m.p.y, m.p.z, g.sunDir().x, g.sunDir().y, g.sunDir().z, s.under, g.f.has("glocke.1") ? "" : ",\"kinderdrachen\""); d.js += b;
		bool f = true; for (const Light& l : s.lights) { snprintf(b, sizeof b, "%s[%g,%g,%g,%g,%g,%g,%g,%g,0]", f ? "" : ",", l.p.x, l.p.y, l.p.z, l.c.r, l.c.g, l.c.b, l.radius, l.power); d.js += b; f = false; } d.js += "]},\"lights\":["; d.finish(); printf("%s: %zu Dreiecke, %zu Teilchen, %zu Striche, Kamera (%.1f %.1f %.1f)\n", id.c_str(), d.tris, s.fx.ps.size(), s.fx.st.size(), c.p.x, c.p.y, c.p.z);
	}
	void side(float a, float dst = 4.2f, float h = 1.2f, float fov = 55) { const Mover& m = g.players[0].m; const V3 t = m.p + V3{0, 0, 1.0f}, f = t + yawDir(m.yaw + a) * dst + V3{0, 0, h - 1.f}; shot(&f, &t, fov); }
	void power(Power p) { g.f.set(std::string("p.a.kraft.") + powerDef(p).key, 1); g.players[0].cast.sel = p; }
	V3 ground(float x, float y) const { return {x, y, g.world.terrain.height(x, y) + .02f}; }
};
int main(int argc, char** argv) {
	std::map<std::string, std::function<void(Run&)>> S;
	S["balkon"] = [](Run& r) { r.start(kMill + V3{-.9f, -5.1f, kMillF2 + .02f}, -.12f, 7.6f); r.step(120); r.shot(); };
	S["vorspann"] = [](Run& r) { r.start(kMill + V3{-.9f, -5.1f, kMillF2 + .02f}, -.12f, 8.6f); r.g.wet = 1; r.g.intro = true; r.g.introT = 0; static const int f[6] = {12, 34, 66, 22, 70, 86}; for (int n : f) { r.step(n); r.shot(); } };
	S["kick"] = [](Run& r) { r.start(r.ground(46, -13), .1f, 16.4f); r.step(30); r.in.wish = {1, 0, 0}; r.step(50); r.in.jump = r.in.jumpHeld = true; r.step(16); r.in.jump = true; r.step(5); r.side(1.7f); r.step(4); r.side(1.7f); r.step(6); r.side(1.7f); r.shot(); r.step(8); r.side(1.7f); };
	S["gleiten"] = [](Run& r) { r.start(kLedge + V3{-6, -6, 26}, 3.f, 9.f); r.g.players[0].m.v = {-9, 1, 0}; r.in.wish = {-1, .1f, 0}; r.in.stick = {0, 1}; r.in.glide = true; r.step(100); r.shot(); r.in.stick = {1, .6f}; r.step(50); r.shot(); r.side(2.6f, 5.f, 1.6f); };
	S["aufwind"] = [](Run& r) { r.g.f.set("aufwind.dauerhaft", 1); r.start(kUpA + V3{8, -6, 16}, -.8f, 17.4f); r.g.players[0].m.v = {6, -6, 0}; r.in.wish = norm(flat(kUpB - kUpA)); r.in.stick = {0, 1}; r.in.glide = true; r.step(200); r.shot(); };
	S["wasser"] = [](Run& r) { r.start(r.ground(76, -3.5f), .3f, 10.5f); r.step(20); r.power(Power::Water); r.face({86, -8, 24}); r.down = r.cast = true; r.step(90); r.shot(); r.side(1.4f, 4.6f, 1.3f); r.cast = false; r.step(6); r.shot(); };
	S["wind"] = [](Run& r) { r.start(r.ground(-34, 20), .9f, 17.8f); r.step(20); r.power(Power::Wind); r.down = r.cast = true; r.step(16); r.side(1.6f, 5.f); r.shot(); };
	S["wurzel"] = [](Run& r) { r.start(r.ground(47, -4.4f), 1.4f, 11.f); r.step(20); r.power(Power::Root); r.face({47.5f, 6.f, r.g.world.terrain.height(47.5f, 6.f)}); r.step(10); r.face({47.5f, 6.f, r.g.world.terrain.height(47.5f, 6.f)}); r.down = r.cast = true; r.step(60); r.cast = false; r.shot(); r.step(140); r.shot(); };
	S["frost"] = [](Run& r) { r.start(kPool + V3{-9.5f, -2, .6f}, .2f, 8.5f); r.step(20); r.power(Power::Frost); r.in.wish = {1, .1f, 0}; r.down = r.cast = true; r.step(120); r.shot(); r.side(2.2f, 4.5f, 1.8f); };
	S["faden"] = [](Run& r) { r.start(r.ground(84, 13), .1f, 12.5f); r.step(20); r.power(Power::Thread); r.face({96, 12, 42}); r.step(4); r.face({96, 12, 42}); r.down = r.cast = true; r.step(28); r.shot(); r.side(1.5f, 7.f, 1.f, 60); };
	S["stein"] = [](Run& r) { r.start(r.ground(-36, 19), .6f, 16.8f); r.step(20); r.power(Power::Stone); r.face(r.ground(-31.5f, 22.2f)); r.step(6); r.face(r.ground(-31.5f, 22.2f)); r.down = r.cast = true; r.step(34); r.shot(); r.cast = false; r.step(80); r.shot(); };
	S["glut"] = [](Run& r) { r.start(kGrotto + V3{-5, -1.5f, .1f}, .2f, 12); r.step(40); r.power(Power::Ember); r.down = r.cast = true; r.step(30); r.cast = false; r.step(80); r.shot(); r.side(2.7f, 3.4f, 1.3f); };
	S["echo"] = [](Run& r) { r.start(r.ground(8, 16), .3f, 21.5f); r.step(30); r.power(Power::Echo); r.down = r.cast = true; r.step(80); r.shot(); };
	S["webstube"] = [](Run& r) { r.g.f.set("schuetz", 1); r.g.f.set("schuetz.gedreht", 1); for (float& l : r.g.water.lvl) l = 1; r.g.water.omega = .9f; r.start(kMill + V3{-1.6f, 1.4f, kMillF2 + .02f}, -.55f, 10.f); r.g.players[0].m.yaw = -.55f; r.step(200); r.shot(); r.step(23); const V3 a = kMill + V3{3.6f, 2.6f, kMillF2 + 1.7f}, b = kMill + V3{.6f, -.6f, kMillF2 + .9f}; r.shot(&a, &b, 66); };
	S["rad"] = [](Run& r) { r.g.f.set("schuetz", 1); for (float& l : r.g.water.lvl) l = 1; r.g.water.omega = .9f; r.start(r.ground(25, 11), .7f, 9.4f); r.step(150); const V3 a{21.5f, 10.5f, 25.f}, b = kWheel; r.shot(&a, &b, 62); };
	S["platz"] = [](Run& r) { for (const char* k : {"a.bank", "a.laternen"}) r.g.f.set(k, 1); r.g.rebuild(); r.start(r.ground(-2.5f, 13), 1.2f, 18.9f); r.step(5); for (Npc& n : r.g.npcs) if (n.style < 4) { n.seated = n.hasSeat = n.arrived = true; } r.g.hoursPerSec = 1.f / 60; r.step(1500); r.shot(); };
	S["regen"] = [](Run& r) { r.start(r.ground(1, 14), .9f, 13.f); r.g.weather = Weather::Rain; r.g.weatherT = 500; r.g.rain = 1; r.g.wet = 1; r.g.cloud = 1; r.in.wish = yawDir(.9f); r.step(110); r.shot(); };
	S["nacht"] = [](Run& r) { r.start(r.ground(-9, 13), .7f, 22.6f); r.step(200); r.shot(); };
	S["grotte"] = [](Run& r) { r.start(kGrotto + V3{-13, -1, .1f}, .1f, 12.f); r.in.wish = {1, 0, 0}; r.step(60); r.shot(); };
	S["glocke"] = [](Run& r) { r.g.f.set("glocke.1", 1); r.g.f.set("zugband.repariert", 1); r.start(kTower + V3{-2.6f, -2.4f, 12.1f}, 2.6f, 18.6f); r.step(30); r.g.bellT = 0; r.g.bellSwing = 1; r.g.events.clear(); GameEvent e{EvKind::Effect, -1, kTower + V3{0, 0, 14}, "glocke", {}, 0, {}}; r.s.fx.effect(r.g, e); r.step(40); r.shot(); const V3 a = kTower + V3{-15, -13, 16}, b = kTower + V3{0, 0, 10}; r.shot(&a, &b, 60); };
	S["klettern"] = [](Run& r) { r.start({91.5f, 14.f, r.g.world.terrain.height(91.5f, 14.f) + .1f}, 0, 10.f); r.in.wish = {1, 0, 0}; r.in.stick = {0, 1}; for (int i = 0; i < 260 && r.g.players[0].m.mode != Move::Climb; ++i) { if (i % 40 == 20) r.in.jump = true; r.step(); } r.step(90); r.shot(); r.side(-2.2f, 3.4f, 1.f); };
	S["schwimmen"] = [](Run& r) { r.start(kPool + V3{-5, -1, -.9f}, .1f, 11.f); r.in.wish = {.9f, .1f, 0}; r.step(80); r.shot(); r.s.cam.pitch = -.7f; r.in.dive = true; r.step(50); r.s.cam.pitch = -.16f; r.step(34); r.shot(); r.side(1.4f, 3.2f, .4f); };
	S["bau"] = [](Run& r) { r.start(r.ground(kPlot.x - 9, kPlot.y - 9), .75f, 15.f); r.g.f.set("segeltuch", 9); r.g.f.set("bretter", 40); r.g.f.set("seil", 9); BuildProblem w; V3 p = kPlot; std::vector<BuildProblem> pr; for (int i = 0; i < 60; ++i) { p = r.g.snapAnnex(0, kPlot + V3{float(i % 8) - 4.f, float(i / 8) - 4.f, 0}, .4f); pr.clear(); r.g.checkAnnex(0, p, .4f, pr); if (pr.empty()) break; } printf("Bauen: %d %s\n", r.g.placeAnnex(0, 0, p, .4f, &w), w.text.c_str()); r.step(60 * 20); r.shot(); };
	S["gondel"] = [](Run& r) { r.g.f.set("a.gondel", 1); r.g.f.set("a.windrad", 1); r.g.rebuild(); r.start(r.ground(3, 15), .5f, 16.f); r.g.gondolaWait = 1; r.step(420); const V3 b = r.g.gondolaPose().p + V3{0, 0, .8f}, a = b + V3{-6.f, 2.5f, 1.2f}; r.shot(&a, &b, 60); };
	const std::string out = argc > 1 ? argv[1] : "out/preview"; std::set<std::string> want; for (int i = 2; i < argc; ++i) want.insert(argv[i]);
	for (auto& e : S) { if (!want.empty() && !want.count(e.first)) continue; auto r = std::make_unique<Run>(); r->name = e.first; r->out = out; r->g.init(false); r->g.addPlayer("a", "A"); r->s.init(r->g); e.second(*r); }
	return 0;
}
