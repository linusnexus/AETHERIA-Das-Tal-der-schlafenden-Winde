// Darstellung: Figur, Kamera, Einstellungen, Effekte und Klangsteuerung im echten Spielablauf.
#include "Aether/Layout.h"
#include "Aether/Synth.h"
#include "test.h"
#include <chrono>
#include <cmath>
#include <map>
#include <memory>
#include <set>
using namespace aether; using namespace aether::layout;
#if defined(__SANITIZE_ADDRESS__)
static constexpr double kSlow = 6; // Pruef-Build mit Speicherwaechter: Zeitgrenzen gelten nur im normalen Build
#else
static constexpr double kSlow = 1;
#endif
namespace {
bool ok3(V3 v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }
float segLen(V3 a, V3 b) { return len(a - b); }
struct Stage { // Buehne: Spiel, Darstellung und Messwerte je Bild
	std::unique_ptr<Game> g = std::make_unique<Game>(); Show s; Options o; MoveInput in; CamInput ci; bool down = false, cast = false; const float dt = 1.f / 60.f; int frames = 0; double ms = 0, worst = 0;
	float limb = 0, handV = 0, footV = 0, headV = 0, hipV = 0, reach = 0, camBlock = 0, camV = 0, camNear = 9; int blocked = 0; std::string where, camWhere, handAt, headAt; std::set<std::string> cues; size_t maxP = 0, maxS = 0, maxTri = 0; bool nan = false; V3 rel[6], camP; bool have = false; float L0[4] = {}; std::string label;
	explicit Stage(V3 p, float yaw = 0, float hour = 10) { *g = protoGame(); g->addPlayer("a", "A"); s.init(*g); g->hoursPerSec = 0; g->hour = hour; to(p, yaw); }
	Mover& m() { return g->players[0].m; }
	void to(V3 p, float yaw) { m().teleport(p + V3{0, 0, .05f}, yaw); for (int i = 0; i < 10; ++i) m().tick(dt, {}, g->env()); m().events.clear(); s.cam.reset(m()); s.cam.yaw = yaw; s.pl.clear(); have = false; in = {}; }
	void face(V3 t) { const V3 d = t - s.cam.out.p; s.cam.yaw = yawOf(d); s.cam.pitch = clampf(std::atan2(d.z, len(flat(d))), -1.2f, 1.1f); }
	void run(float sec, const char* l, bool look = true) { label = l; for (float t = 0; t < sec; t += dt) { step(look); } }
	void step(bool look) {
		Player& P = g->players[0]; P.aim = s.cam.aimDir(); P.eye = s.cam.out.p; MoveInput q = in; q.look = P.aim; P.in = q; P.m.events.clear(); g->events.clear(); if (cast || down || P.cast.st != Cast::Idle || P.cast.swinging) g->castInput(0, down, cast, dt); down = false; g->tick(dt); in.jump = in.glide = in.drop = false;
		const auto a = std::chrono::steady_clock::now(); s.tick(*g, 0, dt, ci, o); Geo e; s.fx.build(*g, s.pl, s.cam.out, e); const double t = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count(); ms += t; ++frames; ci.yaw = ci.pitch = ci.zoom = 0;
		size_t tri = 0; for (const Mesh& M : e.m) { tri += M.i.size() / 3; for (const Vertex& v : M.v) nan |= !ok3(v.p) || !std::isfinite(v.u) || !std::isfinite(v.v) || !std::isfinite(v.c.a); } maxTri = std::max(maxTri, tri); maxP = std::max(maxP, s.fx.ps.size()); maxS = std::max(maxS, s.fx.st.size()); for (const Cue& c : s.cues) { cues.insert(c.id); nan |= !ok3(c.p) || !std::isfinite(c.vol) || !std::isfinite(c.pitch); }
		const Figure& f = s.pl[0]; const Joints& j = f.j; const V3 pts[6] = {j.wrist[0], j.wrist[1], j.ankle[0], j.ankle[1], j.head.p, j.hip.p}; for (V3 p : pts) nan |= !ok3(p);
		const float L[4] = {segLen(j.shoulder[0], j.elbow[0]) + segLen(j.elbow[0], j.wrist[0]), segLen(j.shoulder[1], j.elbow[1]) + segLen(j.elbow[1], j.wrist[1]), segLen(j.hipJ[0], j.knee[0]) + segLen(j.knee[0], j.ankle[0]), segLen(j.hipJ[1], j.knee[1]) + segLen(j.knee[1], j.ankle[1])}; if (L0[0] == 0) for (int i = 0; i < 4; ++i) L0[i] = L[i]; for (int i = 0; i < 4; ++i) limb = std::max(limb, std::fabs(L[i] / L0[i] - 1));
		const Quat iq = qYaw(-m().yaw); V3 r[6]; for (int i = 0; i < 6; ++i) { r[i] = rot(iq, pts[i] - m().p); reach = std::max(reach, len(pts[i] - (m().p + V3{0, 0, .9f}))); } if (have) { auto up = [&](float& v, int i, std::string& at) { const float x = len(r[i] - rel[i]) / dt; if (x > v) { v = x; at = label; } }; up(handV, 0, handAt); up(handV, 1, handAt); up(footV, 2, where); up(footV, 3, where); up(headV, 4, headAt); up(hipV, 5, headAt); } for (int i = 0; i < 6; ++i) rel[i] = r[i];
		const CamState& c = s.cam.out; nan |= !ok3(c.p) || !std::isfinite(c.fov) || !std::isfinite(c.q.w); if (have && len(m().v) < 60) { const float v = len(c.p - camP) / dt; if (v > camV) camV = v; } camP = c.p; have = true;
		if (look) { const V3 a0 = m().p + V3{0, 0, m().mode == Move::Swim ? 1.25f : 1.35f}; const V3 d = c.p - a0; const float n = len(d); if (n > .05f) { const RayHit h = g->world.col.ray(a0, d * (1 / n), n, true); if (h.hit && h.t < n - .02f) { ++blocked; camWhere = label; camBlock = std::max(camBlock, n - h.t); } } for (V3 e6 : {V3{0, 0, -1}, V3{1, 0, 0}, V3{-1, 0, 0}, V3{0, 1, 0}, V3{0, -1, 0}}) { const RayHit h = g->world.col.ray(c.p, e6, .4f, true); if (h.hit) camNear = std::min(camNear, h.t); } }
	}
};
}

