// Buehne der Boss-Waffen: eigene Klingenspur, eigener Treffer und die Signatur jeder Waffe. Regeln: Relics.cpp, Gestalt: RelicBody.cpp.
// Jede Waffe hat drei Stuecke: klinge (Spur und was von ihr abfaellt), treffer (Akzent am Getroffenen), und die Signatur in drei Zeiten: los (Ansage), feld/schuss (laeuft), schluss (Hoehepunkt und Nachhall).
// Unreal kennt die Buehne nicht: dort zeigen die Boss-Waffen vorerst die Effekte ihrer Waffenart in den eigenen Farben (VfxArms.cpp).
#include "Aether/Arms.h"
#include "Aether/FxRecipes.h"
#include "Aether/Game.h"
#include "Aether/Items.h"
#include "Aether/Show.h"
#include <map>

namespace aether {
namespace {
const V3 kUp{0, 0, 1};
Col al(Col c, float a) { c.a = a; return c; }
V3 level(V3 d) { return norm(V3{d.x, d.y, 0}, V3{1, 0, 0}); }
V3 side(V3 d) { return {-d.y, d.x, 0}; }
V3 ringAt(V3 c, float a, float r) { return c + V3{std::cos(a), std::sin(a), 0} * r; }
Pal palOf(Relik r) { const RelicDef& d = relicDefs()[size_t(r)]; return {hex(d.c[0]), hex(d.c[1]), hex(d.c[2]), hex(d.c[3])}; }
Burst mote(Mote look, Col c0, Col c1, float glow, float size, float life, float v0, float v1) { Burst b; b.look = look; b.c0 = c0; b.c1 = c1; b.glow = glow; b.size = size; b.life = life; b.v0 = v0; b.v1 = v1; b.wind = .2f; return b; }
Shape& holdRing(FxKit& F, V3 p, float r, float w, float age, Col c, float glow, Paint k) { Shape& q = F.hold(Form::Ring, int(k), 0, p, r, age, c, glow); q.d = kUp; q.u = {1, 0, 0}; q.w = w; return q; }
Shape& holdBeam(FxKit& F, V3 a, V3 b, float w, float age, Col c, float glow, Paint k) { Shape& q = F.hold(Form::Beam, int(k), 0, a, w, age, c, glow); q.d = b; q.w = w; return q; }
std::shared_ptr<const PropMesh> pieceMesh(Relik r, const char* id) { auto p = std::make_shared<PropMesh>(); p->id = id; Geo g; Kit k(g, {}, 5); relicGeo(k, r, 2); p->lod.push_back(std::move(g)); p->upTo.push_back(1e9f); p->bound(); return p; }

struct Hand { FxTrail tr[2]; float acc[4] = {}, hot = 0; };                                                      // je Spieler
struct Seen { float acc[4] = {}, roll = 0; FxFlow flow; FxTrail wake; V3 dir; bool used = false, born = false, back = false; }; // je Feld oder Geschoss einer Signatur
struct Ctx { StageCtx& X; FxKit& F; Pal P; };

// ================================================================== Laeuferstein (Mahlgast): Mehl und Korn, schwer und stumpf
namespace mahl {
const Col kFlour = hex(0xefe6cf), kGrain = hex(0xe8b45a);
Burst flour(float s) { Burst b = mote(Mote::Dust, al(kFlour, .40f), al(kFlour, 0), .32f, .20f * s, 1.1f, .4f, 1.8f); b.grow = 2.3f; b.drag = 2.6f; b.grav = -.25f; b.spin = .7f; b.radius = .12f * s; b.wind = .6f; return b; } // leuchtet schwach, damit Mehl auch nachts warm bleibt
Burst grain(float s) { Burst b = mote(Mote::Pollen, kGrain, al(kGrain, .0f), 1.5f, .030f * s, .9f, 2.f, 6.f); b.grav = 9; b.drag = 1.2f; b.cone = 1.1f; b.stretch = .012f; b.wind = 0; return b; }
void klinge(Ctx& c, Hand& H, V3 a, V3 b, bool sw, float dt) {
	FxKit& F = c.F; H.tr[0].span = .22f; if (H.hot > 0) { H.tr[0].draw(F, al(kFlour, .50f * H.hot), al(c.P.cold, 0), .7f, Paint::DustWall); H.tr[0].draw(F, al(c.P.main, .8f * H.hot), al(c.P.main, 0), 1.7f, Paint::SlashInk); }
	if (sw) { for (int i = 0; i < 3 && F.every(H.acc[0], 38, dt); ++i) F.burst(mix(a, b, .7f), kUp, 1, flour(1)); for (int i = 0; i < 4 && F.every(H.acc[1], 70, dt); ++i) F.burst(b, -kUp, 1, grain(1)); }
	else if (F.every(H.acc[2], 7, dt)) { Burst g = grain(.8f); g.v0 = .1f; g.v1 = .5f; g.life = .7f; F.burst(mix(a, b, .62f), -kUp, 1, g); } // Mehl rieselt aus der Schaerfe
}
void treffer(Ctx& c, V3 p, V3 d, float s) {
	FxKit& F = c.F; F.burst(p, kUp * .6f - d * .3f, int(9 * s), flour(1.3f * s)); F.burst(p, kUp - d * .5f, int(18 * s), grain(1.2f)); F.ring(p, d, .15f, 1.15f * s, .34f, .26f, al(kFlour, .8f), .9f, Paint::RingTear);
	F.arc(p, d, kUp, 2.6f, .25f, .85f * s, .30f, .22f, c.P.main, 1.6f, Paint::SlashInk).spin = 9; F.blink(p, c.P.main, 4, 1.4f, .18f);
	const V3 g = F.onGround(p); F.after(.14f, [=](FxKit& k) { k.decal(g, .95f * s, 3.2f, al(kFlour, .42f), al(kFlour, 0), Paint::Scorch, k.rng.range(0, kTau), .5f); }); // Mehl setzt sich
}
void los(Ctx& c, const ArmCue& q) { FxKit& F = c.F; F.flare(q.p, 1.5f, .14f, c.P.hot); F.ring(q.p, q.d, .2f, 1.8f, .5f, .3f, al(kFlour, .8f), 1.f, Paint::RingTear); F.burst(q.p, q.d + kUp * .4f, 14, flour(1.4f)); F.play("hueter.rollt", q.p, .8f, 1.25f); }
void feld(Ctx& c, const ArmField& f, Seen& S, float dt) {
	FxKit& F = c.F; if (f.part != 0 || f.wait > 0) return; static const auto M = pieceMesh(Relik::Mahlgast, "relikt.mahlstein"); const float R = 1.5f, k = R / .172f; const V3 d = level(f.v), s = side(d);
	if (!S.born) { S.born = true; F.dust(f.p, 1.8f, 16, kFlour); F.cracks(f.p, 1.6f, 3, c.P.main, yawOf(d)); F.kick(.25f, -kUp); }
	S.roll += len(f.v) * dt / R; const float wob = .05f * std::sin(S.roll * 1.7f); c.X.st.put(M, Xf{f.p + kUp * (R + .04f + .05f * std::fabs(std::sin(S.roll * 2))), qYaw(yawOf(d)) * Quat::axis({1, 0, 0}, wob) * Quat::axis({0, 1, 0}, S.roll)}, {}, 0x4d310000u + f.id, {k, k, k});
	F.lamp(f.p + kUp * 1.2f, c.P.main, 8, 1.6f); S.wake.span = .55f; S.wake.add(f.p - s * 1.15f + kUp * .05f, f.p + s * 1.15f + kUp * .05f, c.X.st.clock); S.wake.draw(F, al(kFlour, .55f), al(kFlour, 0), .6f, Paint::DustWall);
	for (int i = 0; i < 4 && F.every(S.acc[0], 60, dt); ++i) F.burst(f.p + s * F.rng.range(-.5f, .5f) + kUp * .2f, kUp * .5f - d, 1, flour(2.2f)); for (int i = 0; i < 6 && F.every(S.acc[1], 150, dt); ++i) { Burst g = grain(1.5f); g.v0 = 4; g.v1 = 10; g.floor = f.p.z + .02f; F.burst(f.p + s * F.rng.range(-.5f, .5f) + kUp * .1f, kUp + s * F.rng.range(-1.2f, 1.2f) - d * .3f, 1, g); }
	if (F.every(S.acc[2], 6.5f, dt)) { F.decal(f.p - d * .4f, 1.25f, 4.5f, al(hex(0x4a3c2a), .38f), al(kFlour, .45f), Paint::Scorch, yawOf(d), .6f); F.push(f.p, 6, .7f); F.kick(.10f); F.ring(f.p + kUp * .1f, kUp, .6f, 2.6f, .5f, .3f, al(kFlour, .5f), .8f, Paint::RingSoft); F.play("hueter.mahlen", f.p, .5f, 1.2f); }
}
void beruehrt(Ctx& c, const ArmCue& q) { c.F.burst(q.p, kUp, 5, flour(1.2f)); c.F.burst(q.p, kUp, 10, grain(1.2f)); }
void schluss(Ctx& c, const ArmCue& q) {
	FxKit& F = c.F; if (q.part != 1) return; const V3 p = F.onGround(q.p), d = level(q.d); Pal P = c.P; P.cold = kFlour; recipe::impact(F, p, d, P, 1.15f);
	F.wall(p, .8f, 4.2f, 2.2f, .55f, al(kFlour, .6f), .8f); F.debris(p + kUp * .8f, kUp + d * .3f, 12, 8, .42f, hex(0x8f8877), FxKit::Rock, kGrain, .5f); Burst g = grain(2); g.v0 = 6; g.v1 = 14; g.life = 1.5f; g.cone = .7f; g.floor = p.z + .02f; F.burst(p + kUp * .4f, kUp, 90, g);
	F.play("hueter.einschlag", p, 1, .9f); F.after(.3f, [=](FxKit& k) { Burst m = flour(6); m.life = 2.8f; m.radius = 2.2f; m.v1 = 1.2f; k.burst(p + kUp * .5f, kUp, 12, m); k.decal(p, 3.3f, 6, al(kFlour, .45f), al(kFlour, 0), Paint::Scorch, 0, .5f); });
}
} // namespace mahl

// ================================================================== Laternenzaehne (Glimmrachen): Meerleuchten, das nachglimmt, und ein Rachen, der zuschnappt
namespace glimm {
const Col kIvory = hex(0xf2ead0);
Burst bubble(Col c, float s) { Burst b = mote(Mote::Bubble, al(c, .9f), al(c, 0), 1.4f, .045f * s, 1.3f, .2f, .9f); b.sizeVar = .7f; b.grav = -1.6f; b.drag = 1.5f; b.curl = .25f; b.radius = .15f * s; return b; }
Burst plankton(const Pal& P, float s) { Burst b = mote(Mote::Pollen, P.hot, al(P.main, 0), 3, .028f * s, 1.8f, .1f, .7f); b.curl = .5f; b.drag = 1; b.grav = -.2f; b.radius = .3f * s; b.lifeVar = .6f; return b; }
void klinge(Ctx& c, Hand& H, V3 a, V3 b, V3 a2, V3 b2, bool sw, float dt, V3 lantern) {
	FxKit& F = c.F; for (int i = 0; i < 2; ++i) { H.tr[i].span = .34f; if (H.hot > 0) { H.tr[i].draw(F, al(c.P.hot, H.hot), al(c.P.cold, 0), 2.8f, Paint::Needle); H.tr[i].draw(F, al(c.P.main, .45f * H.hot), al(c.P.cold, 0), 1.3f, Paint::Slash); } }
	F.lamp(lantern, c.P.main, 4.5f, .9f + .25f * std::sin(c.X.st.now() * 3.1f)); F.hold(Form::Card, int(Paint::Glow), 0, lantern, .34f, .3f, al(c.P.main, .7f), 2.2f);
	if (sw) { for (int i = 0; i < 3 && F.every(H.acc[0], 44, dt); ++i) F.burst(i % 2 ? b : b2, kUp, 1, bubble(c.P.main, 1)); }
	else if (F.every(H.acc[2], 3.5f, dt)) F.burst(lantern, kUp, 1, plankton(c.P, .6f)); (void)a; (void)a2;
}
void treffer(Ctx& c, V3 p, V3 d, float s) {
	FxKit& F = c.F; for (float u : {1.f, -1.f}) F.arc(p, d, kUp * u, .95f, 1.0f * s, .22f * s, .55f * s, .2f, kIvory, 2.4f, Paint::Claw); // zwei Kiefer schliessen sich
	F.flare(p, .8f * s, .1f, c.P.hot, 3); F.burst(p, kUp, int(8 * s), bubble(c.P.main, 1.2f)); F.blink(p, c.P.main, 5, 2, .25f); F.after(.2f, [=, P = c.P](FxKit& k) { k.burst(p, kUp, 5, plankton(P, 1)); });
}
V3 lure(const ArmField& f, float t) { return f.p + kUp * (2.5f + .16f * std::sin(t * 2.7f)) + V3{std::sin(t * 1.9f), std::cos(t * 1.3f), 0} * .14f; }
void los(Ctx& c, const ArmCue& q) { c.F.flare(q.p, 1.3f, .16f, c.P.hot); c.F.burst(q.p, q.d, 10, bubble(c.P.main, 1.3f)); c.F.play("kraft.wasser", q.p, .8f, .8f); }
void biss(Ctx& c, V3 p, float s, bool zweit) {
	FxKit& F = c.F; const V3 n = level(c.X.eye - p), hub = p + kUp * (1.5f * s);
	for (float u : {1.f, -1.f}) { F.arc(hub, n, kUp * u, 1.25f, 4.4f * s, 1.0f * s, 1.9f * s, .24f, kIvory, 2.6f, Paint::Claw); F.arc(hub, n, kUp * u, 1.3f, 4.8f * s, 1.3f * s, .5f * s, .28f, al(c.P.dark, .9f), .2f, Paint::SlashInk); }
	F.spikes(p, kUp, zweit ? 9 : 13, 2.1f * s, 3.3f * s, .6f, kIvory, FxKit::Bone, c.P.main, .7f); F.flare(hub, 3.2f * s, .14f, c.P.hot, 3.4f); F.ring(p + kUp * .1f, kUp, .6f, 5.4f * s, 1.3f, .45f, c.P.main, 1.7f, Paint::Shockwave); F.warp(hub, .5f, 4.5f * s, .4f, .8f);
	Burst w = mote(Mote::Drop, c.P.hot, al(c.P.main, 0), 1.6f, .05f, .9f, 4, 11); w.grav = 10; w.cone = 1.0f; w.stretch = .03f; w.floor = p.z; F.burst(p + kUp * .3f, kUp, 46, w); F.burst(hub, kUp, 26, bubble(c.P.main, 1.8f));
	F.push(p, 9); F.kick(zweit ? .6f : .45f, -kUp, 2); F.stop(.06f); F.flash(c.P.main, .06f); F.play("hueter.platzt", p, 1, zweit ? .8f : 1.1f);
	if (zweit) { Burst ink = mote(Mote::Ink, c.P.dark, al(c.P.dark, 0), 0, .32f, 1.4f, 1, 5); ink.grow = 2.4f; ink.grav = -.6f; ink.drag = 2; ink.radius = 1.2f; F.burst(p + kUp * .6f, kUp, 22, ink); F.cracks(p, 2.6f, 4, c.P.main); F.after(.25f, [=, P = c.P](FxKit& k) { k.burst(p + kUp * 1.2f, kUp, 40, plankton(P, 5)); }); }
}
void feld(Ctx& c, const ArmField& f, Seen& S, float dt) {
	FxKit& F = c.F; const float t = c.X.st.now();
	if (f.part == 0 && f.wait <= 0) { const V3 L = lure(f, t); const float on = sat(f.t * 6) * sat((f.life - f.t) * 9);
		if (!S.born) { S.born = true; F.decal(f.p, 5.0f, 2.6f, al(c.P.dark, .86f), al(c.P.main, .55f), Paint::Puddle, 0, .7f); F.ring(f.p + kUp * .1f, kUp, .4f, 4.6f, .5f, .35f, c.P.main, 1.5f, Paint::RingInk); }
		F.hold(Form::Card, int(Paint::Glow), 0, L, 2.6f * on, .3f, al(c.P.main, .8f), 2.6f); F.hold(Form::Card, int(Paint::Star), 0, L, 1.3f * on, .3f, c.P.hot, 3.4f); F.lamp(L, c.P.main, 13, 2.6f * on); F.lamp(f.p + kUp * .4f, c.P.cold, 7, 1.2f * on);
		std::vector<V3> stalk; for (int i = 0; i <= 8; ++i) { const float u = float(i) / 8; stalk.push_back(L + kUp * (5.5f * (1 - u)) + V3{std::sin(t * 1.1f + u * 3), std::cos(t * .9f + u * 2), 0} * (.5f * (1 - u))); } F.band(stalk, .09f, al(c.P.main, .9f), al(c.P.dark, 0), 1.8f, Paint::Needle); // die Angel kommt aus dem Dunkel
		if (F.every(S.acc[0], 3.4f, dt)) { F.ring(f.p + kUp * .08f, kUp, 4.6f, .7f, .55f, .42f, al(c.P.main, .75f), 1.5f, Paint::RingSoft); F.pull(L, 4.2f, 10, .42f, plankton(c.P, 1.2f)); } // der Sog
		for (int i = 0; i < 3 && F.every(S.acc[1], 26, dt); ++i) F.burst(ringAt(f.p, F.rng.range(0, kTau), F.rng.range(.3f, 4.4f)), kUp, 1, bubble(c.P.main, 1.3f)); }
	if (f.part == 1 && f.wait > 0 && f.wait < .3f) holdRing(F, f.p + kUp * .1f, 3.2f * (.4f + 2 * f.wait), .3f, .3f, al(c.P.hot, .8f), 1.6f, Paint::RingInk); // der Rachen holt nochmals aus
}
void beruehrt(Ctx& c, const ArmCue& q) { c.F.burst(q.p, kUp, 4, bubble(c.P.main, 1)); }
void schluss(Ctx& c, const ArmCue& q) { biss(c, c.F.onGround(q.p), q.part ? .82f : 1.f, q.part != 0); if (!q.part) c.F.blink(q.p + kUp * 2.5f, c.P.hot, 16, 5, .25f); }
} // namespace glimm

// ================================================================== Gezeitendorn (Thalassa): Wasser, das mitgeht und zurueckkommt
namespace flut {
Burst drop(const Pal& P, float s) { Burst b = mote(Mote::Drop, P.hot, al(P.main, .2f), 1.2f, .045f * s, .8f, 2, 7); b.grav = 10; b.drag = .8f; b.cone = 1.0f; b.stretch = .03f; b.wind = 0; return b; }
Burst spray(const Pal& P, float s) { Burst b = mote(Mote::Spray, al(P.hot, .7f), al(P.main, 0), .6f, .3f * s, .7f, 1, 4); b.grow = 2; b.drag = 2.5f; b.grav = 2; b.radius = .2f * s; b.flags = kLit; return b; }
void klinge(Ctx& c, Hand& H, V3 a, V3 b, V3 v, bool sw, float dt) {
	FxKit& F = c.F; H.tr[0].span = .2f; if (H.hot > 0) { H.tr[0].draw(F, al(c.P.main, .85f * H.hot), al(c.P.cold, 0), 1.5f, Paint::Wave); H.tr[0].draw(F, al(c.P.hot, H.hot), al(c.P.main, 0), 2.6f, Paint::Needle); }
	if (sw) { for (int i = 0; i < 4 && F.every(H.acc[0], 80, dt); ++i) { Burst d = drop(c.P, 1); d.v0 = 1; d.v1 = 3; F.burst(mix(a, b, F.rng.range(.3f, 1)), norm(v + kUp * 2, kUp), 1, d); } }
	else if (F.every(H.acc[2], 2.4f, dt)) { Burst d = drop(c.P, .8f); d.v0 = 0; d.v1 = .2f; F.burst(b, -kUp, 1, d); } // er tropft
}
void treffer(Ctx& c, V3 p, V3 d, float s) {
	FxKit& F = c.F; F.shape(Form::Card, int(Paint::Splash), 0, p, .35f * s, 1.5f * s, .3f, c.P.hot, al(c.P.main, 0), 1.8f); F.burst(p, kUp - d * .4f, int(16 * s), drop(c.P, 1.2f)); F.burst(p, kUp, int(5 * s), spray(c.P, 1.2f)); F.ring(p, d, .2f, 1.2f * s, .25f, .28f, c.P.main, 1.6f, Paint::RingSoft);
	const V3 g = F.onGround(p); F.after(.18f, [=, P = c.P](FxKit& k) { k.decal(g, .9f * s, 3.5f, al(P.cold, .5f), al(P.main, .3f), Paint::Puddle, 0, .7f); });
}
void los(Ctx& c, const ArmCue& q) { FxKit& F = c.F; F.ring(q.p + q.d * .6f, q.d, .2f, 2.2f, .5f, .32f, c.P.main, 1.8f, Paint::RingSoft); F.burst(q.p, q.d + kUp * .3f, 26, drop(c.P, 1.4f)); F.flare(q.p + q.d, 1.2f, .12f, c.P.hot); F.play("kraft.wasser", q.p, 1, 1.f); }
void feld(Ctx& c, const ArmField& f, Seen& S, float dt) {
	FxKit& F = c.F; if (f.part != 0) return; const V3 d = level(f.v); if (!S.born) { S.born = true; S.dir = d; } const bool back = dot(d, S.dir) < 0;
	if (back && !S.back) { S.back = true; F.column(f.p, 6.5f, 1.8f, .55f, c.P.hot, 2.2f); Burst w = drop(c.P, 1.8f); w.v0 = 6; w.v1 = 14; w.cone = .6f; w.life = 1.4f; w.floor = f.p.z; F.burst(f.p + kUp * .5f, kUp, 70, w); F.ring(f.p + kUp * .1f, kUp, .6f, 5.5f, 1.2f, .5f, c.P.main, 1.7f, Paint::Shockwave); F.kick(.35f, S.dir, 2); F.play("hueter.platzt", f.p, .9f, 1.2f); } // die Flut bricht und kehrt um
	recipe::wave(F, f.p, d, 2 * f.r + (back ? 1.6f : .8f), back ? 1.7f : 3.0f, sat(f.t * 8), dt, S.flow, c.P); F.lamp(f.p + kUp * 1.5f, c.P.main, 10, 1.8f);
	for (int i = 0; i < 4 && F.every(S.acc[0], back ? 110 : 70, dt); ++i) F.burst(f.p + side(d) * F.rng.range(-f.r, f.r) + kUp * F.rng.range(.2f, back ? 1.2f : 2.4f), kUp * .6f + d * (back ? 1.5f : -.6f), 1, i % 2 ? spray(c.P, 1.6f) : drop(c.P, 1.3f));
	if (F.every(S.acc[1], 9, dt)) { F.decal(f.p - d * .8f, f.r * 1.05f, 4.5f, al(c.P.cold, .5f), al(c.P.main, .3f), Paint::Puddle, yawOf(d), .7f); F.push(f.p, 7, .8f); }
}
void beruehrt(Ctx& c, const ArmCue& q) { c.F.shape(Form::Card, int(Paint::Splash), 0, q.p, .3f, 1.1f, .25f, c.P.hot, al(c.P.main, 0), 1.6f); c.F.burst(q.p, kUp, 6, drop(c.P, 1)); }
void schluss(Ctx& c, const ArmCue& q) {
	FxKit& F = c.F; const V3 p = F.onGround(q.p); F.column(p, 7.5f, 1.7f, .7f, c.P.main, 2.3f); F.column(p, 5, .5f, .5f, c.P.hot, 3); F.ring(p + kUp * .1f, kUp, .5f, 4.6f, 1.2f, .5f, c.P.main, 1.8f, Paint::Shockwave); F.shape(Form::Card, int(Paint::Splash), 0, p + kUp * 1.2f, 1, 4.2f, .4f, c.P.hot, al(c.P.main, 0), 1.8f);
	Burst w = drop(c.P, 2); w.v0 = 7; w.v1 = 15; w.cone = .5f; w.life = 1.7f; w.floor = p.z; F.burst(p + kUp * .4f, kUp, 90, w); F.burst(p + kUp, kUp, 14, spray(c.P, 3)); F.decal(p, 3.0f, 6, al(c.P.cold, .55f), al(c.P.main, .35f), Paint::Puddle, 0, .8f);
	F.push(p, 10); F.kick(.5f, kUp, 2); F.stop(.05f); F.flash(c.P.hot, .05f); F.blink(p + kUp * 2, c.P.main, 14, 4, .4f); F.play("hueter.einschlag", p, .9f, 1.2f);
	F.after(.5f, [=, P = c.P](FxKit& k) { Burst r = drop(P, 1.2f); r.v0 = 0; r.v1 = 1; r.radius = 2.6f; r.life = 1.2f; r.floor = p.z; k.burst(p + kUp * 6, -kUp, 50, r); }); // es regnet nach
}
} // namespace flut

// ================================================================== Halmbrecher (Halmar): Wind im Gras, schnell und duenn
namespace halm {
const Col kStraw = hex(0xd6b866), kGreen = hex(0x9cbf52);
Burst straw(float s) { Burst b = mote(Mote::Straw, kStraw, al(kStraw, 0), .3f, .12f * s, 1.2f, 2, 7); b.spin = 5; b.drag = 1.6f; b.grav = 2.5f; b.cone = 1.0f; b.curl = .5f; b.wind = 1; b.flags = kLit; return b; }
Burst leaf(float s) { Burst b = straw(s); b.look = Mote::Leaf; b.c0 = kGreen; b.c1 = al(kGreen, 0); b.size = .09f * s; return b; }
void klinge(Ctx& c, Hand& H, V3 a, V3 b, V3 v, bool sw, float dt) {
	FxKit& F = c.F; H.tr[0].span = .13f; if (H.hot > 0) { H.tr[0].draw(F, al(c.P.hot, .9f * H.hot), al(c.P.cold, 0), 1.8f, Paint::WindLines); H.tr[0].draw(F, al(c.P.main, .8f * H.hot), al(c.P.main, 0), 2.4f, Paint::Needle); }
	if (sw) { for (int i = 0; i < 3 && F.every(H.acc[0], 42, dt); ++i) F.burst(mix(a, b, F.rng.range(.2f, 1)), norm(v, kUp), 1, i % 3 ? straw(.8f) : leaf(.8f)); }
	else if (F.every(H.acc[2], 1.6f, dt)) F.burst(a, kUp * .3f - level(b - a), 1, leaf(.6f));
}
void treffer(Ctx& c, V3 p, V3 d, float s) {
	FxKit& F = c.F; for (int i = 0; i < 3; ++i) F.arc(p - d * (.1f * float(i)), kUp + side(d) * (.4f * float(i - 1)), d, 1.0f, .3f, (1.0f + .3f * float(i)) * s, .16f, .18f + .04f * float(i), i == 1 ? c.P.hot : c.P.main, 2, Paint::WindLines);
	F.bolt(p + kUp * (1.7f * s) - d * .7f, p, .07f, .16f, c.P.cold, 2); F.burst(p, kUp - d * .3f, int(9 * s), straw(1)); F.burst(p, kUp, int(4 * s), leaf(1)); F.push(p, 5, .8f); F.blink(p, c.P.cold, 5, 2, .12f);
}
void los(Ctx& c, const ArmCue& q) {
	FxKit& F = c.F; const V3 d = level(q.d), a = F.onGround(q.p + d * 1.2f) + kUp * .35f, b = F.onGround(q.p + d * 11.4f) + kUp * .35f; F.beam(a, b, 1.9f, .5f, al(c.P.cold, .7f), 1.3f, Paint::WindLines).arg[0] = .25f; F.beam(a, b, .25f, .3f, c.P.hot, 2.4f, Paint::Needle).arg[0] = .2f;
	for (int i = 0; i < 4; ++i) F.after(.07f * float(i), [=](FxKit& k) { k.push(mix(a, b, float(i) / 3), 5, 1); }); F.burst(q.p, d + kUp * .3f, 12, straw(1.2f)); F.play("hueter.schwung", q.p, .9f, 1.4f);
}
void feld(Ctx& c, const ArmField& f, Seen&, float) { if (f.part == 2 && f.wait > 0) holdRing(c.F, f.p + kUp * .2f, 2.6f * (.5f + f.wait * 1.6f), .7f, .3f, al(c.P.cold, .6f), 1.3f, Paint::WindLines); }
void schluss(Ctx& c, const ArmCue& q) {
	FxKit& F = c.F; const V3 p = F.onGround(q.p), d = level(q.d);
	if (q.part < 2) { F.spikes(p, kUp + d * .3f, 6, 2.7f, .85f, .75f, mix(kStraw, kGreen, .4f), FxKit::Root, c.P.main, .8f); F.beam(p, p + kUp * 4.6f + d * 1.1f, .55f, .24f, c.P.hot, 2.6f, Paint::Needle).arg[0] = .3f; F.ring(p + kUp * .1f, kUp, .3f, 1.9f, .4f, .3f, c.P.main, 1.6f, Paint::RingTear);
		F.burst(p + kUp * .3f, kUp + d * .4f, 9, straw(1.3f)); F.burst(p + kUp * .3f, kUp, 4, leaf(1.2f)); F.dust(p, 1, 5); F.blink(p + kUp, c.P.main, 6, 2, .15f); if (q.part) F.bolt(p + kUp * 8 + d * 2 + side(d) * F.rng.range(-2, 2), p + kUp * .4f, .11f, .18f, c.P.cold, 2); F.play("hueter.stoss", p, .5f, 1.6f); return; }
	Pal S = c.P; S.main = c.P.cold; recipe::lightning(F, p, S, .85f); F.wall(p, .8f, 4.2f, 3.4f, .5f, al(c.P.cold, .5f), 1.1f); for (int i = 0; i < 3; ++i) F.ring(p + kUp * (.3f + .9f * float(i)), kUp, .5f, 3.8f - .6f * float(i), .7f, .4f + .06f * float(i), al(c.P.hot, .8f), 1.4f, Paint::WindLines);
	Burst w = straw(1.5f); w.orbit = 5; w.v0 = 3; w.v1 = 9; w.life = 2.2f; w.grav = .6f; w.radius = 1; F.burst(p + kUp * .5f, kUp, 46, w); Burst l = leaf(1.4f); l.orbit = -4; l.life = 2.4f; l.grav = .5f; l.radius = 1.4f; F.burst(p + kUp, kUp, 16, l); F.push(p, 13, 1.4f); F.kick(.5f, d, 2);
}
} // namespace halm

// ================================================================== Kronenbruch (Nyxar): Splitter einer Krone, violett mit Gold
namespace krone {
const Col kGold = hex(0xe2b44a);
Burst shard(const Pal& P, float s) { Burst b = mote(Mote::Shard, kGold, al(P.main, 0), 1.3f, .07f * s, .9f, 3, 9); b.spin = 7; b.grav = 7; b.drag = 1.2f; b.cone = 1.0f; b.flags = kLit; return b; }
Burst star(const Pal& P, float s) { Burst b = mote(Mote::Star, P.hot, al(P.main, 0), 3, .09f * s, .7f, .3f, 2); b.grav = -.8f; b.drag = 2; b.curl = .3f; return b; }
void klinge(Ctx& c, Hand& H, V3 a, V3 b, V3 v, bool sw, float dt) {
	FxKit& F = c.F; H.tr[0].span = .2f; if (H.hot > 0) { H.tr[0].draw(F, al(c.P.dark, .9f * H.hot), al(c.P.dark, 0), .2f, Paint::SlashWide); H.tr[0].draw(F, al(c.P.main, H.hot), al(c.P.cold, 0), 2.6f, Paint::SlashInk); }
	if (sw) { for (int i = 0; i < 3 && F.every(H.acc[0], 36, dt); ++i) { Burst s = shard(c.P, .8f); s.v0 = .5f; s.v1 = 2; F.burst(mix(a, b, F.rng.range(.2f, 1)), norm(v, kUp), 1, s); } }
	else if (F.every(H.acc[2], 2.2f, dt)) F.burst(mix(a, b, F.rng.f()), kUp, 1, star(c.P, .5f));
}
void treffer(Ctx& c, V3 p, V3 d, float s) {
	FxKit& F = c.F; const V3 q = norm(cross(d, kUp), side(d)) * .5f + kUp * .8f; F.beam(p - q * s, p + q * s, .7f * s, .3f, c.P.main, 2.4f, Paint::Rift); F.beam(p - q * (1.2f * s), p + q * (1.2f * s), .12f, .16f, c.P.hot, 3, Paint::Needle);
	F.burst(p, kUp - d * .5f, int(10 * s), shard(c.P, 1)); F.burst(p, kUp, int(3 * s), star(c.P, 1)); F.blink(p, c.P.main, 5, 2, .2f); F.after(.22f, [=, P = c.P](FxKit& k) { k.burst(p, kUp, 4, star(P, .8f)); });
}
void los(Ctx& c, const ArmCue& q) {
	FxKit& F = c.F; const V3 g = F.onGround(q.p - level(q.d) * .55f); F.decal(g, 7.1f, 2.3f, al(c.P.dark, .7f), al(c.P.main, .6f), Paint::Runes, yawOf(q.d), 1.2f); F.ring(g + kUp * .1f, kUp, .5f, 6.9f, .3f, .5f, kGold, 1.8f, Paint::RingInk);
	F.flare(q.p, 1.6f, .15f, c.P.hot); F.pull(g + kUp, 5, 26, .4f, star(c.P, 1)); F.play("ton.glocke", q.p, .9f, .6f);
}
void feld(Ctx& c, const ArmField& f, Seen& S, float dt) {
	FxKit& F = c.F; if (f.wait > 0) { if (f.part == 2 && F.every(S.acc[0], 30, dt)) F.burst(ringAt(f.p, F.rng.range(0, kTau), F.rng.range(6.5f, 9)) + kUp * F.rng.range(.5f, 3), kUp, 1, star(c.P, 1.2f)); return; }
	if (f.part == 0) { holdRing(F, f.p + kUp * .12f, f.r, 1.3f, sat(f.t / f.life) * .7f, c.P.main, 1.8f, Paint::Shockwave); F.lamp(f.p + kUp * 1.5f, c.P.main, 14, 2.4f);
		if (F.every(S.acc[0], 15, dt)) { const int n = 6 + int(f.r * 1.3f); const float a0 = F.rng.range(0, kTau); for (int i = 0; i < n; ++i) { const float a = a0 + kTau * float(i) / float(n); const V3 o{std::cos(a), std::sin(a), 0}; F.spikes(F.onGround(f.p + o * f.r), kUp + o * .5f, 1, 1.3f + .32f * f.r, .15f, 1.05f - f.t, mix(c.P.dark, c.P.main, .45f), FxKit::Crystal, i % 2 ? kGold : c.P.hot, 1.1f); } F.push(f.p, f.r + 2, .7f); F.kick(.12f); } } // der Kranz waechst nach aussen: aussen die hoechsten Zacken
	if (f.part == 2) { holdRing(F, f.p + kUp * .15f, f.r, .9f, .3f, kGold, 2, Paint::RingTear); for (int i = 0; i < 5 && F.every(S.acc[1], 140, dt); ++i) { const float a = F.rng.range(0, kTau); const V3 o{std::cos(a), std::sin(a), 0}; Burst s = shard(c.P, 1.3f); s.v0 = 9; s.v1 = 13; s.cone = .1f; s.grav = 0; s.life = .4f; s.stretch = .03f; F.burst(f.p + o * (f.r + 1) + kUp * F.rng.range(.3f, 2.2f), -o, 1, s); } }
}
void schuss(Ctx& c, const ArmShot& s) { FxKit& F = c.F; const V3 d = norm(s.v, kUp); holdBeam(F, s.p - d * 1.5f, s.p + d * .3f, .34f, .2f, c.P.main, 2.6f, Paint::Needle); F.hold(Form::Card, int(Paint::Star), 0, s.p, .55f, .3f, kGold, 3); F.lamp(s.p, c.P.main, 4, 1); }
void beruehrt(Ctx& c, const ArmCue& q) { c.F.burst(q.p, kUp, 6, shard(c.P, 1)); c.F.flare(q.p, .7f, .1f, c.P.hot); }
void schluss(Ctx& c, const ArmCue& q) {
	FxKit& F = c.F; const V3 p = F.onGround(q.p);
	if (q.part == 0) { F.ring(p + kUp * .15f, kUp, 6.5f, 9.8f, 1.1f, .4f, kGold, 2, Paint::Shockwave); for (int i = 0; i < 8; ++i) { const V3 o = ringAt({}, kTau * float(i) / 8 + .2f, 1); F.debris(p + o * 6.6f + kUp * .8f, o + kUp * .5f, 3, 9, .2f, mix(c.P.dark, c.P.main, .5f), FxKit::Crystal, kGold, 1); } F.flash(c.P.main, .05f); F.kick(.4f, {}, 2); F.play("krug.bruch", p, 1, .7f); return; }
	if (q.part != 3) return;
	F.column(p, 10, 2.4f, .55f, c.P.main, 2.4f); F.column(p, 7, .6f, .4f, c.P.hot, 3.2f); F.rays(p + kUp * 1.6f, 6, .45f, kGold, 1.8f); F.cracks(p, 3.6f, 5, c.P.main); F.dome(p, .6f, 3.4f, .3f, c.P.main, 1.2f, Paint::Shockwave); F.ring(p + kUp * .12f, kUp, .5f, 5.2f, 1.3f, .5f, kGold, 1.9f);
	for (int i = 0; i < 7; ++i) { const V3 o = ringAt({}, kTau * float(i) / 7, 1); F.spikes(p + o * .9f, kUp + o * .55f, 1, i % 2 ? 2.3f : 3.2f, .2f, 1.5f, mix(c.P.dark, c.P.main, .4f), FxKit::Crystal, kGold, 1.3f); } // die Krone steht noch einen Atemzug
	Burst s = shard(c.P, 1.6f); s.v0 = 5; s.v1 = 13; s.cone = .8f; s.life = 1.3f; s.floor = p.z; F.burst(p + kUp * .5f, kUp, 60, s); F.plates(p, 10, 2, 5, hex(0x4a4460), FxKit::Rock, c.P.main, .6f);
	F.push(p, 12, 1.3f); F.kick(.65f, -kUp, 3); F.stop(.07f); F.flash(c.P.hot, .08f); F.blink(p + kUp * 2, c.P.main, 18, 5, .5f); F.play("hueter.einschlag", p, 1, .8f); F.after(.3f, [=, P = c.P](FxKit& k) { Burst e = star(P, 1.4f); e.radius = 2.4f; e.life = 2.2f; e.v1 = 1.5f; k.burst(p + kUp * .4f, kUp, 40, e); });
}
} // namespace krone

// ================================================================== Sonnenrad (Aurelion): Strahlen, hell und warm
namespace sonne {
Burst glut(const Pal& P, float s) { Burst b = mote(Mote::Ember, P.hot, al(P.cold, 0), 2.8f, .034f * s, 1.3f, .5f, 2.4f); b.grav = -1.4f; b.drag = 1.4f; b.curl = .4f; b.lifeVar = .5f; b.radius = .2f * s; return b; }
void klinge(Ctx& c, Hand& H, V3 a, V3 b, V3 v, bool sw, float dt) {
	FxKit& F = c.F; H.tr[0].span = .2f; if (H.hot > 0) { H.tr[0].draw(F, al(c.P.main, .9f * H.hot), al(c.P.cold, 0), 2.2f, Paint::SlashWide); H.tr[0].draw(F, al(c.P.hot, H.hot), al(c.P.main, 0), 2.6f, Paint::Rays); }
	if (sw) { for (int i = 0; i < 3 && F.every(H.acc[0], 46, dt); ++i) F.burst(mix(a, b, F.rng.range(.3f, 1)), norm(v + kUp, kUp), 1, glut(c.P, 1)); F.lamp(b, c.P.main, 5, 1.2f); }
	else if (F.every(H.acc[2], 2.5f, dt)) F.burst(mix(a, b, .2f), kUp, 1, glut(c.P, .6f));
}
void treffer(Ctx& c, V3 p, V3 d, float s) { FxKit& F = c.F; F.rays(p, 1.9f * s, .3f, c.P.hot, 2); F.flare(p, 1.1f * s, .12f, c.P.hot, 3.2f); F.ring(p, d, .2f, 1.4f * s, .3f, .3f, c.P.main, 2, Paint::RingSoft); F.burst(p, kUp - d * .3f, int(12 * s), glut(c.P, 1.2f)); F.blink(p, c.P.main, 7, 3, .25f); }
void los(Ctx& c, const ArmCue& q) { FxKit& F = c.F; const V3 g = F.onGround(q.p - level(q.d) * .55f); F.flare(q.p, 2.6f, .18f, c.P.hot, 3.4f); F.rays(g + kUp * 1.2f, 7, .5f, c.P.main, 1.6f); F.ring(g + kUp * .1f, kUp, .5f, 7.2f, .7f, .45f, c.P.main, 1.8f, Paint::RingInk); F.flash(c.P.hot, .05f); F.play("ton.harfe", q.p, 1, .8f); }
void feld(Ctx& c, const ArmField& f, Seen& S, float dt) {
	FxKit& F = c.F; if (f.part != 0) return; const float on = sat(f.t * 7) * sat((f.life - f.t) * 6), t01 = sat(f.t / f.life); const V3 C = f.p + kUp * 1.0f;
	{ Shape& q = F.hold(Form::Decal, int(Paint::Rays), 0, f.p, f.r * 1.04f, .25f, al(c.P.main, .55f * on), 1.3f); q.u = yawDir(f.ang); } holdRing(F, f.p + kUp * .1f, f.r, .35f, .3f, al(c.P.hot, on), 2, Paint::RingInk); F.hold(Form::Card, int(Paint::Flare), 0, C, 2.4f * on, .3f, c.P.hot, 3); F.lamp(C, c.P.main, 16, 3 * on);
	for (int i = 0; i < f.spokes; ++i) { const float a = f.ang + kTau * float(i) / float(std::max(1, f.spokes)); const V3 o{std::cos(a), std::sin(a), 0}, tip = F.onGround(f.p + o * f.r) + kUp * .6f; holdBeam(F, C, tip, 1.15f, .2f + .2f * t01, al(c.P.main, on), 2.4f, Paint::BeamHot); holdBeam(F, C, tip, .3f, .2f, al(c.P.hot, on), 3.4f, Paint::Needle);
		if (F.every(S.acc[i % 4], 22, dt)) { F.burst(tip, kUp + side(o) * .8f, 1, glut(c.P, 1.3f)); if (i % 2 == 0) F.decal(tip - kUp * .55f, .6f, 1.6f, al(c.P.cold, .6f), al(c.P.main, .4f), Paint::Scorch, a, 1.2f); } }
	if (F.every(S.acc[3], 5, dt)) F.push(f.p, f.r + 2, .6f);
}
void beruehrt(Ctx& c, const ArmCue& q) { c.F.rays(q.p, 1.3f, .22f, c.P.hot, 1.8f); c.F.burst(q.p, kUp, 6, glut(c.P, 1)); }
void schluss(Ctx& c, const ArmCue& q) {
	FxKit& F = c.F; const V3 p = F.onGround(q.p); F.ring(p + kUp * .12f, kUp, 1, 8.6f, 1.4f, .55f, c.P.main, 2, Paint::Shockwave); F.rays(p + kUp * 1.2f, 8, .5f, c.P.hot, 2); F.flare(p + kUp, 3.4f, .16f, c.P.hot, 3.4f); F.decal(p, 7.2f, 5, al(c.P.cold, .5f), al(c.P.main, .45f), Paint::Rays, 0, 1.1f);
	Burst e = glut(c.P, 1.6f); e.radius = 5; e.life = 2.4f; F.burst(p + kUp * .3f, kUp, 70, e); F.kick(.4f, {}, 2); F.flash(c.P.hot, .06f); F.blink(p + kUp * 2, c.P.main, 20, 5, .5f); F.play("ton.glocke", p, 1, 1.2f);
}
} // namespace sonne

// ------------------------------------------------------------------ der Mitspieler
struct RelicActor final : StageActor {
	std::vector<Hand> h; std::vector<V3> tip; std::map<uint32_t, Seen> seenF, seenS; uint32_t seen = 0; bool first = true;
	void reset() override { h.clear(); tip.clear(); seenF.clear(); seenS.clear(); seen = 0; first = true; }
	void event(StageCtx& X, const GameEvent& e) override {
		if (e.kind != EvKind::Effect || e.a != "klinge.treffer") return; const Arms& W = X.g.mod.waffen;
		for (size_t i = 0; i < X.g.players.size(); ++i) { const Player& Q = X.g.players[i]; const Relik R = W.relic(X.g, int(i)); if (R == Relik::None || Q.fight.cur == Strike::None || dist(e.p, Q.m.p) > strikeDef(Q.fight.cur).reach + 2.5f) continue;
			Ctx c{X, X.fx, palOf(R)}; const V3 d = level(len(e.d) > .1f ? e.d : e.p - Q.m.p); const float s = .75f + .25f * std::min(2.f, e.k);
			switch (R) { case Relik::Mahlgast: mahl::treffer(c, e.p, d, s); break; case Relik::Glimmrachen: glimm::treffer(c, e.p, d, s); break; case Relik::Thalassa: flut::treffer(c, e.p, d, s); break; case Relik::Halmar: halm::treffer(c, e.p, d, s); break; case Relik::Nyxar: krone::treffer(c, e.p, d, s); break; case Relik::Aurelion: sonne::treffer(c, e.p, d, s); break; default: break; } break; }
	}
	void blade(StageCtx& X, size_t i, Relik R) {
		const Figure& fg = X.s.pl[i]; const FightState& FS = X.g.players[i].fight; Hand& H = h[i]; Ctx c{X, X.fx, palOf(R)}; const bool sw = FS.swinging() && fg.bladeOn; H.hot = sw ? 1.f : std::max(0.f, H.hot - X.dt * 5); if (!fg.bladeOn) { H.tr[0].clear(); H.tr[1].clear(); return; }
		V3 la{.3f, 0, 0}, lb{armTip(fg.arm), 0, 0}; switch (R) { case Relik::Mahlgast: la = {.52f, 0, 0}; lb = {.92f, 0, 0}; break; case Relik::Glimmrachen: la = {.10f, 0, 0}; lb = {.66f, 0, -.12f}; break; case Relik::Thalassa: la = {.72f, 0, 0}; lb = {1.34f, 0, 0}; break; case Relik::Halmar: la = {.84f, 0, 0}; lb = {1.36f, 0, 0}; break; case Relik::Nyxar: la = {.95f, 0, .10f}; lb = {.34f, 0, .60f}; break; case Relik::Aurelion: la = {.30f, 0, 0}; lb = {1.44f, 0, 0}; break; default: break; }
		const V3 a = fg.blade.at(la), b = fg.blade.at(lb), v = len(tip[i]) > 0 ? (b - tip[i]) * (1 / std::max(X.dt, 1e-3f)) : V3{}; tip[i] = b; H.tr[0].add(a, b, X.st.clock); const V3 a2 = fg.blade2.at(la), b2 = fg.blade2.at(lb); if (fg.arm == Arm::Twin) H.tr[1].add(a2, b2, X.st.clock);
		switch (R) { case Relik::Mahlgast: mahl::klinge(c, H, a, b, sw, X.dt); break; case Relik::Glimmrachen: glimm::klinge(c, H, a, b, a2, b2, sw, X.dt, (fg.blade * Xf{{.055f, 0, .030f}, Quat{}}).at({.30f, 0, .09f})); break; case Relik::Thalassa: flut::klinge(c, H, a, b, v, sw, X.dt); break; case Relik::Halmar: halm::klinge(c, H, a, b, v, sw, X.dt); break; case Relik::Nyxar: krone::klinge(c, H, a, b, v, sw, X.dt); break; case Relik::Aurelion: sonne::klinge(c, H, a, b, v, sw, X.dt); break; default: break; }
	}
	void tick(StageCtx& X) override {
		const Arms& W = X.g.mod.waffen; const size_t n = std::min(X.g.players.size(), X.s.pl.size()); if (h.size() < n) { h.resize(n); tip.resize(n); }
		for (size_t i = 0; i < n; ++i) { const Relik R = W.relic(X.g, int(i)); if (R == Relik::None || dist(X.g.players[i].m.p, X.eye) > 90) { h[i].tr[0].clear(); h[i].tr[1].clear(); tip[i] = {}; continue; } blade(X, i, R); }
		if (!W.cues.empty() && W.cues.back().n < seen) seen = 0; if (first) { first = false; if (!W.cues.empty()) seen = W.cues.back().n; }
		for (const ArmCue& q : W.cues) { if (q.n <= seen) continue; seen = q.n; if (!q.sig || q.sig > uint8_t(Relik::Count) || dist(q.p, X.eye) > 110) continue; const Relik R = Relik(q.sig - 1); Ctx c{X, X.fx, palOf(R)};
			const int kind = q.note == ArmNote::Fire ? (q.k < 1.5f ? 0 : -1) : q.note == ArmNote::Final ? 2 : q.note == ArmNote::Impact || q.note == ArmNote::Tick || q.note == ArmNote::Burst ? 1 : -1;
			switch (R) {
			case Relik::Mahlgast: if (kind == 0) mahl::los(c, q); else if (kind == 1) mahl::beruehrt(c, q); else if (kind == 2) mahl::schluss(c, q); break;
			case Relik::Glimmrachen: if (kind == 0) glimm::los(c, q); else if (kind == 1) glimm::beruehrt(c, q); else if (kind == 2) glimm::schluss(c, q); break;
			case Relik::Thalassa: if (kind == 0) flut::los(c, q); else if (kind == 1) flut::beruehrt(c, q); else if (kind == 2) flut::schluss(c, q); break;
			case Relik::Halmar: if (kind == 0) halm::los(c, q); else if (kind == 2) halm::schluss(c, q); break;
			case Relik::Nyxar: if (kind == 0) krone::los(c, q); else if (kind == 1) krone::beruehrt(c, q); else if (kind == 2) krone::schluss(c, q); break;
			case Relik::Aurelion: if (kind == 0) sonne::los(c, q); else if (kind == 1) sonne::beruehrt(c, q); else if (kind == 2) sonne::schluss(c, q); break;
			default: break; } }
		for (auto& e : seenF) e.second.used = false; for (auto& e : seenS) e.second.used = false;
		for (const ArmField& f : W.fields) { if (!f.sig || f.sig > uint8_t(Relik::Count) || dist(f.p, X.eye) > 110) continue; const Relik R = Relik(f.sig - 1); Ctx c{X, X.fx, palOf(R)}; Seen& S = seenF[f.id]; S.used = true;
			switch (R) { case Relik::Mahlgast: mahl::feld(c, f, S, X.dt); break; case Relik::Glimmrachen: glimm::feld(c, f, S, X.dt); break; case Relik::Thalassa: flut::feld(c, f, S, X.dt); break; case Relik::Halmar: halm::feld(c, f, S, X.dt); break; case Relik::Nyxar: krone::feld(c, f, S, X.dt); break; case Relik::Aurelion: sonne::feld(c, f, S, X.dt); break; default: break; } }
		for (const ArmShot& s : W.shots) { if (!s.sig || s.sig > uint8_t(Relik::Count) || s.done || dist(s.p, X.eye) > 110) continue; const Relik R = Relik(s.sig - 1); Ctx c{X, X.fx, palOf(R)}; Seen& S = seenS[s.id]; S.used = true; switch (R) { case Relik::Nyxar: krone::schuss(c, s); break; default: break; } }
		std::erase_if(seenF, [](const auto& e) { return !e.second.used; }); std::erase_if(seenS, [](const auto& e) { return !e.second.used; });
	}
};
} // namespace
std::unique_ptr<StageActor> relicActor() { return std::make_unique<RelicActor>(); }
} // namespace aether
