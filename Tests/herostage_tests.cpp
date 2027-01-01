#include "Aether/Armor.h"
#include "Aether/Items.h"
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
	explicit Bench(V3 p, float yaw = 0) { *g = protoGame(); g->addPlayer("a", "A"); g->hoursPerSec = 0; g->hour = 10; g->peaceful = true; g->f.set("wind.gleiter", 1); s->init(*g); s->staged = true; to(p, yaw); }
	V3 ground(float x, float y) const { return {x, y, g->world.terrain.height(x, y) + .02f}; }
	void to(V3 p, float yaw) { Mover& m = g->players[0].m; m.teleport(p, yaw); for (int i = 0; i < 8; ++i) m.tick(dt, {}, g->env()); m.events.clear(); s->cam.reset(m); s->cam.yaw = yaw; }
	void step(int n = 1) { for (int i = 0; i < n; ++i) { Player& P = g->players[0]; P.aim = s->cam.aimDir(); P.eye = s->cam.out.p; MoveInput q = in; q.look = P.aim; P.in = q; P.m.events.clear(); g->events.clear(); g->tick(dt); in.jump = in.glide = in.drop = false; const double a = cpuSeconds(); s->tick(*g, 0, dt, ci, o); ms += (cpuSeconds() - a) * 1e3; } }
	void wield(Arm a) { g->f.set("p.a.klinge", 1); g->mod.rpg.grant(*g, 0, 30); Pack& p = g->mod.tasche.grant(*g, 0); Gear q; q.def = std::string("arm.") + armKey(a); q.level = 30; q.rar = Rarity::Fine; p.on[0] = g->mod.tasche.put(*g, 0, q); p.hand = 0; g->players[0].fight.idle = 0; step(40); }
	void look(int hero) { HeroStart st; heroKeep(g->f, "a", heroDefs()[size_t(hero)].look, st); }
	size_t bodies(uint32_t lo = 0x48000000u) const { size_t n = 0; for (const auto& b : s->stg.bodies) n += b.key >= lo && b.key < 0x48800000u; return n; }
};
struct Worst { std::string wo; /* wo der Arm am laengsten war */ float right = 0, left = 0, arm = 0, sole = 0; std::string at; bool nan = false; };
// die zweite Hand darf naeher an den Schaft als frueher, nie weiter weg
void measure(const Figure& f, const BodyFit& fit, Worst& w, const std::string& name) {
	std::vector<Xf> P; Face face; HeroStretch st; heroPose(f, fit, P, face, &st); if (P.size() != size_t(kRigBones)) { w.nan = true; return; } for (int i = 0; i < kBodyBones; ++i) w.nan |= !std::isfinite(P[size_t(i)].p.x + P[size_t(i)].p.y + P[size_t(i)].p.z + P[size_t(i)].q.w + P[size_t(i)].q.x);
	const V3 r = P[size_t(BodyBone::HandR)].at(heroPalm(fit, 1)), l = P[size_t(BodyBone::HandL)].at(heroPalm(fit, 0)); auto up = [&](float& a, float v) { if (v > a) { a = v; w.at = name; } };
	if (f.firm[1] > .99f) up(w.right, dist(r, f.grip[1])); if (f.firm[0] > .99f) { float d = dist(l, f.grip[0]); if (f.bladeOn && f.bladeK > .99f) { const V3 q = f.blade.toLocal(l), g0 = f.blade.toLocal(f.grip[0]); d = std::min(d, std::max(0.f, std::hypot(q.y, q.z) - std::hypot(g0.y, g0.z))); } up(w.left, d); } if (const float a = std::max(st.arm[0], st.arm[1]) - 1; a > w.arm) { w.arm = a; w.wo = name; }
	if (f.grounded()) for (int i = 0; i < 2; ++i) { const BodyBone b = onSide(BodyBone::FootL, i); const float old = f.j.ankle[i].z, neu = P[size_t(b)].p.z; up(w.sole, std::fabs((neu - fit.bone(b).p.z) - (old - .07f * f.look.h))); }
}
}