TEST(fig_moves, "Figur: Laufen, Springen, Gleiten, Klettern, Schwimmen ohne Spruenge, Gliedmassen bleiben gleich lang") {
	Stage t(V3{-37, 24, 20.8f}, 0); t.run(.6f, "stehen"); t.in.wish = {1, 0, 0}; t.run(1.2f, "laufen"); t.in.sprint = true; t.run(1.2f, "rennen"); t.in.wish = {-1, 0, 0}; t.run(.8f, "kehrtwende"); t.in.jump = t.in.jumpHeld = true; t.run(.28f, "sprung"); t.in.jump = true; t.run(1.4f, "windtritt"); t.in = {}; t.run(.6f, "ausruhen"); t.in.walk = true; t.in.wish = {0, 1, 0}; t.run(1.5f, "gehen");
	t.to(kMill + V3{-.9f, -5.f, kMillF2}, -kPi / 2); t.in.wish = {0, -1, 0}; t.in.jump = true; t.run(.45f, "balkonsprung"); t.in.glide = true; t.in.stick = {0, 1}; t.run(1.6f, "gleiten"); t.in.stick = {1, .5f}; t.run(3.f, "gleiten im bogen"); t.in = {}; t.run(1.f, "nach dem gleiten");
	t.to(kPool + V3{-3, 1, -1.f}, 0); t.in.wish = {.7f, .3f, 0}; t.run(1.5f, "schwimmen"); t.in.dive = true; t.s.cam.pitch = -.7f; t.run(1.2f, "tauchen"); t.in = {}; t.run(1.5f, "auftauchen");
	t.to(kTower + V3{0, 5.6f, .1f}, -kPi / 2); t.in.wish = {0, -1, 0}; t.in.stick = {0, 1}; t.run(3.f, "klettern"); t.in.jump = true; t.run(.8f, "klettersprung"); t.in.drop = true; t.in.wish = {}; t.run(1.5f, "loslassen");
	CHECK(!t.nan, "NaN in Figur, Kamera oder Effekten"); CHECK(t.limb < .02f, "Gliedmassen strecken sich um %.1f %%", t.limb * 100); CHECK(t.reach < 1.9f, "Gelenk %.2f m vom Koerper", t.reach);
	CHECK(t.handV < 26, "Hand springt mit %.1f m/s (%s)", t.handV, t.handAt.c_str()); CHECK(t.footV < 26, "Fuss springt mit %.1f m/s (%s)", t.footV, t.where.c_str()); CHECK(t.headV < 9 && t.hipV < 9, "Kopf %.1f, Huefte %.1f m/s (%s)", t.headV, t.hipV, t.headAt.c_str());
	for (const std::string& c : t.cues) CHECK(soundVariants(c) > 0, "Klang %s fehlt", c.c_str()); printf("  Hand %.1f, Fuss %.1f, Kopf %.1f m/s; %zu Klaenge; Darstellung %.2f ms je Bild\n", t.handV, t.footV, t.headV, t.cues.size(), t.ms / t.frames);
}
TEST(fig_feet, "Figur: Fuesse gleiten im Stand und beim Gehen nicht") {
	Stage t(V3{-37, 24, 20.8f}, .3f); for (int mode = 0; mode < 3; ++mode) { t.in.walk = mode == 0; t.in.sprint = mode == 2; t.in.wish = yawDir(.3f + .4f * float(mode)); t.run(.9f, "anlauf"); float slide = 0, stance = 0; int air = 0; const int N = 90; for (int i = 0; i < N; ++i) { V3 a[2]; for (int k = 0; k < 2; ++k) a[k] = t.s.pl[0].j.ankle[k]; t.step(false); float best = 1e9f; for (int k = 0; k < 2; ++k) best = std::min(best, len(flat(t.s.pl[0].j.ankle[k] - a[k])) / t.dt); if (best < .6f) { ++stance; slide += best; } else ++air; } const float sp = len(t.m().v); CHECK(stance > float(N) * (mode == 2 ? .22f : .5f), "%s bei %.1f m/s: nur %.0f von %d Bildern mit stehendem Fuss", mode == 0 ? "Gehen" : mode == 1 ? "Laufen" : "Rennen", sp, stance, N); CHECK(slide / std::max(1.f, stance) < .22f, "Standfuss gleitet %.2f m/s", slide / stance); }
	t.in = {}; t.run(1.2f, "stehen"); const V3 a = t.s.pl[0].j.ankle[0], b = t.s.pl[0].j.ankle[1]; t.run(1.5f, "stehen"); CHECK(len(t.s.pl[0].j.ankle[0] - a) < .02f && len(t.s.pl[0].j.ankle[1] - b) < .02f, "Fuesse wandern im Stand");
}
TEST(fig_cloth, "Figur: Stoff und Haar bleiben auch bei Sturm, Drehung und Teleport am Koerper") {
	Stage t(V3{-37, 24, 20.8f}, 0); t.g->weather = Weather::Rain; t.g->rain = 1; t.g->wind.strength = 2.2f; float far = 0; bool nan = false; auto measure = [&] { Geo q; t.s.pl[0].build(q); for (const Mesh& M : q.m) for (const Vertex& v : M.v) { nan |= !ok3(v.p) || !ok3(v.n); far = std::max(far, len(v.p + t.s.pl[0].origin - (t.m().p + V3{0, 0, 1}))); } };
	for (int i = 0; i < 40; ++i) { t.in.wish = yawDir(float(i) * 2.1f); t.in.sprint = i % 2; if (i % 7 == 3) t.in.jump = true; if (i == 20) { t.m().teleport({-30, 30, 22.f}, 2); } t.run(.12f, "wirbel"); measure(); } CHECK(!nan, "NaN im Stoff"); CHECK(far < 2.4f, "Stoff reicht %.2f m weit", far);
	for (size_t i = 0; i < t.s.np.size(); ++i) { Geo q; t.s.np[i].build(q); float r = 0; for (const Mesh& M : q.m) for (const Vertex& v : M.v) r = std::max(r, len(v.p + t.s.np[i].origin - (t.g->npcs[i].m.p + V3{0, 0, .8f}))); CHECK(r < 2.2f, "Bewohner %zu: Geometrie %.2f m entfernt", i, r); }
}
TEST(cam_walls, "Kamera: bleibt in Haeusern, Grotte und Turm vor der Wand und springt nicht") {
	const struct { const char* n; V3 p; } at[] = {{"Webstube", kMill + V3{.5f, -.6f, kMillF2}}, {"Wohnstock", kMill + V3{0, 0, kMillF1}}, {"Dachboden", kMill + V3{0, 0, kMillF3}}, {"Lager", kStore + V3{0, 0, .1f}}, {"Zimmerei", kCarp + V3{0, 0, .1f}}, {"Wohnhaus", kHome + V3{0, 0, .1f}}, {"Grotte", kGrotto + V3{-5, -2.5f, 0}}, {"Turm", kTower + V3{.6f, .6f, 4.f}}};
	Stage t(at[0].p); Rng r(9); for (const auto& a : at) { t.to(a.p, r.range(-3, 3)); t.blocked = 0; t.camBlock = 0; t.camNear = 9; const int f0 = t.frames; for (int i = 0; i < 9; ++i) { const float w = r.range(-kPi, kPi); t.in.wish = yawDir(w) * .8f; for (int k = 0; k < 24; ++k) { t.ci.yaw = r.range(-.02f, .09f); t.ci.pitch = r.range(-.03f, .03f); t.label = a.n; t.step(true); } } const int n = t.frames - f0; CHECK(t.blocked <= n / 40, "%s: Wand vor der Kamera in %d von %d Bildern (%.2f m)", a.n, t.blocked, n, t.camBlock); CHECK(t.camNear > .05f, "%s: Kamera nur %.3f m von der Wand", a.n, t.camNear); }
	CHECK(!t.nan, "NaN"); 
}
TEST(cam_intro, "Kamera: Vorspann endet vor fuenf Sekunden weich hinter der Figur") {
	Stage t(kMill + V3{-.9f, -5.1f, kMillF2}, -.12f, 8.6f); t.g->intro = true; t.g->introT = 0; t.s.cam.reset(t.m()); float fastest = 0; V3 q = {}; int n = 0; float inside = 9; while (t.g->intro && t.g->introT < 5.f) { t.step(false); const V3 c = t.s.cam.out.p; if (n++) fastest = std::max(fastest, len(c - q) / t.dt); q = c; for (V3 d : {V3{0, 0, -1}, V3{1, 0, 0}, V3{-1, 0, 0}, V3{0, 1, 0}, V3{0, -1, 0}}) { const RayHit h = t.g->world.col.ray(c, d, .5f, true); if (h.hit) inside = std::min(inside, h.t); } if (t.g->introT > 4.6f) { CHECK(!t.g->introLocks(), "Steuerung noch gesperrt bei %.2f s", t.g->introT); } else if (t.g->introT < 3.f) CHECK(t.g->introLocks(), "Steuerung zu frueh bei %.2f s", t.g->introT); }
	CHECK(dist(t.s.cam.out.p, t.m().p) < 4.5f && !t.s.cam.hideLocal, "Kamera %.1f m entfernt", dist(t.s.cam.out.p, t.m().p)); CHECK(fastest < 14, "Kamera rast mit %.1f m/s", fastest); CHECK(inside > .06f, "Kamera steckt im Bauwerk (%.3f m)", inside); const V3 d = t.g->introSkip() ? V3{} : V3{1, 0, 0}; CHECK(len(d) > .5f, "Ueberspringen nach dem Ende noch moeglich");
	t.g->intro = true; t.g->introT = 1; CHECK(t.g->introSkip() && !t.g->introLocks(), "Ueberspringen geht nicht");
}
TEST(opt_keys, "Einstellungen: Belegung tauscht Doppelte, Speichern und Laden ist verlustfrei, Unsinn schadet nicht") {
	Options o; CHECK(o.keys.size() == size_t(Do::Count), "Belegung unvollstaendig"); std::map<std::string, int> seen; for (const Binding& b : o.keys) { CHECK(!b.a.empty(), "%s ohne Taste", b.name); CHECK(!Options::keyLabel(b.a).empty(), "%s ohne Anzeigename", b.a.c_str()); if (++seen[b.a] > 1) CHECK(false, "Taste %s doppelt", b.a.c_str()); if (!b.b.empty() && ++seen[b.b] > 1) CHECK(false, "Zweittaste %s doppelt", b.b.c_str()); }
	const std::string was = o.bind(Do::Glide).a, jump = o.bind(Do::Jump).a; o.rebind(Do::Glide, 0, jump); CHECK(o.bind(Do::Glide).a == jump && o.bind(Do::Jump).a == was, "Tausch: Gleiten %s, Sprung %s", o.bind(Do::Glide).a.c_str(), o.bind(Do::Jump).a.c_str());
	o.shake = .2f; o.reduced = true; o.fov = 91; Options p; CHECK(p.load(o.save()), "Laden scheitert"); CHECK(p.save() == o.save() && p.reduced && std::fabs(p.shake - .2f) < 1e-3f, "Verlust beim Laden"); Options q; q.load("fov=99999\nshake=abc\n\x01\x02 muell\nJump=\n==\n"); CHECK(q.fov <= 120 && std::isfinite(q.shake) && !q.bind(Do::Jump).a.empty(), "Unsinn uebernommen: fov %.0f", q.fov); q.resetKeys(); CHECK(q.bind(Do::Glide).a == was, "Zuruecksetzen");
}
TEST(fx_limits, "Effekte: alle acht Kraefte im Regen bleiben begrenzt, ohne NaN und in der Zeit") {
	Stage t(V3{-34, 20, 20.8f}, .6f, 19); t.g->weather = Weather::Rain; t.g->rain = 1; for (int p = 0; p < 8; ++p) t.g->f.set(std::string("p.a.kraft.") + powerDef(Power(p)).key, 1); t.run(.5f, "regen");
	for (int p = 0; p < 8; ++p) { t.g->players[0].cast.sel = Power(p); t.g->players[0].m.stamina = 1; t.face(V3{-29, 24, 21.2f}); t.down = t.cast = true; t.run(1.f, powerDef(Power(p)).key, false); t.cast = false; t.run(.8f, powerDef(Power(p)).key, false); }
	CHECK(!t.nan, "NaN"); CHECK(t.maxP < 3200 && t.maxS < 420, "%zu Teilchen, %zu Striche", t.maxP, t.maxS); CHECK(t.maxTri < 60000, "%zu Dreiecke", t.maxTri); CHECK(t.ms / t.frames < 9 * kSlow, "Darstellung braucht %.1f ms je Bild", t.ms / t.frames); int kraft = 0; for (const std::string& c : t.cues) { CHECK(soundVariants(c) > 0, "Klang %s fehlt", c.c_str()); kraft += c.rfind("kraft.", 0) == 0; } CHECK(kraft >= 8, "nur %d Kraftklaenge", kraft); printf("  %zu Teilchen, %zu Striche, %zu Dreiecke, %.2f ms je Bild\n", t.maxP, t.maxS, t.maxTri, t.ms / t.frames);
	t.run(9, "ausklingen", false); CHECK(t.s.fx.st.size() < 160, "%zu Striche bleiben zurueck", t.s.fx.st.size());
}
TEST(snd_doors, "Klangsteuerung: geschlossene Tuer daempft, offene laesst Bach und Wind herein, Webstuhl folgt dem Rad") {
	Stage t(kMill + V3{1.5f, 0, kMillF2}); auto vol = [&](const char* id) { for (const LoopVoice& l : t.s.loops) if (std::string(l.id) == id) return l.vol; return -1.f; }; auto doors = [&](float v) { for (size_t i = 0; i < t.g->doorOpen.size(); ++i) { t.g->doorOpen[i] = v; t.g->doorWant[i] = v > .5f; } }; doors(0); t.run(1.6f, "zu", false); const float shut = t.s.muffle, wz = vol("wasserfall"), loom0 = vol("webstuhl"); doors(1); t.run(1.6f, "offen", false); const float open = t.s.muffle, wo = vol("wasserfall");
	CHECK(shut > .7f && open < shut * .8f, "Daempfung zu %.2f, offen %.2f", shut, open); CHECK(wo > wz * 1.05f, "Wasserfall offen %.2f, zu %.2f", wo, wz); CHECK(loom0 < .02f, "Webstuhl klingt ohne Wasser"); t.g->water.omega = 1; t.run(.05f, "rad", false); CHECK(vol("webstuhl") > .3f, "Webstuhl stumm bei drehendem Rad (%.2f)", vol("webstuhl")); for (const LoopVoice& l : t.s.loops) CHECK(l.vol >= 0 && l.vol <= 1 && std::isfinite(l.pitch) && soundVariants(l.id) > 0, "%s Lautstaerke %.2f", l.id, l.vol);
}
