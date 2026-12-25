// Vorbild fuer einen Effekt: gestaffelt ueber FxKit, jede Phase zu ihrer Zeit
#include "tools/studio.h"

SCENE(einschlag, "Ein Einschlag am Boden: Ansage, Schlag, Trümmer, Nachglut") {
	s.floor(Floor::Stone); s.light(17.5f); s.orbit({0, 0, 1.1f}, 11, 25, 14, 50); s.times({.5f, .82f, .9f, 1.f, 1.2f, 1.6f, 2.2f, 3.2f});
	const Pal pal{hex(0xffb45a), hex(0xfff0c8), hex(0x5a7fd8), hex(0x2a2430)}; const V3 up{0, 0, 1}, p = s.at({});
	s.play([&](StageCtx& c, float t) {
		FxKit& fx = c.fx; if (t < .8f) { SignDraw z; z.p = p + V3{0, 0, .04f}; z.form = uint8_t(SignForm::Disc); z.r1 = 3.4f; z.fill = t / .8f; z.c = rgba(hex(0xffa040)); c.st.signs.push_back(z); }
		if (s.hit(.05f)) { Burst b; b.look = Mote::Streak; b.c0 = pal.main; b.c1 = pal.hot; b.glow = 2; b.size = .05f; b.stretch = .04f; b.orbit = 2.4f; fx.pull(p + V3{0, 0, 2.2f}, 3.2f, 90, .7f, b); }
		if (s.hit(.8f)) {
			fx.beam(p + V3{0, 0, 14}, p, .9f, .28f, pal.hot, 5); fx.flare(p + V3{0, 0, .6f}, 3.4f, .22f, pal.hot, 4); fx.warp(p + V3{0, 0, .8f}, 1, 6, .4f); fx.kick(.7f, {0, 0, -1}, 4); fx.stop(.08f); fx.push(p, 12, 1.2f); fx.flash(pal.hot, .35f);
			fx.after(.03f, [=](FxKit& f) { f.ring(p + V3{0, 0, .12f}, up, .6f, 6.5f, .7f, .5f, pal.main, 2.4f); f.wall(p, .8f, 5, 1.4f, .55f, pal.main); f.cracks(p, 3.6f, 3.5f, pal.main); f.slabs(p, 16, 2.6f, 5); f.dust(p, 2.4f, 26); });
			fx.after(.06f, [=](FxKit& f) { Burst b; b.look = Mote::Ember; b.c0 = pal.hot; b.c1 = pal.main; b.glow = 3; b.size = .07f; b.v0 = 4; b.v1 = 12; b.cone = 1.1f; b.grav = 9; b.drag = .8f; b.life = 1.2f; b.stretch = .03f; b.floor = p.z + .02f; f.burst(p + V3{0, 0, .2f}, up, 120, b); });
			fx.after(.18f, [=](FxKit& f) { f.smoke(p + V3{0, 0, .4f}, 18, 1.8f, 1.6f, .9f, 2.2f, {pal.dark.r, pal.dark.g, pal.dark.b, .5f}); });
		}
	});
}
