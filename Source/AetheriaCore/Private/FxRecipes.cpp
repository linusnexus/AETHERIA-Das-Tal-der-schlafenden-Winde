// Rezepte. Jeder grosse Effekt hat drei Stimmen: Tusche (deckt, haelt die Form auf heller Wiese), Licht (traegt den Schlag), Faden (die Handschrift der Weber). Und drei Zeiten: Ansage, Schlag, Nachhall.
#include "Aether/FxRecipes.h"

namespace aether {
static const V3 kUp{0, 0, 1};
static V3 level(V3 d) { return norm(V3{d.x, d.y, 0}, V3{1, 0, 0}); }
static V3 left(V3 d) { return {-d.y, d.x, 0}; }
static Col gone(Col c) { c.a = 0; return c; }
static Col thin(Col c, float a) { c.a = a; return c; }

namespace pal {
Pal glut() { return {hex(0xff8a26), hex(0xffd98a), hex(0xb0441a), hex(0x2a1c18)}; }
Pal frost() { return {hex(0x86cdf2), hex(0xe2f8ff), hex(0x3f73d0), hex(0x1a2944)}; }
Pal blitz() { return {hex(0x8fb4ff), hex(0xe6f0ff), hex(0x6a4cf0), hex(0x191a36)}; }
Pal licht() { return {hex(0xffb23a), hex(0xffe9b0), hex(0x2fae9f), hex(0x3a2c26)}; }
Pal tiefe() { return {hex(0xa874ff), hex(0xe8d4ff), hex(0x32c4b4), hex(0x180f26)}; }
Pal flut() { return {hex(0x4cc4d6), hex(0xdcfaff), hex(0x1a6a9e), hex(0x0e283a)}; }
Pal dorn() { return {hex(0x9ad24e), hex(0xf0ffb8), hex(0x7a3c78), hex(0x2a2018)}; }
Pal wind() { return {hex(0xa8dccc), hex(0xf2fff4), hex(0x4a8c9c), hex(0x24323a)}; }
}

// Bausteine der Teilchen, damit alle Rezepte dieselbe Sprache sprechen
static Burst streaks(const Pal& c, float s) { Burst b; b.look = Mote::Streak; b.c0 = c.hot; b.c1 = c.main; b.glow = 3; b.size = .026f * s; b.sizeVar = .45f; b.grow = .25f; b.life = .46f; b.v0 = 5 * s; b.v1 = 15 * s; b.cone = 1.15f; b.drag = 3.6f; b.grav = 8; b.stretch = .045f; b.wind = 0; return b; }
static Burst embers(const Pal& c, float s) { Burst b; b.look = Mote::Ember; b.c0 = c.hot; b.c1 = c.main; b.c1.a = .0f; b.glow = 2.6f; b.size = .030f * s; b.sizeVar = .6f; b.grow = .4f; b.life = 1.6f; b.lifeVar = .5f; b.v0 = .8f * s; b.v1 = 3.4f * s; b.cone = 1.0f; b.drag = 1.5f; b.grav = -.5f; b.curl = .55f * s; b.wind = .7f; b.radius = .5f * s; return b; }
static Burst threads(const Pal& c, float s) { Burst b; b.look = Mote::Thread; b.c0 = c.main; b.c1 = gone(c.hot); b.glow = 1.8f; b.size = .30f * s; b.grow = 1.5f; b.life = 1.1f; b.v0 = 1.5f * s; b.v1 = 4.5f * s; b.cone = 1.2f; b.drag = 2.6f; b.grav = .4f; b.spin = 2.2f; b.curl = .35f * s; b.wind = .5f; b.radius = .3f * s; return b; }
static Burst murk(const Pal& c, float s) { Burst b; b.look = Mote::Smoke; b.c0 = thin(c.dark, .82f); b.c1 = gone(c.dark); b.glow = 0; b.size = .42f * s; b.grow = 2.7f; b.life = 1.5f; b.v0 = .5f * s; b.v1 = 2.2f * s; b.cone = 1.1f; b.drag = 2.2f; b.grav = -.35f; b.spin = .9f; b.curl = .25f; b.wind = .7f; b.radius = .5f * s; b.flags = kLit; return b; }
static Burst ink(const Pal& c, float s) { Burst b; b.look = Mote::Ink; b.c0 = c.dark; b.c1 = gone(c.dark); b.glow = 0; b.size = .10f * s; b.sizeVar = .7f; b.grow = .7f; b.life = .6f; b.v0 = 3 * s; b.v1 = 9 * s; b.cone = 1.2f; b.drag = 3; b.grav = 9; b.stretch = .02f; b.wind = 0; return b; }

namespace recipe {
void impact(FxKit& f, V3 p, V3 dir, const Pal& c, float s) {
	const V3 at = f.onGround(p), hub = at + kUp * (.5f * s), d = level(dir);
	f.cracks(at, 2.9f * s, 5, c.main, f.rng.range(0, kTau)); f.flare(hub, 2.3f * s, .15f, c.hot, 3.4f); f.warp(hub, .6f * s, 4.6f * s, .45f, .9f);
	f.ring(at + kUp * .12f, kUp, .6f * s, 5.0f * s, 1.5f * s, .52f, c.main, 1.8f); f.dome(at, .7f * s, 3.3f * s, .28f, c.main, 1.1f, Paint::Shockwave);
	f.plates(at, 13, 2.0f * s, 5.4f * s, hex(0x6b6257), FxKit::Rock); f.dust(at, 2.0f * s, 20);
	Burst b = streaks(c, s); b.floor = at.z + .02f; f.burst(hub, kUp + d * .4f, 46, b); f.burst(hub, kUp * .8f + d, 16, ink(c, s));
	f.push(at, 10 * s); f.kick(.55f, d, 3); f.stop(.07f); f.flash(c.hot, .08f);
	f.after(.045f, [=](FxKit& k) { k.ring(at + kUp * .20f, kUp, .5f * s, 3.4f * s, .8f * s, .62f, c.cold, 1.3f, Paint::RingTear); k.debris(hub, kUp + d * .5f, 10, 8.5f * s, .17f * s, hex(0x5d554b), FxKit::Rock); Burst m = murk(c, s); m.v1 = 3.2f * s; k.burst(at + kUp * (.3f * s), kUp, 8, m); });
	f.after(.12f, [=](FxKit& k) { k.burst(at + kUp * (.25f * s), kUp, 34, embers(c, s)); k.burst(hub, kUp + d * .3f, 6, threads(c, s)); });
}

void crescent(FxKit& f, V3 p, V3 dir, const Pal& c, float s, float tilt) {
	const V3 d = level(dir), q = left(d), n = norm(kUp * std::cos(tilt) + q * std::sin(tilt)), at = p - d * (.35f * s); // tilt neigt die Ebene des Schnitts
	auto cut = [&](Paint k, float half, float r0, float r1, float w, float life, Col a, Col b, float glow, float bowl) -> Shape& { Shape& z = f.arc(at, n, d, half, r0 * s, r1 * s, w * s, life, a, glow, k); z.c1 = rgba(gone(b)); z.arg[1] = bowl; return z; };
	cut(Paint::SlashWide, 1.70f, 1.9f, 2.5f, 1.35f, .46f, c.cold, c.dark, 1.2f, .42f); cut(Paint::Slash, 1.50f, 2.0f, 2.8f, 1.30f, .34f, c.main, c.cold, 2.4f, .36f);
	f.warp(p + d * (1.6f * s), .5f * s, 2.6f * s, .28f, .6f); f.blink(p + d * s, c.main, 6 * s, 1.0f, .3f); f.push(p + d * (1.4f * s), 5 * s, .7f); f.kick(.16f, q, 1);
	const V3 x = d, y = norm(cross(n, x)); for (int i = 0; i < 15; ++i) { const float a = -1.3f + 2.6f * (float(i) + f.rng.f()) / 15.f; const V3 e = x * std::cos(a) + y * std::sin(a), t = y * std::cos(a) - x * std::sin(a); Burst b = streaks(c, s); b.cone = .22f; b.v0 = 5 * s; b.v1 = 10 * s; b.life = .34f; f.burst(at + e * (2.2f * s), t + e * .5f, 2, b); }
	f.after(.05f, [=](FxKit& k) { // die Welle loest sich und fliegt
		auto fly = [&](Paint q1, float half, float r0, float r1, float w, float life, Col a, Col b, float glow) { Shape& z = k.arc(at, n, d, half, r0 * s, r1 * s, w * s, life, a, glow, q1); z.c1 = rgba(gone(b)); z.ease = 0; z.arg[1] = .72f; }; fly(Paint::Slash, .70f, 2.4f, 9.5f, 1.9f, .62f, c.main, c.cold, 2.8f); });
	f.after(.10f, [=](FxKit& k) { Burst b = threads(c, s); b.v0 = 5 * s; b.v1 = 9 * s; b.cone = .5f; b.drag = 1.8f; k.burst(at + d * (2.4f * s), d, 7, b); Burst m; m.look = Mote::Petal; m.c0 = c.main; m.c1 = gone(c.hot); m.glow = .9f; m.size = .055f * s; m.life = 1.3f; m.v0 = 3 * s; m.v1 = 7 * s; m.cone = .7f; m.drag = 1.6f; m.grav = .8f; m.spin = 4; m.curl = .4f; m.radius = .8f * s; k.burst(at + d * (2.6f * s), d, 14, m); });
}

void lightning(FxKit& f, V3 p, const Pal& c, float s) {
	const V3 at = f.onGround(p), sky = at + V3{f.rng.range(-1.6f, 1.6f), f.rng.range(-1.6f, 1.6f), 0} * s + kUp * (13 * s);
	f.bolt(sky, at, .62f * s, .30f, c.main, 5, .055f); f.flare(at + kUp * (.4f * s), 2.7f * s, .17f, c.hot, 4.2f); f.decal(at, 2.4f * s, 6, c.dark, c.main, Paint::Scorch, f.rng.range(0, kTau), 1.8f);
	f.ring(at + kUp * .1f, kUp, .4f * s, 4.2f * s, .8f * s, .34f, c.main, 2.2f, Paint::Shockwave); f.warp(at + kUp * s, .4f * s, 3.6f * s, .32f, .8f); f.push(at, 9 * s, .9f); f.kick(.42f, {0, 0, -1}, 2); f.stop(.05f); f.flash(c.hot, .16f);
	auto crawl = [=](FxKit& k, int n, float r, float life) { const float a0 = k.rng.range(0, kTau); for (int i = 0; i < n; ++i) { const V3 o = yawDir(a0 + kTau * (float(i) + k.rng.f() * .5f) / float(n)); k.bolt(at + kUp * (.12f * s), k.onGround(at + o * (r * s * k.rng.range(.7f, 1.1f)), .10f * s), .17f * s, life, c.main, 1, .13f); } }; crawl(f, 5, 2.8f, .24f);
	Burst b = streaks(c, s); b.cone = 1.4f; b.v1 = 13 * s; b.floor = at.z + .02f; f.burst(at + kUp * (.3f * s), kUp, 40, b);
	f.after(.075f, [=](FxKit& k) { k.bolt(sky + V3{.6f, -.4f, 0} * s, at, .34f * s, .16f, c.cold, 2, .075f); crawl(k, 4, 3.6f, .20f); });
	f.after(.15f, [=](FxKit& k) { k.bolt(sky + V3{-.5f, .5f, 0} * s, at, .46f * s, .20f, c.main, 3, .065f); k.flare(at + kUp * (.3f * s), 1.5f * s, .10f, c.hot, 3); crawl(k, 3, 3.2f, .22f); Burst m = murk(c, s); m.v1 = 2.6f * s; k.burst(at, kUp, 7, m); });
	f.after(.32f, [=](FxKit& k) { crawl(k, 3, 2.2f, .16f); Burst g; g.look = Mote::Star; g.c0 = c.hot; g.c1 = gone(c.cold); g.glow = 2.4f; g.size = .10f * s; g.life = .7f; g.v0 = .4f; g.v1 = 2.4f * s; g.cone = 1.3f; g.radius = 1.2f * s; g.curl = .3f; k.burst(at + kUp * (.5f * s), kUp, 12, g); });
	f.after(.55f, [=](FxKit& k) { crawl(k, 2, 1.8f, .13f); });
}

void breath(FxKit& f, V3 mouth, V3 dir, float len, float on, float dt, FxFlow& q, const Pal& c) {
	q.age += dt; if (on < .02f) { q.acc[5] = 0; return; } dir = norm(dir); const float s = len / 8, v = 13 * s; f.lamp(mouth + dir * (len * .35f), c.main, len * .8f, 1.5f * on, 3); f.lamp(mouth + dir * (len * .8f), c.main, len * .5f, 1.1f * on, 2);
	q.acc[5] = std::min(len, q.acc[5] + v * .8f * dt); const float reach = std::max(.4f, q.acc[5] * on); // der Mantel waechst erst mit den Flammen hinaus
	Shape& k = f.hold(Form::Cone, int(Paint::Flame), 0, mouth, reach * .17f, .3f, c.main, 1.3f); k.d = mouth + dir * reach; k.c1 = rgba(c.cold);
	Shape& h = f.hold(Form::Card, int(Paint::Flare), 0, mouth + dir * (.25f * s), 1.1f * s * (.8f + .2f * std::sin(q.age * 41)), .15f, c.hot, 2.4f); h.d = dir;
	if (f.every(q.acc[0], 95, dt)) { Burst b; b.look = Mote::Flame; b.c0 = mix(c.main, c.hot, .25f); b.c1 = c.cold; b.glow = 1.9f; b.size = .20f * s; b.grow = 5.5f; b.life = .72f; b.lifeVar = .25f; b.v0 = v * .95f; b.v1 = v * 1.35f; b.cone = .15f; b.drag = .75f; b.grav = -1.2f; b.spin = 1.2f; b.stretch = .012f; b.curl = .5f * s; b.radius = .10f * s; f.burst(mouth, dir, int(1.7f + 95 * dt), b); }
	if (f.every(q.acc[1], 26, dt)) { Burst m = murk(c, s); m.c0.a = .7f; m.v0 = v * .7f; m.v1 = v * 1.05f; m.cone = .20f; m.life = 1.15f; m.drag = 1.1f; m.size = .30f * s; m.grow = 5; m.radius = .2f * s; m.grav = -1.6f; f.burst(mouth + dir * (.12f * len), dir, 1, m); }
	if (f.every(q.acc[2], 70, dt)) { Burst e = embers(c, s); e.v0 = v * .8f; e.v1 = v * 1.7f; e.cone = .22f; e.drag = 1.6f; e.life = 1.1f; e.radius = .15f * s; e.grav = -.8f; f.burst(mouth, dir, 2, e); }
	if (f.every(q.acc[3], 9, dt)) { Burst t = threads(c, s); t.v0 = v; t.v1 = v * 1.2f; t.cone = .16f; t.drag = 1.2f; t.life = .7f; t.stretch = .02f; f.burst(mouth, dir, 1, t); }
	const float down = -dir.z; if (on > .7f && down > .02f && f.every(q.acc[4], 9, dt)) { const float g = f.ground(mouth + dir * (len * .5f)), far = std::min(len, (mouth.z - g) / down) * f.rng.range(.82f, 1.05f); const V3 hit = f.onGround(mouth + level(dir) * far + V3{f.rng.range(-.8f, .8f), f.rng.range(-.8f, .8f), 0} * s); f.decal(hit, f.rng.range(.9f, 1.5f) * s, 3.5f, c.dark, c.main, Paint::Scorch, f.rng.range(0, kTau), 1.6f); Burst u; u.look = Mote::Flame; u.c0 = c.main; u.c1 = c.cold; u.glow = 1.7f; u.size = .34f * s; u.grow = .8f; u.life = .7f; u.v0 = .8f; u.v1 = 2.2f * s; u.cone = .5f; u.radius = .7f * s; u.grav = -2; f.burst(hit, kUp, 4, u); }
}

void frostField(FxKit& f, V3 p, const Pal& c, float s) {
	const V3 at = f.onGround(p); f.decal(at, 3.9f * s, 5, c.main, c.hot, Paint::FrostPatch, f.rng.range(0, kTau), 1.5f); f.flare(at + kUp * (.6f * s), 1.9f * s, .18f, c.hot, 3); f.ring(at + kUp * .14f, kUp, .4f * s, 4.3f * s, 1.1f * s, .7f, c.main, 1.5f, Paint::RingSoft); f.dome(at, .5f * s, 3.5f * s, .36f, c.main, 1.0f, Paint::Shockwave);
	f.push(at, 7 * s, .6f); f.kick(.25f, {}, 1); f.blink(at + kUp, c.main, 7 * s, 1.2f, .7f);
	f.spikes(at, kUp, 5, 2.5f * s, .55f * s, 2.6f, c.main, FxKit::Ice, c.hot, .8f);
	auto crown = [&](float t, float r, int n, float len) { f.after(t, [=](FxKit& k) { const float a0 = k.rng.range(0, kTau); for (int i = 0; i < n; ++i) { const float a = a0 + kTau * (float(i) + k.rng.range(-.25f, .25f)) / float(n); const V3 o = yawDir(a); k.spikes(at + o * (r * s * k.rng.range(.88f, 1.1f)), norm(kUp + o * .55f), 1, len * s * k.rng.range(.7f, 1.2f), 0, 2.4f, c.main, FxKit::Ice, c.hot, .7f); } Burst g; g.look = Mote::Shard; g.c0 = c.hot; g.c1 = c.main; g.glow = .9f; g.size = .05f * s; g.life = .7f; g.v0 = 2 * s; g.v1 = 5 * s; g.cone = .9f; g.drag = 1.5f; g.grav = 9; g.spin = 9; g.floor = at.z + .02f; g.flags = kLit; k.ringBurst(at + kUp * .2f, kUp, r * s, n * 2, g); }); };
	crown(.07f, 1.15f, 6, 1.35f); crown(.16f, 2.15f, 9, 1.0f); crown(.27f, 3.15f, 11, .62f);
	f.after(.05f, [=](FxKit& k) { Burst m; m.look = Mote::Mist; m.c0 = thin(c.hot, .5f); m.c1 = gone(c.main); m.glow = 0; m.size = .8f * s; m.grow = 2; m.life = 2.4f; m.v0 = .8f * s; m.v1 = 2.4f * s; m.drag = 1.6f; m.wind = .6f; m.flags = kLit; k.ringBurst(at + kUp * (.25f * s), kUp, 1.0f * s, 18, m); Burst w; w.look = Mote::Snow; w.c0 = c.hot; w.c1 = c.main; w.glow = 1.2f; w.size = .035f * s; w.life = 2.2f; w.v0 = .5f; w.v1 = 2.6f * s; w.cone = 1.2f; w.drag = 1.4f; w.grav = .5f; w.curl = .6f; w.orbit = 1.1f; w.radius = 1.6f * s; w.wind = .8f; k.burst(at + kUp * (.6f * s), kUp, 46, w); });
	f.after(.3f, [=](FxKit& k) { Burst g; g.look = Mote::Star; g.c0 = c.hot; g.c1 = gone(c.main); g.glow = 2.2f; g.size = .11f * s; g.life = 1.1f; g.v0 = .1f; g.v1 = .6f; g.radius = 2.6f * s; g.lifeVar = .6f; k.burst(at + kUp * (.7f * s), kUp, 12, g); });
}

void thorns(FxKit& f, V3 p, V3 dir, float len, const Pal& c, float s) {
	const V3 d = level(dir), q = left(d); const int n = std::clamp(int(len / (.78f * s)), 3, 24); f.decal(f.onGround(p), 1.3f * s, 3, c.dark, c.main, Paint::Crack, std::atan2(d.y, d.x), 1.6f); f.kick(.2f, d, 0); f.push(p, 4 * s, .5f);
	for (int i = 0; i < n; ++i) { const float u = float(i + 1) / float(n), side = (i % 2 ? 1.f : -1.f) * .32f * s, big = mix(.75f, 1.65f, u * u) * s; const V3 at = p + d * (len * u) + q * (side * (1 - u * .8f)); const bool last = i == n - 1;
		f.after(.045f * float(i) + .02f, [=](FxKit& k) { const V3 g = k.onGround(at); k.spikes(g, norm(kUp + d * .42f + q * (side * .8f)), last ? 5 : 2, (last ? 1.5f : 1.f) * 1.35f * big, (last ? .55f : .26f) * big, last ? 2.0f : 1.5f, hex(0x4a3524), FxKit::Root, c.main, .38f);
			k.dust(g, .7f * big, last ? 14 : 5, hex(0x8c7a5c)); Burst b = ink(c, s); b.c0 = hex(0x3c2c1e); b.c1 = b.c0; b.v0 = 2 * s; b.v1 = 6 * s; b.flags = kLit; b.floor = g.z; k.burst(g + kUp * .2f, kUp + d * .4f, 5, b); k.debris(g + kUp * .15f, kUp + d * .4f, 2, 5 * s, .10f * s, hex(0x5a4a38), FxKit::Rock); Burst l; l.look = Mote::Leaf; l.c0 = c.main; l.c1 = c.cold; l.glow = 0; l.size = .075f * s; l.life = 1.5f; l.v0 = 1.5f * s; l.v1 = 4 * s; l.cone = .9f; l.drag = 1.8f; l.grav = 2.2f; l.spin = 5; l.curl = .4f; l.wind = .8f; l.flags = kLit; k.burst(g + kUp * (.5f * big), kUp, last ? 12 : 3, l);
			if (i % 2 == 0 || last) k.decal(g, (last ? 2.1f : 1.15f) * s, last ? 4.5f : 3.2f, hex(0x5f8a34), c.main, Paint::Vines, k.rng.range(0, kTau), 1.3f); k.blink(g + kUp * .6f, c.main, 3.5f * big, last ? 2.f : .9f, .35f); if (!last) return;
			k.ring(g + kUp * .12f, kUp, .4f * s, 3.0f * s, .9f * s, .45f, c.main, 1.6f); k.flare(g + kUp * (.7f * s), 1.5f * s, .13f, c.hot, 2.6f); k.push(g, 7 * s); k.kick(.42f, d, 2); k.burst(g + kUp * .5f, kUp, 16, threads(c, s)); }); }
}

void stormWall(FxKit& f, V3 p, float r, float h, float on, float dt, FxFlow& q, const Pal& c) {
	q.age += dt; if (on < .02f) return; const V3 at = f.onGround(p); auto lay = [&](int look, float rr, float hh, float spin, Col a, float glow, float alpha) -> Shape& { Shape& k = f.hold(Form::Wall, look, 0, at, rr, .3f, thin(a, alpha * on), glow); k.w = hh; k.spin = spin; return k; };
	Shape& w0 = lay(int(Paint::DustWall), r, h * .62f, .9f, hex(0x8a7c66), 0, .92f); w0.c1 = rgba(c.dark); w0.arg[0] = 1.16f; w0.flags |= kLitShape; Shape& w1 = lay(int(Paint::DustWall), r * .93f, h * .30f, 1.5f, hex(0xa89878), 0, .9f); w1.arg[0] = 1.08f; w1.flags |= kLitShape;
	lay(int(Paint::WindLines), r * 1.03f, h, 1.2f, c.hot, 1.5f, 1).arg[0] = 1.42f; lay(int(Paint::WindLines), r * .97f, h * .9f, 1.9f, c.main, 1.3f, .95f).arg[0] = 1.30f; lay(int(Paint::WindLines), r * .90f, h * 1.12f, 2.6f, c.cold, 1.1f, .9f).arg[0] = 1.60f;
	Shape& g = f.hold(Form::Ring, int(Paint::RingInk), 0, at + kUp * .1f, r, .25f, thin(c.main, on), 1.2f); g.w = 1.1f; g.spin = 1.6f; f.lamp(at + kUp * (h * .4f), c.main, r * 2, .8f * on, 1);
	auto round = [&](int k, float rate, const Burst& b, float up) { if (!f.every(q.acc[k], rate, dt)) return; const float a = f.rng.range(0, kTau), z = f.rng.f(); const V3 o = yawDir(a); f.burst(at + o * (r * f.rng.range(.93f, 1.06f)) + kUp * (z * h * up), left(o) - o * .12f + kUp * .16f, 1, b); };
	for (int i = 0; i < 3; ++i) { Burst b = streaks(c, 1); b.life = .5f; b.v0 = r * 2.2f; b.v1 = r * 3.2f; b.cone = .1f; b.drag = .6f; b.grav = -1; b.stretch = .055f; b.glow = 1.7f; b.size = .026f; round(0, 60, b, 1.1f); }
	{ Burst l; l.look = Mote::Leaf; l.c0 = hex(0x8a9a4a); l.c1 = hex(0x6a5a34); l.glow = 0; l.size = .13f; l.life = 1.1f; l.v0 = r * 1.7f; l.v1 = r * 2.4f; l.cone = .2f; l.drag = .7f; l.grav = -1.5f; l.spin = 8; l.curl = .5f; l.flags = kLit; round(1, 34, l, .9f); }
	{ Burst d; d.look = Mote::Dust; d.c0 = thin(hex(0xb0a084), .55f); d.c1 = gone(hex(0xb0a084)); d.glow = 0; d.size = .7f; d.grow = 2.6f; d.life = 1.3f; d.v0 = r * 1.1f; d.v1 = r * 1.7f; d.cone = .2f; d.drag = 1.2f; d.flags = kLit; round(2, 26, d, .18f); }
	if (f.every(q.acc[3], 3.2f, dt)) { const float a = f.rng.range(0, kTau); const V3 o = yawDir(a) * r, e = yawDir(a + f.rng.range(.35f, .8f)) * r; f.bolt(at + o + kUp * (h * f.rng.range(.35f, .9f)), at + e + kUp * (h * f.rng.range(.1f, .6f)), .13f, .16f, c.hot, 1, .14f); }
	if (f.every(q.acc[4], 1.6f, dt)) f.push(at, r * 2.2f, .5f * on);
}

void wave(FxKit& f, V3 p, V3 dir, float width, float height, float on, float dt, FxFlow& q, const Pal& c) {
	q.age += dt; if (on < .02f) return; const V3 d = level(dir), s = left(d); const int n = 28; std::vector<StripV> v, foam; const float h = height * on; float u = 0;
	for (int i = 0; i <= n; ++i) { const float x = float(i) / float(n) * 2 - 1, e = std::sqrt(std::max(0.f, 1 - x * x * x * x)), wob = std::sin(x * 7 + q.age * 3.1f) * .10f + std::sin(x * 13 - q.age * 4.7f) * .05f; const V3 base = f.onGround(p + s * (x * width * .5f) - d * (x * x * width * .16f), -.05f); const float hh = h * (e * .92f + .08f) * (1 + wob); u = float(i) / float(n) * width; v.push_back({base, u, base + d * (hh * .62f) + kUp * hh, rgba(thin(c.main, e))}); foam.push_back({base - d * (.9f * h), u, base + d * (.55f * h) + kUp * .12f, rgba(thin(c.hot, e))}); }
	f.st.strip(foam, int(Paint::WindLines), 0, .9f * f.light); f.st.strip(v, int(Paint::Wave), 0, 1.1f * f.light); f.lamp(p + kUp * h, c.main, width, .7f * on, 1);
	auto along = [&](int k, float rate, const Burst& b, float up, float fwd, V3 to) { for (int g = 0; g < 4 && f.every(q.acc[k], rate / 4, dt); ++g) { const float x = f.rng.range(-.96f, .96f), e = std::sqrt(std::max(0.f, 1 - x * x * x * x)); f.burst(f.onGround(p + s * (x * width * .5f) - d * (x * x * width * .16f)) + kUp * (h * e * up) + d * (h * e * fwd), to, 1, b); } };
	{ Burst b; b.look = Mote::Spray; b.c0 = c.hot; b.c1 = gone(c.hot); b.glow = .3f; b.size = .30f * h; b.grow = 2.2f; b.life = .8f; b.v0 = 2; b.v1 = 5 + h; b.cone = .6f; b.drag = 1.6f; b.grav = 6; b.wind = .4f; b.flags = kLit; along(0, 110, b, 1.0f, .62f, d * .7f + kUp); }
	{ Burst b; b.look = Mote::Drop; b.c0 = c.hot; b.c1 = c.main; b.glow = .5f; b.size = .045f * h; b.life = .9f; b.v0 = 3; b.v1 = 7 + h; b.cone = .7f; b.drag = .4f; b.grav = 10; b.stretch = .02f; b.floor = p.z; b.flags = kLit; along(1, 120, b, .95f, .6f, d + kUp * .9f); }
	{ Burst b; b.look = Mote::Mist; b.c0 = thin(c.hot, .5f); b.c1 = gone(c.hot); b.glow = 0; b.size = .5f * h; b.grow = 2.4f; b.life = 1.5f; b.v0 = .5f; b.v1 = 2; b.cone = 1; b.drag = 1.5f; b.wind = .7f; b.flags = kLit; along(2, 34, b, .1f, -.3f, kUp * .7f - d); }
	if (f.every(q.acc[3], 7, dt)) f.decal(f.onGround(p - d * .4f + s * (f.rng.range(-.4f, .4f) * width)), f.rng.range(.8f, 1.5f) * h, 3, thin(mix(c.main, c.cold, .55f), .62f), c.hot, Paint::Puddle, f.rng.range(0, kTau), .7f);
	if (f.every(q.acc[4], 4, dt)) f.push(p + d * h, width, .7f * on);
}

void pillar(FxKit& f, V3 p, const Pal& c, float s) {
	const V3 at = f.onGround(p); f.decal(at, 2.6f * s, 2.6f, c.main, c.hot, Paint::Runes, f.rng.range(0, kTau), 1.7f).flags &= ~uint32_t(kStay); Burst g = threads(c, s); g.size = .22f * s; g.glow = 1.6f; f.pull(at + kUp * (.9f * s), 3.2f * s, 22, .30f, g); f.blink(at + kUp, c.main, 7 * s, 1.4f, .5f);
	f.after(.26f, [=](FxKit& k) { const V3 top = at + kUp * (15 * s); k.column(at, 15 * s, .95f * s, 1.25f, c.main, 2.4f); k.beam(top, at, .34f * s, .7f, c.hot, 3.4f, Paint::BeamHot).arg[0] = .07f; k.flare(at + kUp * (.6f * s), 2.9f * s, .2f, c.hot, 3.8f); k.warp(at + kUp * s, .6f * s, 4.6f * s, .5f, .9f);
		k.ring(at + kUp * .12f, kUp, .7f * s, 5.2f * s, 1.3f * s, .6f, c.main, 2); k.dome(at, .8f * s, 3.4f * s, .5f, c.main, 1.2f, Paint::Shield); k.push(at, 11 * s); k.kick(.4f, {0, 0, -1}, 2.5f); k.stop(.05f); k.flash(c.hot, .10f); Burst b = streaks(c, s); b.cone = 1.45f; b.floor = at.z + .02f; k.burst(at + kUp * .3f, kUp, 36, b); k.dust(at, 1.7f * s, 14); });
	f.after(.36f, [=](FxKit& k) { k.ring(at + kUp * .25f, kUp, .5f * s, 3.2f * s, .7f * s, .8f, c.cold, 1.4f, Paint::RingTear); Burst t = threads(c, s); t.v0 = 2 * s; t.v1 = 6.5f * s; t.cone = .16f; t.grav = -1.4f; t.radius = .9f * s; t.life = 1.8f; t.orbit = 1.6f; k.burst(at + kUp * .4f, kUp, 24, t); Burst m; m.look = Mote::Petal; m.c0 = c.hot; m.c1 = gone(c.main); m.glow = 1.1f; m.size = .06f * s; m.life = 2; m.v0 = 1.5f * s; m.v1 = 5 * s; m.cone = .5f; m.drag = 1.1f; m.grav = -.3f; m.spin = 3; m.orbit = 1.3f; m.curl = .5f; m.radius = 1.2f * s; k.burst(at + kUp * .5f, kUp, 30, m); });
	f.after(.75f, [=](FxKit& k) { Burst e = embers(c, s); e.radius = 1.3f * s; e.v1 = 2.2f * s; e.cone = .5f; e.life = 2; k.burst(at + kUp * .4f, kUp, 26, e); });
}

void portal(FxKit& f, V3 p, V3 n, float r, float open, float dt, FxFlow& q, const Pal& c) {
	const float was = q.acc[7]; q.age += dt; q.acc[7] = open; n = norm(n); const V3 x = norm(cross(n, kUp), V3{1, 0, 0}); if (open < .02f) return; const float k = 1 - (1 - open) * (1 - open), R = r * k;
	Shape& g = f.hold(Form::Plane, int(Paint::Portal), 0, p, R * 1.18f, .3f, c.main, 1.9f); g.d = n; g.u = x; g.c1 = rgba(c.cold); Shape& h = f.hold(Form::Card, int(Paint::Rays), 0, p - n * .15f, R * 1.9f, .3f, thin(c.main, .8f), .8f); h.d = kUp; if (!f.reduced) { Shape& w = f.hold(Form::Card, int(Paint::Warp), 0, p + n * .05f, R * 1.7f, .25f + .1f * std::sin(q.age * 2.1f), {1, 1, 1, 1}, .45f); w.flags = kWarpPass; }
	f.lamp(p + n * (.7f * r), c.main, r * 3.6f, 1.7f * k, 3); f.lamp(p - n * (.4f * r), c.cold, r * 2.4f, .9f * k, 1);
	if (f.every(q.acc[0], 26, dt)) { const float a = f.rng.range(0, kTau); const V3 e = x * std::cos(a) + kUp * std::sin(a); Spark s; s.p = p + e * (R * f.rng.range(1.25f, 1.9f)) + n * f.rng.range(.1f, .8f); s.v = p + e * (R * .25f); s.life = f.rng.range(.6f, 1.f); s.c0 = rgba(thin(c.hot, 1)); s.c1 = rgba(c.main); s.glow = 1.7f * f.light; s.size = .16f * r; s.grow = .4f; s.spin = f.rng.range(-2, 2); s.kind = uint32_t(Mote::Thread) | (f.rng.next() >> 9 & 255) << 16 | uint32_t(kPull) << 24; f.spark(s); }
	if (f.every(q.acc[1], 20, dt)) { const float a = f.rng.range(0, kTau); const V3 e = x * std::cos(a) + kUp * std::sin(a), t = kUp * std::cos(a) - x * std::sin(a); Burst b = embers(c, .8f); b.v0 = 1; b.v1 = 2.6f; b.cone = .3f; b.life = 1.2f; b.radius = .06f; f.burst(p + e * R, t + e * .3f, 1, b); }
	if (f.every(q.acc[2], 7, dt)) { const float a = f.rng.range(0, kTau); Burst m = murk(c, .7f * r); m.life = 1.4f; m.v0 = .1f; m.v1 = .5f; m.radius = .1f; f.burst(p + (x * std::cos(a) + kUp * std::sin(a)) * (R * 1.02f) - n * .1f, n, 1, m); }
	if (was < .06f && open >= .06f) { f.flare(p, 1.7f * r, .22f, c.hot, 3.4f); f.warp(p, .4f * r, 3.4f * r, .5f, 1); Shape& z = f.shape(Form::Ring, int(Paint::RingTear), 0, p, .3f * r, 2.6f * r, .7f, c.main, gone(c.cold), 2); z.d = n; z.u = x; z.w = r; f.kick(.2f, {}, 2); f.push(p, r * 4, .7f); }
}

void breakGuard(FxKit& f, V3 p, V3 dir, const Pal& c, float s) {
	const V3 d = norm(dir, V3{1, 0, 0}); f.shape(Form::Ball, int(Paint::Shield), 0, p, .95f * s, 1.25f * s, .16f, c.main, gone(c.hot), 2.2f); f.flare(p, 2.6f * s, .19f, c.hot, 4.4f); f.warp(p, .3f * s, 3.8f * s, .42f, 1.1f);
	Shape& a = f.shape(Form::Card, int(Paint::SlashWide), 0, p, 1.5f * s, 2.5f * s, .30f, c.hot, gone(c.main), 2); a.d = d; Shape& r = f.shape(Form::Card, int(Paint::RingInk), 0, p, .7f * s, 2.9f * s, .5f, c.main, gone(c.cold), 2.1f); r.d = kUp;
	for (int i = 0; i < 7; ++i) { const float w = kTau * (float(i) + f.rng.range(-.3f, .3f)) / 7; const V3 x = norm(cross(d, kUp), V3{0, 1, 0}), e = norm(x * std::cos(w) + kUp * std::sin(w) + d * f.rng.range(-.5f, .7f)); Shape& q = f.shape(Form::Beam, int(Paint::Needle), 0, p + e * (.35f * s), .20f * s, .03f * s, f.rng.range(.22f, .36f), i % 2 ? c.main : c.hot, gone(c.main), 2.6f); q.d = p + e * (s * f.rng.range(1.9f, 3.3f)); }
	f.debris(p, d + kUp * .5f, 20, 9 * s, .19f * s, c.main, FxKit::Crystal, c.hot, 1.2f); Burst b = streaks(c, s); b.cone = kPi; b.v1 = 17 * s; f.burst(p, d, 40, b, true); f.burst(p, d, 14, ink(c, 1.2f * s)); f.kick(.6f, d, 4); f.stop(.13f); f.flash(c.hot, .14f); f.push(p, 6 * s, .8f);
	f.after(.06f, [=](FxKit& k) { Burst t = threads(c, 1.2f * s); t.cone = kPi; t.v0 = 3 * s; t.v1 = 8 * s; t.life = 1.3f; k.burst(p, d, 22, t, true); Shape& z = k.shape(Form::Card, int(Paint::RingTear), 0, p, .6f * s, 3.7f * s, .65f, c.cold, gone(c.main), 1.5f); z.d = kUp; });
	f.after(.20f, [=](FxKit& k) { Burst g; g.look = Mote::Star; g.c0 = c.hot; g.c1 = gone(c.main); g.glow = 2.4f; g.size = .13f * s; g.life = .9f; g.v0 = .3f; g.v1 = 1.4f * s; g.radius = 1.3f * s; k.burst(p, kUp, 12, g); });
}

void death(FxKit& f, V3 foot, float height, const Pal& c) {
	const V3 at = f.onGround(foot), mid = at + kUp * (height * .5f); const float s = height / 1.9f; Burst g = threads(c, s); g.size = .24f * s; f.pull(mid, 2.4f * s, 24, .42f, g); f.decal(at, 1.9f * s, 5.5f, c.dark, c.cold, Paint::WebPattern, f.rng.range(0, kTau), 1.2f);
	for (int i = 0; i < 6; ++i) f.after(.05f * float(i), [=](FxKit& k) { Burst m = murk(c, s); m.radius = .35f * s; m.v0 = .1f; m.v1 = .7f * s; m.life = 1.3f; m.c0.a = .95f; k.burst(at + kUp * (height * (.15f + .15f * float(i))), kUp, 3, m, true); Burst e = ink(c, s); e.v0 = .5f; e.v1 = 2.2f * s; e.life = .9f; e.grav = 6; e.floor = at.z + .01f; k.burst(at + kUp * (height * (1 - .13f * float(i))), kUp, 6, e); });
	f.after(.40f, [=](FxKit& k) { // die Gestalt reisst auf
		k.flare(mid, 1.9f * s, .22f, c.hot, 3.6f); k.warp(mid, .3f * s, 3.2f * s, .5f, 1); k.rays(mid, 2.6f * s, .9f, c.main, 1.6f); k.ring(at + kUp * .1f, kUp, .4f * s, 3.6f * s, 1.0f * s, .7f, c.main, 1.6f, Paint::RingTear); k.push(at, 6 * s, .7f); k.kick(.3f, {}, 2); k.stop(.06f);
		Burst t = threads(c, s); t.v0 = 1.2f * s; t.v1 = 5 * s; t.cone = .7f; t.grav = -1.8f; t.life = 2.2f; t.orbit = 1.8f; t.radius = .5f * s; k.burst(mid, kUp, 34, t, true); Burst a; a.look = Mote::Ash; a.c0 = c.dark; a.c1 = gone(c.dark); a.glow = 0; a.size = .06f * s; a.sizeVar = .7f; a.life = 2.6f; a.v0 = .6f * s; a.v1 = 3 * s; a.cone = 1.4f; a.drag = 1.7f; a.grav = .5f; a.spin = 3; a.curl = .7f; a.wind = 1; a.radius = .7f * s; a.flags = kLit; k.burst(mid, kUp, 44, a); });
	f.after(.55f, [=](FxKit& k) { // das Licht steigt an einem Faden davon
		struct Rise { static void go(FxKit& w, V3 o, float h, float z, float t, Pal q, std::vector<V3> path) { const float u = t / 2.f; if (u >= 1) return; const float e = u * u * (3 - 2 * u); const V3 at_ = o + kUp * (h * (.5f + 2.6f * e)) + V3{std::cos(t * 4.2f), std::sin(t * 4.2f), 0} * (.38f * z * std::sin(kPi * u)); path.push_back(at_); if (path.size() > 44) path.erase(path.begin()); const float a = std::min(1.f, 4 * (1 - u)); w.band(path, .10f * z, thin(q.hot, a), thin(q.main, 0), 2, Paint::BeamWeave); Shape& s1 = w.hold(Form::Card, int(Paint::Star), 0, at_, .62f * z, .3f, thin(q.hot, a), 2.6f); s1.d = kUp; w.hold(Form::Card, int(Paint::Glow), 0, at_, .8f * z, .1f, thin(q.main, a), 1.5f); w.lamp(at_, q.main, 5 * z, 1.4f * a, 2); const double c1 = w.st.clock; w.after(0, [=](FxKit& v) { go(v, o, h, z, t + std::max(1e-3f, float(v.st.clock - c1)), q, path); }); } };
		Rise::go(k, at, height, s, 0, c, {}); });
}
} // namespace recipe
} // namespace aether
