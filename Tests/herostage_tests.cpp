// Neue Menschen auf der Buehne: Haende am Griff, Sohlen am Boden, Rueckfall auf die alte Figur, Bau in kleinen Schritten, Kosten je Bild
#include "Aether/Folk.h"
#include "Aether/HeroStage.h"
#include "Aether/Layout.h"
#include "Aether/Show.h"
#include "spiel.h"
#include "test.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <memory>
using namespace aether; using namespace aether::layout;
namespace {
bool ready() {
	if (!bodyReady()) { std::vector<uint8_t> b; const std::string p = std::string(kRootDir) + "/Source/AetheriaCore/Data/koerper.bin"; if (FILE* f = fopen(p.c_str(), "rb")) { fseek(f, 0, SEEK_END); b.resize(size_t(std::max(0l, ftell(f)))); fseek(f, 0, SEEK_SET); if (fread(b.data(), 1, b.size(), f) != b.size()) b.clear(); fclose(f); } loadBody(b.data(), b.size()); }
	return bodyReady();
}
struct Bare { Bare() { heroBare(true); } ~Bare() { heroBare(false); } };
struct Bench {
	std::unique_ptr<Game> g = std::make_unique<Game>(); std::unique_ptr<Show> s = std::make_unique<Show>(); Options o; CamInput ci; MoveInput in; const float dt = 1 / 60.f; double ms = 0;
	explicit Bench(V3 p, float yaw = 0) { *g = protoGame(); g->addPlayer("a", "A"); g->hoursPerSec = 0; g->hour = 10; g->peaceful = true; s->init(*g); s->staged = true; to(p, yaw); }
	V3 ground(float x, float y) const { return {x, y, g->world.terrain.height(x, y) + .02f}; }
	void to(V3 p, float yaw) { Mover& m = g->players[0].m; m.teleport(p, yaw); for (int i = 0; i < 8; ++i) m.tick(dt, {}, g->env()); m.events.clear(); s->cam.reset(m); s->cam.yaw = yaw; }
	void step(int n = 1) { for (int i = 0; i < n; ++i) { Player& P = g->players[0]; P.aim = s->cam.aimDir(); P.eye = s->cam.out.p; MoveInput q = in; q.look = P.aim; P.in = q; P.m.events.clear(); g->events.clear(); g->tick(dt); in.jump = in.glide = in.drop = false; const double a = cpuSeconds(); s->tick(*g, 0, dt, ci, o); ms += (cpuSeconds() - a) * 1e3; } }
	void wield(Arm a) { g->f.set("p.a.klinge", 1); g->mod.rpg.grant(*g, 0, 30); Pack& p = g->mod.tasche.grant(*g, 0); Gear q; q.def = std::string("arm.") + armKey(a); q.level = 30; q.rar = Rarity::Fine; p.on[0] = g->mod.tasche.put(*g, 0, q); p.hand = 0; g->players[0].fight.idle = 0; step(40); }
	void look(int hero) { HeroStart st; heroKeep(g->f, "a", heroDefs()[size_t(hero)].look, st); }
	size_t bodies(uint32_t lo = 0x48000000u) const { size_t n = 0; for (const auto& b : s->stg.bodies) n += b.key >= lo && b.key < 0x48800000u; return n; }
};
struct Worst { float right = 0, left = 0, arm = 0, sole = 0; std::string at; bool nan = false; };
// die zweite Hand darf naeher an den Schaft als frueher, nie weiter weg
void measure(const Figure& f, const BodyFit& fit, Worst& w, const std::string& name) {
	std::vector<Xf> P; Face face; HeroStretch st; heroPose(f, fit, P, face, &st); if (P.size() != size_t(kRigBones)) { w.nan = true; return; } for (int i = 0; i < kBodyBones; ++i) w.nan |= !std::isfinite(P[size_t(i)].p.x + P[size_t(i)].p.y + P[size_t(i)].p.z + P[size_t(i)].q.w + P[size_t(i)].q.x);
	const V3 r = P[size_t(BodyBone::HandR)].at(heroPalm(fit, 1)), l = P[size_t(BodyBone::HandL)].at(heroPalm(fit, 0)); auto up = [&](float& a, float v) { if (v > a) { a = v; w.at = name; } };
	if (f.firm[1] > .99f) up(w.right, dist(r, f.grip[1])); if (f.firm[0] > .99f) { float d = dist(l, f.grip[0]); if (f.bladeOn && f.bladeK > .99f) { const V3 q = f.blade.toLocal(l), g0 = f.blade.toLocal(f.grip[0]); d = std::min(d, std::max(0.f, std::hypot(q.y, q.z) - std::hypot(g0.y, g0.z))); } up(w.left, d); } up(w.arm, std::max(st.arm[0], st.arm[1]) - 1);
	if (f.grounded()) for (int i = 0; i < 2; ++i) { const BodyBone b = onSide(BodyBone::FootL, i); const float old = f.j.ankle[i].z, neu = P[size_t(b)].p.z; up(w.sole, std::fabs((neu - fit.bone(b).p.z) - (old - .07f * f.look.h))); }
}
}

