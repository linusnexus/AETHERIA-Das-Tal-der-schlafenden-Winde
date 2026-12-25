// Effekte: Werkzeugkasten und Rezepte. Mit FX_OUT=<Ordner> schreibt der letzte Test Aufnahmen fuer den Schauraum (Web/bild/effekte.html?schau=aufnahme&datei=...)
#include "Aether/FxRecipes.h"
#include "Aether/Show.h"
#include "test.h"
#include <cstdlib>
#include <cstdio>
#include <map>
using namespace aether;

namespace {
struct Take { const char* name; float seconds; std::function<void(FxKit&, int, float, FxFlow&)> tick; }; // Bild, Zeit seit Beginn
const std::vector<Take>& takes() { // dieselben zwoelf wie in Docs/Web-Aufbau.md
	const V3 O{0, 0, 0}, X{1, 0, 0}; auto once = [](std::function<void(FxKit&)> go) { return [=](FxKit& f, int i, float, FxFlow&) { if (i == 0) go(f); }; }; const float dt = 1 / 60.f; auto rise = [](float t, float a, float b, float up) { return sat(t / up) * sat((b - t) / a); };
	static const std::vector<Take> all = {
		{"wucht", 2.6f, once([=](FxKit& f) { recipe::impact(f, O, X); })}, {"sichel", 1.6f, once([=](FxKit& f) { recipe::crescent(f, {0, 0, 1.15f}, {.35f, -1, 0}); })}, {"blitz", 2.4f, once([=](FxKit& f) { recipe::lightning(f, O); })},
		{"glutatem", 3.0f, [=](FxKit& f, int, float t, FxFlow& q) { recipe::breath(f, {0, 4.6f, 2.5f}, {.05f, -1, -.21f}, 9.5f, rise(t, .4f, 2.0f, .25f), dt, q); }}, {"frostfeld", 3.4f, once([=](FxKit& f) { recipe::frostField(f, O); })}, {"dornen", 2.8f, once([=](FxKit& f) { recipe::thorns(f, {1.5f, 4.2f, 0}, {-.2f, -1, 0}); })},
		{"sturmwand", 3.0f, [=](FxKit& f, int, float t, FxFlow& q) { recipe::stormWall(f, O, 3.6f, 5.2f, rise(t, .5f, 2.8f, .5f), dt, q); }}, {"flut", 2.6f, [=](FxKit& f, int, float t, FxFlow& q) { recipe::wave(f, {1.5f - .3f * t, 5.5f - 4.2f * t, 0}, {-.35f, -1, 0}, 9, 2.3f, rise(t, .5f, 2.4f, .5f), dt, q); }},
		{"lichtsaeule", 3.0f, once([=](FxKit& f) { recipe::pillar(f, O); })}, {"portal", 3.0f, [=](FxKit& f, int, float t, FxFlow& q) { recipe::portal(f, {0, 0, 1.75f}, {-1, .25f, 0}, 1.6f, rise(t, .35f, 2.9f, .55f), dt, q); }}, {"haltungsbruch", 1.8f, once([=](FxKit& f) { recipe::breakGuard(f, {0, 0, 1.25f}, {-.6f, -.8f, 0}); })}, {"tod", 3.4f, once([=](FxKit& f) { recipe::death(f, O, 1.9f); })}};
	return all;
}
bool ok(V3 v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z) && len2(v) < 1e8f; }
struct Tally { size_t sparks = 0, shapes = 0, lamps = 0, live = 0, bytes = 0, warps = 0, born = 0, all = 0; float glow = 0, trauma = 0; bool fine = true; };
Tally play(const Take& k, float density, bool reduced) {
	Stage st; FxKit fx(st); fx.density = density; fx.reduced = reduced; FxFlow q; Tally t; std::vector<float> sparkEnd, shapeEnd; const float dt = 1 / 60.f; const int n = int((k.seconds + 1.5f) * 60);
	for (int i = 0; i < n; ++i) { st.begin(dt); fx.run(dt); const float now = float(i) * dt; if (now < k.seconds) k.tick(fx, i, now, q); size_t a = 0, b = 0;
		for (const Spark& s : st.sparks) { t.fine = t.fine && ok(s.p) && ok(s.v) && s.life > .02f && s.life < 6 && s.size > 0 && s.size < 3 && s.glow >= 0; t.glow = std::max(t.glow, s.glow); sparkEnd.push_back(now + s.life); } for (const Shape& s : st.born) { t.fine = t.fine && ok(s.p) && ok(s.d) && s.life > .02f && s.life < 12 && s.s0 >= 0 && s.s0 < 30 && s.s1 < 30 && s.glow >= 0; t.glow = std::max(t.glow, s.glow); t.warps += (s.flags & kWarpPass) != 0; shapeEnd.push_back(now + s.life); }
		for (const Shape& s : st.live) { t.fine = t.fine && ok(s.p) && ok(s.d); t.warps += (s.flags & kWarpPass) != 0; } for (const StripV& s : st.stripV) t.fine = t.fine && ok(s.a) && ok(s.b); for (const StripDraw& s : st.strips) t.fine = t.fine && s.count >= 2 && s.first + s.count <= st.stripV.size();
		for (float e : sparkEnd) a += e > now; for (float e : shapeEnd) b += e > now; t.sparks = std::max(t.sparks, a); t.shapes = std::max(t.shapes, b); t.lamps = std::max(t.lamps, st.lights.size()); t.live = std::max(t.live, st.live.size()); t.bytes = std::max(t.bytes, st.bytes()); t.trauma = std::max(t.trauma, st.kick.trauma); t.born += st.born.size(); t.all += st.sparks.size(); }
	t.fine = t.fine && st.later.empty() && fx.st.sparks.empty(); return t;
}
}

