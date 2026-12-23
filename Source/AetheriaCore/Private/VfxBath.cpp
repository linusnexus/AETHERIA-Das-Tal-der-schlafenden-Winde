// Warmbad: Dampf ueber dem Becken und aus der Dampfhaube, Tropfen am Strahl, Ringe um Fuesse, ein letzter Hauch um Durchgewaermte.
#include "Aether/Bath.h"
#include "Aether/Game.h"
#include "Aether/Layout.h"
#include "Aether/Show.h"

namespace aether {
using namespace layout;
void Vfx::steam(const Game& g, V3 cam, float dt, float D) {
	const V3 up{0, 0, 1}; const float day = .30f + .70f * g.sun(); auto fade = [](Col c, float a) { c.a = a; return c; };
	if (g.f.has("a.kacheln") && g.f.has("trocknung") && dist(cam, kPott) < 120 && every(16, 1.6f * std::sqrt(D), dt)) { Particle& q = add(Fx::Puff, kPott + V3{-1.22f, 1.28f, kPottF1 + 4.95f}, {rng.range(-.08f, .08f), rng.range(-.08f, .08f), rng.range(.7f, 1.1f)}, rng.range(3.5f, 5.5f), .10f, fade(hex(0xc9c6c8), .34f)); q.grow = .20f; q.drag = .35f; q.wind = .42f; q.spin = rng.range(-.25f, .25f); }
	if (!g.f.has("a.badehaus") || dist(cam, kBath) > 130) return; const float hot = smooth(0, 3, g.f.get("bad.warm")), near = 1 - smooth(9, 16, dist(cam, kBath)); const V3 sp = bathSpout(), c = kBath + V3{(kPoolX0 + kPoolX1) * .5f, 0, -kPoolLow}; const float hx = (kPoolX1 - kPoolX0) * .5f - .12f, hy = (kPoolY1 - kPoolY0) * .5f - .12f;
	if (hot > .05f && every(17, 2.4f * hot * std::sqrt(D), dt)) { Particle& q = add(Fx::Puff, kBath + V3{rng.range(-.7f, .7f), rng.range(-.2f, .2f), 6.1f}, {rng.range(-.12f, .12f), rng.range(-.12f, .12f), rng.range(.5f, .9f)}, rng.range(3.5f, 6), .20f, fade(mix(hex(0x8f98ac), hex(0xf1efec), day), .30f * hot)); q.grow = .30f; q.drag = .3f; q.wind = .40f; q.spin = rng.range(-.2f, .2f); q.grav = -.04f; }
	if (near < .05f) return;
	if (every(18, 8.f * hot * near * D, dt)) { // feine Schwaden steigen aus der Flaeche und loesen sich unter dem Gebaelk auf
		Particle& q = add(Fx::Puff, c + V3{rng.range(-hx, hx), rng.range(-hy, hy), .06f}, {rng.range(-.05f, .05f), rng.range(-.05f, .05f), rng.range(.16f, .34f)}, rng.range(3.5f, 6), rng.range(.16f, .30f), fade(mix(hex(0xc9b9a4), hex(0xe9efee), day), rng.range(.07f, .13f) * hot)); q.grow = .11f; q.drag = .12f; q.wind = 0; q.spin = rng.range(-.15f, .15f); q.grav = -.012f; }
	if (every(19, 9.f * near * D, dt)) { const V3 at{sp.x - .16f, sp.y, c.z}; drops(at + V3{rng.range(-.04f, .04f), rng.range(-.04f, .04f), .02f}, {rng.range(-.5f, .3f), 0, rng.range(.5f, 1.1f)}, 1, .35f, .014f); if (rng.f() < .45f) ring(at + V3{rng.range(-.08f, .08f), rng.range(-.08f, .08f), .014f}, up, .06f, rng.range(.35f, .8f), .016f, 1.1f, hex(0xeef6f4, .30f)); }
	for (const Player& p : g.players) if (p.used && p.m.mode == Move::Sit && p.m.seatWade && rng.f() < dt * .8f) ring(V3{p.m.p.x, p.m.p.y, c.z + .014f} + yawDir(p.m.seatYaw) * .40f, up, .08f, .55f, .014f, 1.6f, hex(0xeef6f4, .28f));
	for (const Npc& q : g.npcs) if (q.act == Act::Soak && q.seated && rng.f() < dt * .5f) ring(V3{q.m.p.x, q.m.p.y, c.z + .014f} + yawDir(q.yaw) * .40f, up, .08f, .5f, .014f, 1.6f, hex(0xeef6f4, .26f));
}
} // namespace aether