TEST(buehne_griff, "Heldenbühne: jede Waffe liegt in jedem Zug genau in den neuen Händen") {
	CHECK(ready()); if (!ready()) return; const Bare bare; const int A0 = std::getenv("ART") ? atoi(std::getenv("ART")) : -1;
	for (int a = 0; a < int(Arm::Count); ++a) { if (A0 >= 0 && a != A0) continue;
		Bench t({0, 0, 0}); t.look(a % kHeroes); t.to(t.ground(46, -13), .1f); t.wield(Arm(a)); HeroLook l = heroDefs()[size_t(a) % 6].look; clampHero(l); const auto fit = bodyFit(l.body); Worst w; const std::string n = armKey(Arm(a));
		CHECK(t.s->pl[0].onStage, "%s: die neue Figur steht nicht auf der Buehne", n.c_str()); CHECK(std::fabs(t.s->pl[0].look.h - heroScale(*fit)) < .003f);
		for (Blow b : {Blow::L1, Blow::L2, Blow::L3, Blow::Heavy, Blow::Charged, Blow::Sprint}) { Player& P = t.g->players[0]; P.fight.glow = 1; P.fight.cur = Strike::None; P.m.stamina = 1; t.g->beginStrike(0, blowOf(Arm(a), b), yawDir(P.m.yaw), true); for (int i = 0; i < 50; ++i) { P.fight.idle = 0; t.step(); measure(t.s->pl[0], *fit, w, n + " Zug " + std::to_string(int(b)) + " Bild " + std::to_string(i)); } }
		printf("    %-8s rechts %.1f mm, links %.1f mm, Arm gestreckt %.1f %%, Sohle %.1f mm\n", n.c_str(), double(w.right * 1000), double(w.left * 1000), double(w.arm * 100), double(w.sole * 1000));
		CHECK(!w.nan && w.right < .002f && w.left < .006f && w.arm < .10f, "%s: %.4f %.4f %.3f bei %s", n.c_str(), double(w.right), double(w.left), double(w.arm), w.at.c_str()); }
}
TEST(buehne_wege, "Heldenbühne: Laufen, Klettern, Gleiten und Schwimmen im neuen Körper, der Gleiter bleibt in den Händen") {
	CHECK(ready()); if (!ready()) return; const Bare bare;
	for (int h : {0, 1, 2}) {
		Bench t({0, 0, 0}); t.look(h); HeroLook l = heroDefs()[size_t(h)].look; clampHero(l); const auto fit = bodyFit(l.body); Worst w; auto run = [&](int n, const char* name) { for (int i = 0; i < n; ++i) { t.step(); measure(t.s->pl[0], *fit, w, name); } };
		t.to(t.ground(46, -13), .1f); run(30, "stehen"); t.in.wish = {1, 0, 0}; run(60, "laufen"); t.in.sprint = true; run(60, "rennen"); t.in.jump = t.in.jumpHeld = true; run(50, "springen"); t.in = {}; run(40, "ausruhen"); CHECK(w.sole < .13f, "%d: Sohle %.3f bei %s", h, double(w.sole), w.at.c_str());
		t.to(kLedge + V3{-6, -6, 26}, 3.f); t.g->players[0].m.v = {-9, 1, 0}; t.in.wish = {-1, .1f, 0}; t.in.stick = {0, 1}; t.in.glide = true; run(120, "gleiten"); CHECK(t.g->players[0].m.mode == Move::Glide); Geo e; t.s->pl[0].build(e); size_t tri = 0; for (const Mesh& m : e.m) tri += m.i.size() / 3; CHECK(tri > 100, "der Gleiter fehlt");
		CHECK(!w.nan && w.right < .002f && w.left < .006f && w.arm < .10f, "%d: %.4f %.4f %.3f bei %s", h, double(w.right), double(w.left), double(w.arm), w.at.c_str()); printf("    Held %d: Hand %.1f mm, Arm %.1f %%, Sohle %.1f mm\n", h + 1, double(std::max(w.right, w.left) * 1000), double(w.arm * 100), double(w.sole * 1000));
	}
}
TEST(buehne_rueckfall, "Heldenbühne: ohne Kleider oder ausserhalb des Browsers zeichnet sich die alte Figur wie immer") {
	CHECK(ready()); if (!ready()) return; auto tris = [](const Figure& f) { Geo e; f.build(e); size_t n = 0; for (const Mesh& m : e.m) n += m.i.size() / 3; return n; };
	Bench t({0, 0, 0}); t.look(1); t.to(t.ground(46, -13), .1f); if (!wearDefs().empty()) t.s->staged = false; t.step(20); CHECK(heroReady() == !wearDefs().empty() && !t.s->pl[0].onStage && t.bodies() == 0 && tris(t.s->pl[0]) > 3000); t.s->staged = true; const float h = t.s->pl[0].look.h;
	{ const Bare bare; t.step(6); CHECK(heroReady() && t.s->pl[0].onStage && t.bodies() >= 2, "%zu", t.bodies()); CHECK(tris(t.s->pl[0]) < 1500, "nur der gerollte Gleiter bleibt: %zu", tris(t.s->pl[0])); t.s->staged = false; t.step(3); CHECK(!t.s->pl[0].onStage && tris(t.s->pl[0]) > 3000, "Unreal bekommt die alte Figur"); CHECK(wearDefs().size() || std::fabs(t.s->pl[0].look.h - h) < 1e-4f, "%.3f %.3f", double(t.s->pl[0].look.h), double(h)); t.s->staged = true; t.step(4); CHECK(t.s->pl[0].onStage); }
	if (!wearDefs().empty()) t.s->staged = false; t.step(3); CHECK(!t.s->pl[0].onStage && t.bodies() == 0 && std::fabs(t.s->pl[0].look.h - h) < 1e-4f, "faellt nicht zurueck");
}
TEST(buehne_wechsel, "Heldenbühne: neues Aussehen baut neu, bis dahin bleibt das alte sichtbar") {
	CHECK(ready()); if (!ready()) return; const Bare bare; HeroBody b; HeroLook l = heroDefs()[0].look; clampHero(l); CHECK(!b.build() && !b.ready); b.set(l, {}, 5); int n = 0; while (b.build()) ++n; CHECK(b.ready && b.made == 5 && n >= 3 && n <= 6, "%d", n); const auto was = b.skin; b.set(l, {}, 5); CHECK(!b.build(), "dasselbe wird nicht zweimal gebaut");
	HeroLook m = heroDefs()[1].look; clampHero(m); b.set(m, {}, 6); b.build(); CHECK(b.ready && b.skin == was && b.made == 5); b.set(l, {}, 7); b.now(); CHECK(b.made == 7 && b.look.key() == l.key());
}
TEST(buehne_schritte, "Heldenbühne: Körper, Kleid und Haar entstehen in kleinen Schritten, angezogen bleibt jeder Held unter der Grenze") {
	CHECK(ready()); if (!ready()) return; double worst = 0; std::string who; for (const HeroDef& d : heroDefs()) { HeroLook l = d.look; clampHero(l); HeroBody b; b.set(l, l.dressed(), 9); int n = 0; double sum = 0, top = 0; int at = 0; for (;;) { const double t = cpuSeconds(); const bool more = b.build(); const double q = (cpuSeconds() - t) * 1e3; sum += q; if (q > top) { top = q; at = n; } if (!more) break; ++n; }
		CHECK(b.ready && b.cloth && b.hair, "%s", d.id); if (!b.cloth || !b.hair) continue; printf("    %-7s %d Schritte, %.0f ms, laengster %.0f ms (Nr. %d); Dreiecke nah %zu + Haar %zu, mittel %zu + %zu, fern %zu + %zu\n", d.name, n, sum, top, at, b.skin->triangles(0) + b.cloth->triangles(0), b.hair->triangles(0), b.skin->triangles(1) + b.cloth->triangles(1), b.hair->triangles(1), b.skin->triangles(2) + b.cloth->triangles(2), b.hair->triangles(2)); CHECK(b.skin->triangles(0) + b.cloth->triangles(0) <= 28500, "%s %zu", d.id, b.skin->triangles(0) + b.cloth->triangles(0)); if (top > worst) { worst = top; who = d.name; } }
	CHECK(worst < 200, "%s %.0f ms", who.c_str(), worst);
}
TEST(buehne_ruhe, "Heldenbühne: jeder Held steht auf seine Art, die Sohlen am Boden, kein Glied gestreckt, keine zwei gleich") {
	CHECK(ready()); if (!ready()) return; std::vector<std::vector<V3>> all; const Xf at{{3, -2, .5f}, qYaw(.7f)};
	for (size_t i = 0; i < heroDefs().size(); ++i) for (const bool plain : {false, true}) {
		HeroLook l = heroDefs()[i].look; clampHero(l); HeroBody b; b.set(l, l.dressed(), 3); b.now(); const BodyFit& f = *b.fit; HeroCalm c; c.who = int(i); c.plain = plain; Face face; const std::vector<Xf> still = bodyStance(f, Stance::Stand, face, at); std::vector<Xf> p = bodyStance(f, c.base(), face, at); p.resize(size_t(kBodyBones)); c.apply(f, b.skin.get(), b.cloth.get(), at, 1.3f, p, face); std::vector<V3> me;
		for (int s = 0; s < 2; ++s) { const auto B = [&](BodyBone k) { return size_t(onSide(k, s)); }; CHECK(std::fabs(p[B(BodyBone::FootL)].p.z - still[B(BodyBone::FootL)].p.z) < .004f, "%s Fuss %.3f", heroDefs()[i].id, double(p[B(BodyBone::FootL)].p.z - still[B(BodyBone::FootL)].p.z));
			for (const auto& g : {std::pair{BodyBone::ThighL, BodyBone::CalfL}, {BodyBone::CalfL, BodyBone::FootL}, {BodyBone::UpperArmL, BodyBone::LowerArmL}, {BodyBone::LowerArmL, BodyBone::HandL}}) { const float want = dist(f.bone(onSide(g.first, s)).p, f.bone(onSide(g.second, s)).p), is = dist(p[B(g.first)].p, p[B(g.second)].p); CHECK(std::isfinite(is) && std::fabs(is / want - 1) < .02f, "%s %d Glied %d: %.3f statt %.3f", heroDefs()[i].id, int(plain), int(g.first), double(is), double(want)); } me.push_back(at.toLocal(p[B(BodyBone::HandL)].p)); me.push_back(at.toLocal(p[B(BodyBone::FootL)].p)); }
		const V3 k = at.toLocal(p[size_t(BodyBone::Head)].p); CHECK(std::fabs(k.y) < .03f && std::fabs(k.x) < .20f, "%s Kopf %.3f %.3f", heroDefs()[i].id, double(k.x), double(k.y)); if (!plain) all.push_back(me); }
	for (size_t a = 0; a < all.size(); ++a) for (size_t b = 0; b < a; ++b) { float d = 0; for (size_t i = 0; i < all[a].size(); ++i) d = std::max(d, dist(all[a][i], all[b][i])); CHECK(d > .10f, "%zu und %zu stehen gleich: %.3f", a, b, double(d)); }
}
TEST(buehne_kosten, "Heldenbühne: ein Dutzend Figuren in der Nähe bleiben bezahlbar") {
	CHECK(ready()); if (!ready()) return; const Bare bare; Bench t({0, 0, 0}); t.to(t.ground(1, 6), .3f); double most = 0; int n = 0; t.step(3); for (int i = 0; i < 400; ++i) { const double was = t.ms; t.step(); most = std::max(most, t.ms - was); ++n; }
	const size_t k = t.bodies(); t.ms = 0; t.step(120); const double neu = t.ms / 120; heroBare(false); t.step(10); t.ms = 0; t.step(120); const double alt = t.ms / 120; heroBare(true); printf("    %zu Netze auf der Buehne, Darstellung %.2f ms je Bild (alte Figuren %.2f), schwerster Bauschritt %.0f ms\n", k, neu, alt, most); CHECK(k >= 4, "%zu", k); CHECK(neu < alt + 25, "%.1f %.1f", neu, alt);
}