TEST(buehne_griff, "Heldenbühne: jede Waffe liegt in jedem Zug genau in den neuen Händen") {
	CHECK(ready()); if (!ready()) return; const Bare bare; const int A0 = std::getenv("ART") ? atoi(std::getenv("ART")) : -1;
	for (int a = 0; a < int(Arm::Count); ++a) { if (A0 >= 0 && a != A0) continue;
		Bench t({0, 0, 0}); t.look(a % kHeroes); t.to(t.ground(46, -13), .1f); t.wield(Arm(a)); HeroLook l = heroDefs()[size_t(a) % kHeroes].look; clampHero(l); const auto fit = bodyFit(l.body); Worst w; const std::string n = armKey(Arm(a));
		CHECK(t.s->pl[0].onStage, "%s: die neue Figur steht nicht auf der Buehne", n.c_str()); CHECK(std::fabs(t.s->pl[0].look.h - heroScale(*fit)) < .003f);
		for (Blow b : {Blow::L1, Blow::L2, Blow::L3, Blow::Heavy, Blow::Charged, Blow::Sprint}) { Player& P = t.g->players[0]; P.fight.glow = 1; P.fight.cur = Strike::None; P.m.stamina = 1; t.g->beginStrike(0, blowOf(Arm(a), b), yawDir(P.m.yaw), true); for (int i = 0; i < 50; ++i) { P.fight.idle = 0; t.step(); measure(t.s->pl[0], *fit, w, n + " Zug " + std::to_string(int(b)) + " Bild " + std::to_string(i)); } }
		printf("    %-8s rechts %.1f mm, links %.1f mm, Arm gestreckt %.1f %%, Sohle %.1f mm\n", n.c_str(), double(w.right * 1000), double(w.left * 1000), double(w.arm * 100), double(w.sole * 1000));
		CHECK(!w.nan && w.right < .002f && w.left < .006f && w.arm < .10f, "%s: %.4f %.4f %.3f bei %s", n.c_str(), double(w.right), double(w.left), double(w.arm), (w.at + ", Arm " + w.wo).c_str()); }
}
static void alleWaffen(Volk v) { // kleinster und groesster Koerper eines Volkes mit jeder Waffe in jedem Zug
	CHECK(ready()); if (!ready()) return; const Bare bare; const int A0 = std::getenv("ART") ? atoi(std::getenv("ART")) : -1;
	for (int gross = 0; gross < 2; ++gross) { HeroLook l = heroDefs()[size_t(int(v) + 2)].look; l.body = volkLook(int(v), gross ? 1.f : -1.f); l.body[Shape8::Groesse] = gross ? 1.f : -1.f; l.body[Shape8::Arme] = -1; if (gross) l.body[Shape8::Schultern] = 1; clampHero(l); Bench t({0, 0, 0}); HeroStart st; heroKeep(t.g->f, "a", l, st); t.to(t.ground(46, -13), .1f); const auto fit = bodyFit(l.body);
		for (int a = 0; a < int(Arm::Count); ++a) { if (A0 >= 0 && a != A0) continue; t.wield(Arm(a)); Worst w; const std::string n = std::string(gross ? "gross " : "klein ") + armKey(Arm(a)); Player& P = t.g->players[0]; CHECK(t.s->pl[0].arm == Arm(a) && t.s->pl[0].onStage, "%s: Waffe nicht in der Hand", n.c_str());
			for (Blow b : {Blow::L1, Blow::L2, Blow::L3, Blow::Heavy, Blow::Charged, Blow::Sprint}) { P.fight.glow = 1; P.fight.cur = Strike::None; P.m.stamina = 1; t.g->beginStrike(0, blowOf(Arm(a), b), yawDir(P.m.yaw), true); for (int i = 0; i < 50; ++i) { P.fight.idle = 0; t.step(); measure(t.s->pl[0], *fit, w, n + " Zug " + std::to_string(int(b)) + " Bild " + std::to_string(i)); } }
			printf("    %-14s rechts %.1f mm, links %.1f mm, Arm gestreckt %.1f %%\n", n.c_str(), double(w.right * 1000), double(w.left * 1000), double(w.arm * 100));
			CHECK(!w.nan && w.right < .002f && w.left < .006f && w.arm < .10f, "%s: %.4f %.4f %.3f bei %s", n.c_str(), double(w.right), double(w.left), double(w.arm), (w.at + ", Arm " + w.wo).c_str()); } }
}
TEST(buehne_griff_elfen, "Heldenbühne: alle Waffen in jedem Zug in den Händen der kleinsten und grössten Elfen") { alleWaffen(Volk::Elfen); }
TEST(buehne_griff_orks, "Heldenbühne: alle Waffen in jedem Zug in den Händen der kleinsten und grössten Orks") { alleWaffen(Volk::Orks); }
TEST(buehne_griff_zwerge, "Heldenbühne: alle Waffen in jedem Zug in den Händen der kleinsten und grössten Zwerge") { alleWaffen(Volk::Zwerge); }
TEST(buehne_wege, "Heldenbühne: Laufen, Klettern, Gleiten und Schwimmen im neuen Körper, der Gleiter bleibt in den Händen") {
	CHECK(ready()); if (!ready()) return; const Bare bare;
	for (int h : {0, 1, 2}) {
		Bench t({0, 0, 0}); t.look(h); HeroLook l = heroDefs()[size_t(h)].look; clampHero(l); const auto fit = bodyFit(l.body); Worst w; auto run = [&](int n, const char* name) { for (int i = 0; i < n; ++i) { t.step(); measure(t.s->pl[0], *fit, w, name); } };
		t.to(t.ground(46, -13), .1f); run(30, "stehen"); t.in.wish = {1, 0, 0}; run(60, "laufen"); t.in.sprint = true; run(60, "rennen"); t.in.jump = t.in.jumpHeld = true; run(50, "springen"); t.in = {}; run(40, "ausruhen"); CHECK(w.sole < .13f, "%d: Sohle %.3f bei %s", h, double(w.sole), w.at.c_str());
		t.to(kLedge + V3{-6, -6, 26}, 3.f); t.g->players[0].m.v = {-9, 1, 0}; t.in.wish = {-1, .1f, 0}; t.in.stick = {0, 1}; t.in.glide = true; run(120, "gleiten"); CHECK(t.g->players[0].m.mode == Move::Glide); Geo e; t.s->pl[0].build(e); size_t tri = 0; for (const Mesh& m : e.m) tri += m.i.size() / 3; CHECK(tri > 100, "der Gleiter fehlt");
		CHECK(!w.nan && w.right < .002f && w.left < .006f && w.arm < .10f, "%d: %.4f %.4f %.3f bei %s", h, double(w.right), double(w.left), double(w.arm), (w.at + ", Arm " + w.wo).c_str()); printf("    Held %d: Hand %.1f mm, Arm %.1f %%, Sohle %.1f mm\n", h + 1, double(std::max(w.right, w.left) * 1000), double(w.arm * 100), double(w.sole * 1000));
	}
}
TEST(buehne_voelker, "Heldenbühne: die drei neuen Vorlagen, der kleinste Zwerg und die grössten Elfen und Orks laufen, klettern, sitzen und gleiten, ohne dass Hand oder Fuss daneben liegt") {
	CHECK(ready()); if (!ready()) return; const Bare bare; std::vector<std::pair<std::string, HeroLook>> wer; for (int h : {6, 7, 8}) wer.push_back({heroDefs()[size_t(h)].id, heroDefs()[size_t(h)].look}); auto rand_ = [&](const char* n, Volk v, float g) { HeroLook l = heroDefs()[8].look; l.body = volkLook(int(v), g); l.body[Shape8::Groesse] = g; wer.push_back({n, l}); }; rand_("kleinste Zwergin", Volk::Zwerge, -1); rand_("groesster Elf", Volk::Elfen, 1); rand_("groesster Ork", Volk::Orks, 1);
	for (auto& [n, l] : wer) { clampHero(l); Bench t({0, 0, 0}); HeroStart st; heroKeep(t.g->f, "a", l, st); const auto fit = bodyFit(l.body); Worst w; auto run = [&](int k, const char* name) { for (int i = 0; i < k; ++i) { t.step(); measure(t.s->pl[0], *fit, w, name); } }; Mover& m = t.g->players[0].m;
		t.to(t.ground(46, -13), .1f); t.step(3); /* das neue Aussehen gilt ab dem zweiten Bild */ run(30, "stehen"); t.in.wish = {1, 0, 0}; run(60, "laufen"); t.in.sprint = true; run(60, "rennen"); t.in.jump = t.in.jumpHeld = true; run(50, "springen"); t.in = {}; run(40, "ausruhen"); CHECK(w.sole < .13f, "%s: Sohle %.3f bei %s", n.c_str(), double(w.sole), w.at.c_str());
		CHECK(m.sit(m.p + V3{0, 0, .45f}, m.yaw, m.p, false)); run(90, "sitzen"); CHECK(m.mode == Move::Sit); { std::vector<Xf> P; Face face; heroPose(t.s->pl[0], *fit, P, face); const float sitz = P[size_t(BodyBone::Pelvis)].p.z - m.p.z; CHECK(sitz > .02f && sitz < .24f, "%s: Becken %.2f m ueber dem Sitz", n.c_str(), double(sitz)); }
		{ const V3 dir = norm(flat(-kPeakN)), a = kPeakN + dir * 75.f; t.to(t.ground(a.x, a.y), yawOf(-dir)); bool hoch = false; for (int i = 0; i < 1500 && !hoch; ++i) { t.in.wish = -dir; t.in.stick = {0, 1}; t.in.jump = i % 50 == 0; t.step(); hoch = m.mode == Move::Climb; } CHECK(hoch, "%s kommt nicht an die Wand", n.c_str()); for (int i = 0; i < 90 && m.mode == Move::Climb; ++i) { m.stamina = 1; t.in.wish = -dir; t.in.stick = {0, 1}; run(1, "klettern"); } t.in = {}; }
		t.to(kLedge + V3{-6, -6, 26}, 3.f); m.v = {-9, 1, 0}; t.in.wish = {-1, .1f, 0}; t.in.stick = {0, 1}; t.in.glide = true; run(120, "gleiten"); CHECK(m.mode == Move::Glide);
		CHECK(!w.nan && w.right < .002f && w.left < .006f && w.arm < .10f, "%s: %.4f %.4f %.3f bei %s", n.c_str(), double(w.right), double(w.left), double(w.arm), (w.at + ", Arm " + w.wo).c_str()); printf("    %s: Hand %.1f mm, Arm %.1f %%, Sohle %.1f mm\n", n.c_str(), double(std::max(w.right, w.left) * 1000), double(w.arm * 100), double(w.sole * 1000)); }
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
	CHECK(ready()); if (!ready()) return; const Bare bare; Bench t({0, 0, 0}); t.to(t.ground(1, 6), .3f); double most = 0; t.step(3); for (int i = 0; i < 400; ++i) { const double was = t.ms; t.step(); most = std::max(most, t.ms - was); }
	const size_t k = t.bodies(); t.ms = 0; t.step(120); const double neu = t.ms / 120; heroBare(false); t.step(10); t.ms = 0; t.step(120); const double alt = t.ms / 120; heroBare(true); printf("    %zu Netze auf der Buehne, Darstellung %.2f ms je Bild (alte Figuren %.2f), schwerster Bauschritt %.0f ms\n", k, neu, alt, most); CHECK(k >= 4, "%zu", k); CHECK(neu < alt + 25, "%.1f %.1f", neu, alt);
}
TEST(buehne_still, "Heldenbühne: im Spiel steht die Figur nach kurzem in ihrer eigenen Haltung, geht ohne Sprung hinein und beim ersten Schritt wieder hinaus") {
	CHECK(ready()); if (!ready() || wearDefs().empty()) return; auto lage = [](const Bench& t, BodyBone b) { for (const BodyDraw& d : t.s->stg.bodies) if (d.key == 0x48000000u) return aether::at(t.s->stg.bones[d.bone0 + uint32_t(b)], t.s->stg.skins[size_t(d.mesh)].m->bones[size_t(b)].rest.p); return V3{}; };
	for (int h : {0, 3}) for (const V3 ort : {V3{46, -13, 0}, V3{60, -30, 0}}) { Bench t({0, 0, 0}); t.look(h); { HeroStart st = heroDefs()[size_t(h)].start; st.held = uint8_t(h + 1); heroKeep(t.g->f, "a", heroDefs()[size_t(h)].look, st); } t.to(t.ground(ort.x, ort.y), .1f); t.step(20); const Figure& f = t.s->pl[0]; CHECK(f.onStage && f.packOn, "Held %d nicht auf der Buehne", h); float ruck = 0; V3 was = lage(t, BodyBone::HandL), hin = was, fuss = lage(t, BodyBone::FootL), fuss0 = fuss; float fr2 = 0;
		for (int i = 0; i < 150; ++i) { t.step(); const V3 p = lage(t, BodyBone::HandL), q = lage(t, BodyBone::FootL); ruck = std::max(ruck, dist(p, was)); fr2 = std::max(fr2, dist(q, fuss)); was = p; fuss = q; } CHECK(f.calm, "Held %d ruht nicht", h); CHECK(dist(was, hin) > .02f || dist(fuss, fuss0) > .02f, "Held %d steht wie zuvor", h); CHECK(ruck < .045f && fr2 < .03f, "Held %d springt: Hand %.3f, Fuss %.3f je Bild", h, double(ruck), double(fr2));
		const BodyFit& fit = *bodyFit([&] { HeroLook l = heroDefs()[size_t(h)].look; clampHero(l); return l.body; }()); for (int i = 0; i < 2; ++i) { const BodyBone b = onSide(BodyBone::FootL, i); const V3 p = lage(t, b); const float boden = t.g->world.terrain.height(p.x, p.y), sohle = p.z - fit.bone(b).p.z; CHECK(std::fabs(sohle - boden) < .035f, "Held %d Fuss %d: %.3f ueber dem Boden", h, i, double(sohle - boden)); }
		t.in.wish = {1, 0, 0}; ruck = 0; for (int i = 0; i < 30; ++i) { const V3 o0 = f.origin; const V3 p0 = lage(t, BodyBone::HandL); t.step(); ruck = std::max(ruck, dist(lage(t, BodyBone::HandL) - f.origin, p0 - o0)); } CHECK(!f.calm && ruck < .09f, "Held %d beim Losgehen: %.3f je Bild", h, double(ruck)); }
}
TEST(buehne_rolle, "Heldenbühne: die Gleiterrolle liegt bei jedem Helden am Rücken an, ihr Gurt gehört zum Kleid und steht in keiner Auswahl") {
	CHECK(ready()); if (!ready() || wearDefs().empty()) return; CHECK(wearDef("gleitergurt")); { Bench t({0, 0, 0}); t.g->f.set("wind.gleiter", 0); t.to(t.ground(46, -13), .1f); t.step(6); CHECK(!t.s->pl[0].look.glider && !t.s->pl[0].packOn, "ohne Gleiter haengt schon eine Rolle am Ruecken"); } for (const WearDef& d : wearDefs()) CHECK(std::string(d.id) != "gleitergurt");
	for (int h = 0; h < kHeroes; ++h) { Bench t({0, 0, 0}); t.look(h); t.to(t.ground(46, -13), .1f); t.step(6); const Figure& f = t.s->pl[0]; if (!f.look.glider) continue; CHECK(f.packOn); const Xf P = f.packAt(); const float R = .056f * f.look.h; float nah = 1, tief = 0; for (const BodyDraw& d : t.s->stg.bodies) if (d.key == 0x48000000u || d.key == 0x48000002u) { const SkinMesh& m = *t.s->stg.skins[size_t(d.mesh)].m; for (const SkinVertex& v : m.lod[0].v) { V3 p; for (int k = 0; k < 4; ++k) if (v.w[k] > 0) p += aether::at(t.s->stg.bones[d.bone0 + v.b[k]], v.p) * v.w[k]; const V3 q = P.toLocal(p); if (std::fabs(q.z) > .30f * f.look.h) continue; const float a = std::hypot(q.x, q.y) - R; nah = std::min(nah, a); bool band = false; for (int k = 0; k < 4; ++k) band |= v.w[k] > .1f && int(v.b[k]) >= kWearBones; if (!band && !(int(v.b[0]) > int(BodyBone::ClavicleR) - 0 && int(v.b[0]) <= int(BodyBone::PinkyR3))) tief = std::max(tief, -a); } }
		CHECK(nah < .012f, "Held %d: die Rolle schwebt %.3f m vor dem Ruecken", h, double(nah)); CHECK(tief < .022f, "Held %d: die Rolle steckt %.3f m im Kleid", h, double(tief)); }
}
TEST(buehne_rolle_tief, "Heldenbühne: über Umhang, Flügel und Scheibe hängt die Gleiterrolle schlank am Gurt, sonst bleibt sie auf dem Rücken") {
	CHECK(ready()); if (!ready() || wearDefs().empty()) return; int tief = 0; float weit = 0; for (const ArmorLook& L : armorLooks()) for (float statur : {-1.f, 1.f}) { if (!L.back && statur > 0) continue; Bench t({0, 0, 0}); HeroLook l = heroDefs()[0].look; l.body[Shape8::Groesse] = l.body[Shape8::Gewicht] = l.body[Shape8::Huefte] = statur; heroKeep(t.g->f, "a", l, HeroStart{}); Pack& p = t.g->mod.tasche.grant(*t.g, 0); Gear q; q.def = std::string("satz.") + L.set + ".brust"; q.level = 100; q.rar = Rarity::Woven; p.on[size_t(GearSlot::Chest)] = t.g->mod.tasche.put(*t.g, 0, q); t.to(t.ground(46, -13), .1f); t.step(6);
		const Figure& f = t.s->pl[0]; CHECK(f.onStage && f.packOn && f.look.glider, "%s", L.set); const Xf P = f.packAt(); const float S = f.look.h, hoch = (P.p.z - f.origin.z) / S; if (!L.back) { CHECK(f.packForm.x == 1 && f.packForm.y == 1 && hoch > 1.15f, "%s: Rolle auf %.2f", L.set, double(hoch)); continue; } ++tief;
		CHECK(f.packForm.x < .8f && hoch > .85f && hoch < 1.08f, "%s: Rolle auf %.2f der Groesse", L.set, double(hoch)); CHECK(std::fabs(P.dir({0, 0, 1}).z) < .3f, "%s: Rolle liegt nicht quer", L.set); const V3 bk = f.j.hip.toLocal(P.p); CHECK(bk.x < -.05f * S && bk.x > -.25f * S, "%s, Statur %.0f: Rolle %.3f hinter dem Becken", L.set, double(statur), double(-bk.x / S));
		weit = std::max(weit, -bk.x / S); const uint32_t gurt = uint32_t(std::count_if(t.s->stg.bodies.begin(), t.s->stg.bodies.end(), [](const auto& b) { return b.key == 0x48000002u; })); CHECK(gurt == 1); }
	std::printf("    Rolle hoechstens %.3f hinter dem Becken\n", double(weit)); CHECK(tief >= 20);
}
TEST(buehne_funken, "Heldenbühne: Funken erst ab Sagenhaft, wenige, auf «leicht» noch weniger, bei wenig Bewegung keine") {
	CHECK(ready()); if (!ready() || wearDefs().empty()) return; auto zahl = [](Rarity r, float guete, bool ruhig) { Bench t({0, 0, 0}); t.look(0); t.o.quality = guete; t.o.reduced = ruhig; Pack& p = t.g->mod.tasche.grant(*t.g, 0); int i = 0; for (const char* k : {".kopf", ".brust", ".haende", ".beine"}) { Gear q; q.def = std::string("satz.sonne") + k; q.level = 100; q.rar = r; p.on[size_t(GearSlot::Head) + size_t(i++)] = t.g->mod.tasche.put(*t.g, 0, q); } t.to(t.ground(46, -13), .1f); t.step(10); size_t n = 0; for (int k = 0; k < 600; ++k) { t.step(); const V3 o = t.s->pl[0].origin; for (const Spark& e : t.s->stg.sparks) n += std::fabs(e.t0 - t.s->stg.now()) < .001f && dist(e.p, o) < 3 && e.glow == 1.f && e.curl == .10f; } return n; };
	const size_t kost = zahl(Rarity::Fine, 3, false), sage = zahl(Rarity(4), 3, false), web = zahl(Rarity::Woven, 3, false), leicht = zahl(Rarity::Woven, 0, false), ruhig = zahl(Rarity::Woven, 3, true); std::printf("    Funken in 10 s: Kostbar %zu, Sagenhaft %zu, Himmelsgewebt %zu, leicht %zu, ruhig %zu\n", kost, sage, web, leicht, ruhig); CHECK(kost == 0 && ruhig == 0); CHECK(sage > 4 && web > sage && web < 60); CHECK(leicht > 0 && leicht * 2 < web);
}
TEST(buehne_haarstoff, "Heldenbühne: langes Haar und Bärte liegen auf Kragen und Schal, nicht darin") {
	CHECK(ready()); if (!ready() || wearDefs().empty()) return; for (const HeroDef& d : heroDefs()) { HeroLook l = d.look; clampHero(l); HeroBody b; b.set(l, l.dressed(), 3); b.now(); if (!b.hair || !b.cloth) { CHECK(false, "%s", d.id); continue; } CHECK(!b.hair->lod.empty()); const auto again = hairOver(b.hair, b.cloth.get(), *b.fit); float weit = 0; size_t n = 0; for (size_t i = 0; i < b.hair->lod[0].v.size(); ++i) { const float w = dist(b.hair->lod[0].v[i].p, again->lod[0].v[i].p); weit = std::max(weit, w); n += w > .006f; } CHECK(double(n) < .02 * double(b.hair->lod[0].v.size()), "%s: %zu Ecken stecken noch im Stoff, am tiefsten %.3f", d.id, n, double(weit)); CHECK(b.hair->triangles(0) == again->triangles(0)); }
}