TEST(fx_bounds, "Effekte: alle zwölf Rezepte bleiben endlich, enden von selbst und halten die Grenzen ein") {
	CHECK(takes().size() == 12); for (const Take& k : takes()) { const Tally t = play(k, 1, false); CHECK(t.fine, "%s", k.name); CHECK(t.sparks <= 420, "%s: %zu Teilchen", k.name, t.sparks); CHECK(t.shapes <= 220, "%s: %zu Formen", k.name, t.shapes); CHECK(t.lamps <= 14, "%s: %zu Lichter", k.name, t.lamps); CHECK(t.glow <= 4.6f, "%s: Leuchtstärke %.1f", k.name, t.glow); CHECK(t.bytes < 40000, "%s: %zu Byte je Bild", k.name, t.bytes); CHECK(t.sparks > 25 || t.shapes > 12, "%s ist zu mager", k.name); }
}
TEST(fx_steps, "Effekte: weniger Dichte spart Teilchen, reduzierte Bewegung nimmt Verzerrung und Wucht heraus") {
	size_t full = 0, half = 0; for (const Take& k : takes()) { const Tally a = play(k, 1, false), b = play(k, .4f, true); full += a.all; half += b.all; CHECK(b.fine, "%s", k.name); CHECK(b.warps == 0, "%s verzerrt trotzdem", k.name); CHECK(a.trauma == 0 || b.trauma < a.trauma * .5f, "%s", k.name); CHECK(b.born * 10 >= a.born * 4, "%s verliert seine Formen", k.name); } CHECK(half < full * .62f, "%zu von %zu", half, full);
}
TEST(fx_kit, "Effekte: Klingenspur, Band und feste Körper aus dem Werkzeugkasten") {
	Stage st; FxKit fx(st); FxTrail t; for (int i = 0; i < 30; ++i) { st.begin(1 / 60.f); const float a = float(i) * .2f; t.add({std::cos(a), std::sin(a), 1}, {2 * std::cos(a), 2 * std::sin(a), 1.2f}, st.clock); t.draw(fx, {1, 1, 1, 1}, {1, .5f, 0, 0}); } CHECK(t.cuts.size() >= 8 && t.cuts.size() <= 10, "%zu", t.cuts.size()); CHECK(st.strips.size() == 1 && st.strips[0].count == t.cuts.size()); CHECK((st.stripV.back().c >> 24) == 255 && (st.stripV.front().c >> 24) < 40);
	t.add({50, 0, 1}, {52, 0, 1}, st.clock + .01); CHECK(t.cuts.size() == 1, "ein Sprung zieht kein Band"); st.begin(1 / 60.f); fx.band({{0, 0, 0}, {1, 0, 0}, {2, 0, 1}}, .1f, {1, 1, 1, 1}, {1, 1, 1, 0}, 2); CHECK(st.strips.size() == 1 && st.strips[0].arg[0] == .1f && st.stripV.size() == 3); fx.band({{0, 0, 0}}, .1f, {}, {}, 1); CHECK(st.strips.size() == 1);
	fx.spikes({3, 0, 0}, {0, 0, 1}, 7, 2, .8f, 1, {.3f, .3f, .3f, 1}, FxKit::Bone); CHECK(st.born.size() == 7); for (const Shape& s : st.born) { CHECK((s.kind & 255) == uint32_t(Form::Cone) && (s.kind >> 8 & 255) == FxKit::Bone && (s.flags & kLitShape)); CHECK(s.p.z > 1 && s.d.z < 0 && len(V3{s.d.x - 3, s.d.y, 0}) <= .81f); }
	fx.debris({0, 0, 2}, {0, 0, 1}, 6, 5, .2f, {1, 1, 1, 1}, FxKit::Iron); CHECK((st.born.back().kind >> 8 & 255) == FxKit::Iron && st.born.back().arg[0] > 0); fx.beam({0, 0, 0}, {1, 0, 0}, .2f, 1, {1, 1, 1, 1}).arg[0] = .1f; CHECK(st.born.back().arg[0] == .1f);
}
TEST(fx_guide, "Effekte: das Muster aus Docs/Web-Aufbau.md trägt den eigenen Satz in jede Meldung") {
	Stage st; st.begin(1 / 60.f); FxKit fx(st); FxTrail klinge; const V3 p{1, 2, 0}, kUp{0, 0, 1}; const uint32_t own = uint32_t(fxPack("mahlgast")); CHECK(own == 1);
	fx.pack = fxPack("mahlgast"); const V3 at = fx.onGround(p); const Pal c = pal::glut(); fx.own(Form::Decal, 0, at, 3, 3, 5, c.dark, c.main, 1.6f).flags = kStay; fx.after(.08f, [=](FxKit& f) { f.own(Form::Dome, 1, at, .6f, 3.2f, .5f, c.main, c.cold, 1.4f); });
	fx.hold(Form::Ring, 3, fx.pack, at, 2, .4f, c.main); Burst b; b.mote = 0; b.pack = fx.pack; b.c0 = c.hot; b.c1 = c.main; b.glow = 2; b.size = .12f; fx.burst(at + kUp, kUp, 30, b);
	for (int i = 0; i < 4; ++i) klinge.add({float(i) * .1f, 0, 1}, {float(i) * .1f, 0, 2}, st.clock + i * .016); klinge.draw(fx, c.hot, c.main, 2.2f, Paint(2), fx.pack);
	CHECK(st.born.size() == 1 && (st.born[0].kind >> 16 & 255) == own && (st.born[0].flags & kStay)); CHECK(st.live.size() == 1 && (st.live[0].kind >> 16 & 255) == own && (st.live[0].kind >> 8 & 255) == 3); CHECK(st.sparks.size() == 30 && (st.sparks[0].kind >> 8 & 255) == own); CHECK(st.strips.size() == 1 && (st.strips[0].kind >> 16 & 255) == own && (st.strips[0].kind >> 8 & 255) == 2);
	st.begin(.1f); fx.run(.1f); CHECK(st.born.size() == 1 && (st.born[0].kind >> 8 & 255) == 1, "die gestaffelte Kuppel kommt nach");
}
TEST(fx_take, "Effekte: Aufnahmen für den Schauraum") {
	const char* dir = std::getenv("FX_OUT"); std::vector<uint8_t> o; for (const Take& k : takes()) { Stage st; FxKit fx(st); FxFlow q; o.clear(); auto raw = [&](const void* p, size_t n) { const auto* b = static_cast<const uint8_t*>(p); o.insert(o.end(), b, b + n); }; auto u = [&](uint32_t x) { raw(&x, 4); }; const int n = int((k.seconds + .8f) * 60); raw("FXA1", 4); u(uint32_t(n));
		for (int i = 0; i < n; ++i) { st.begin(1 / 60.f); fx.run(1 / 60.f); const float t = float(i) / 60.f; if (t < k.seconds) k.tick(fx, i, t, q); const float c = st.now(); raw(&c, 4); auto list = [&](const auto& v) { u(uint32_t(v.size())); raw(v.data(), v.size() * sizeof(v[0])); }; list(st.sparks); list(st.born); list(st.live); list(st.strips); list(st.stripV); list(st.signs); list(st.lights); raw(&st.kick.trauma, 4); }
		CHECK(o.size() > 2000 && o.size() % 4 == 0); if (dir) { const std::string p = std::string(dir) + "/" + k.name + ".fxa"; if (std::FILE* f = std::fopen(p.c_str(), "wb")) { std::fwrite(o.data(), 1, o.size(), f); std::fclose(f); } else CHECK(false, "%s", p.c_str()); } }
}
