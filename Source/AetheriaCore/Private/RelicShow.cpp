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
struct Blade { V3 a, b, a2, b2, v; Xf x; }; // Griffseite und Spitze der Spur (zweite Klinge: a2, b2), Tempo der Spitze, Lage der Waffe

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

// ================================================================== Kornmass (Hortulan): gefraessig, Wein und Zinn, Korn fliegt
namespace korn {
const Col kGrain = hex(0xf2c25a), kSack = hex(0xcbb88f);
Burst grain(float s) { Burst b = mote(Mote::Pollen, kGrain, al(kGrain, 0), 1.6f, .032f * s, 1.0f, 2, 7); b.grav = 9; b.drag = 1; b.cone = 1.0f; b.stretch = .012f; b.wind = 0; return b; }
Burst drool(const Pal& P, float s) { Burst b = mote(Mote::Drop, P.main, al(P.main, 0), 1.2f, .05f * s, .8f, 1, 4); b.grav = 9; b.cone = .9f; b.stretch = .04f; b.wind = 0; return b; }
void klinge(Ctx& c, Hand& H, const Blade& B, bool sw, float dt) {
	FxKit& F = c.F; H.tr[0].span = .22f; if (H.hot > 0) { H.tr[0].draw(F, al(c.P.main, .8f * H.hot), al(c.P.dark, 0), 1.6f, Paint::SlashWide); H.tr[0].draw(F, al(c.P.hot, .9f * H.hot), al(c.P.main, 0), 2.2f, Paint::Veil); }
	if (sw) { for (int i = 0; i < 3 && F.every(H.acc[0], 50, dt); ++i) F.burst(B.b, norm(B.v, kUp), 1, i % 2 ? grain(1) : drool(c.P, 1)); } else if (F.every(H.acc[2], 2.2f, dt)) { Burst g = grain(.8f); g.v0 = 0; g.v1 = .4f; F.burst(B.x.at({.73f, 0, .12f}), -kUp, 1, g); }
	F.lamp(B.x.at({.73f, 0, .1f}), kGrain, 2.6f, .5f);
}
void treffer(Ctx& c, V3 p, V3 d, float s) {
	FxKit& F = c.F; for (float u : {1.f, -1.f}) F.arc(p, d, kUp * u, 1.1f, .95f * s, .2f * s, .5f * s, .2f, u > 0 ? c.P.main : c.P.hot, 2.2f, Paint::Claw); F.ring(p, d, .2f, 1.2f * s, .3f, .26f, c.P.main, 1.6f, Paint::RingTear);
	F.burst(p, kUp - d * .4f, int(16 * s), grain(1.2f)); F.burst(p, kUp, int(5 * s), drool(c.P, 1.2f)); F.shards(p, kUp - d, int(4 * s), 5, .07f, c.P.cold, .4f); F.blink(p, c.P.main, 5, 1.8f, .2f);
}
void los(Ctx& c, const ArmCue& q) { FxKit& F = c.F; F.flare(q.p, 1.6f, .14f, c.P.hot); F.ring(q.p, q.d, .2f, 1.9f, .5f, .3f, c.P.main, 1.6f, Paint::RingTear); F.burst(q.p, q.d + kUp, 24, grain(1.4f)); F.play("hueter.wurf", q.p, 1, .9f); }
std::shared_ptr<const PropMesh> sack() { static const auto M = [] { auto p = std::make_shared<PropMesh>(); p->id = "relikt.kornsack"; Geo g; Kit k(g, {}, 5); k.collide = false; k.lathe(Mat::Cloth, {0, 0, -.36f}, {{.05f, 0}, {.24f, .04f}, {.33f, .22f}, {.30f, .44f}, {.14f, .58f}, {.07f, .62f}, {.16f, .74f}, {0, .72f}}, 12, kSack); k.lathe(Mat::Rope, {0, 0, .25f}, {{.075f, -.02f}, {.10f, 0}, {.075f, .02f}}, 10, hex(0x7a3050)); k.sphere(Mat::Glow, {0, 0, .36f}, {.10f, .10f, .05f}, 8, kGrain); p->lod.push_back(std::move(g)); p->upTo.push_back(1e9f); p->bound(); return std::shared_ptr<const PropMesh>(p); }(); return M; }
void schuss(Ctx& c, const ArmShot& s, Seen& S, float dt) {
	FxKit& F = c.F; c.X.st.put(sack(), Xf{s.p, qYaw(s.t * 5 + float(s.part)) * Quat::axis({0, 1, 0}, s.t * 9)}, {}, 0x4b530000u + s.id, {1.5f, 1.5f, 1.5f}); F.lamp(s.p, kGrain, 6, 1.4f); S.wake.span = .3f; S.wake.add(s.p - kUp * .3f, s.p + kUp * .3f, c.X.st.clock); S.wake.draw(F, al(kGrain, .8f), al(c.P.main, 0), 1.6f, Paint::Veil);
	for (int i = 0; i < 3 && F.every(S.acc[0], 60, dt); ++i) { Burst g = grain(1); g.v0 = .2f; g.v1 = 1.5f; F.burst(s.p, -norm(s.v, kUp), 1, g); }
}
void beruehrt(Ctx& c, const ArmCue& q) {
	FxKit& F = c.F; if (q.note != ArmNote::Burst) { F.burst(q.p, kUp, 6, grain(1)); return; } const V3 p = F.onGround(q.p); // ein Sack platzt
	F.flare(p + kUp * .6f, 2.6f, .14f, c.P.hot, 3.2f); F.ring(p + kUp * .1f, kUp, .5f, 4.4f, 1.2f, .45f, c.P.main, 1.8f, Paint::Shockwave); F.dome(p, .5f, 2.8f, .26f, c.P.main, 1.1f, Paint::Shockwave); F.cracks(p, 2.4f, 4, c.P.main, F.rng.range(0, kTau)); for (float u : {1.f, -1.f}) F.arc(p + kUp * 1.2f, level(c.X.eye - p), kUp * u, 1.2f, 3.2f, .8f, 1.4f, .22f, hex(0xefe6cf), 2.2f, Paint::Claw);
	Burst g = grain(2); g.v0 = 5; g.v1 = 13; g.cone = .8f; g.life = 1.5f; g.floor = p.z + .02f; F.burst(p + kUp * .3f, kUp, 80, g); F.shards(p + kUp * .5f, kUp, 10, 7, .16f, kSack, 0); F.dust(p, 2, 12, hex(0xe6d8b0)); F.push(p, 8); F.kick(.38f + .1f * float(q.part), -kUp, 2); if (q.part == 2) F.stop(.05f); F.blink(p + kUp, kGrain, 12, 4, .3f); F.play("hueter.platzt", p, 1, .9f + .1f * float(q.part));
	F.after(.25f, [=](FxKit& k) { k.decal(p, 2.6f, 5, al(kGrain, .5f), al(kGrain, 0), Paint::Scorch, k.rng.range(0, kTau), 1.1f); });
}
} // namespace korn

// ================================================================== Letzte Garbe (Strohkoenig): schwarz und bleich, Federn und Stroh
namespace kraehe {
const Col kCrow = hex(0x0d0e16), kStraw = hex(0xdcc070);
Burst feather(float s) { Burst b = mote(Mote::Feather, kCrow, al(kCrow, 0), 0, .13f * s, 1.5f, 1, 4); b.spin = 3; b.drag = 2.2f; b.grav = 1.2f; b.curl = .5f; b.cone = 1.2f; b.wind = .8f; b.flags = kLit; return b; }
Burst halm(float s) { Burst b = mote(Mote::Straw, kStraw, al(kStraw, 0), .35f, .11f * s, 1.0f, 2, 6); b.spin = 6; b.drag = 1.8f; b.grav = 4; b.cone = 1.1f; b.flags = kLit; return b; }
void klinge(Ctx& c, Hand& H, const Blade& B, bool sw, float dt) {
	FxKit& F = c.F; H.tr[0].span = .24f; if (H.hot > 0) { H.tr[0].draw(F, al(kCrow, .92f * H.hot), al(kCrow, 0), 0, Paint::SlashWide); H.tr[0].draw(F, al(c.P.main, H.hot), al(c.P.cold, 0), 2.6f, Paint::Needle); }
	if (sw) { for (int i = 0; i < 2 && F.every(H.acc[0], 30, dt); ++i) F.burst(mix(B.a, B.b, F.rng.range(.2f, 1)), norm(B.v, kUp), 1, i ? halm(.8f) : feather(.9f)); } else if (F.every(H.acc[2], 1.3f, dt)) F.burst(B.x.at({.84f, 0, -.1f}), -kUp, 1, feather(.6f));
}
void treffer(Ctx& c, V3 p, V3 d, float s) {
	FxKit& F = c.F; const V3 n = d; for (float u : {-.7f, .7f}) { const V3 q = norm(kUp + side(d) * u); F.beam(p - q * (1.0f * s), p + q * (1.0f * s), .16f, .2f, c.P.hot, 2.8f, Paint::Needle); F.beam(p - q * (1.1f * s), p + q * (1.1f * s), .55f, .28f, al(kCrow, .9f), 0, Paint::SlashInk); } (void)n;
	F.burst(p, kUp - d * .3f, int(7 * s), feather(1)); F.burst(p, kUp - d * .5f, int(8 * s), halm(1)); F.blink(p, c.P.main, 4, 1.6f, .15f);
}
void los(Ctx& c, const ArmCue& q) { FxKit& F = c.F; const V3 g = F.onGround(q.p - level(q.d) * .55f); F.burst(q.p, kUp, 26, feather(1.3f)); F.burst(q.p, q.d + kUp, 14, halm(1.2f)); F.ring(g + kUp * .1f, kUp, .4f, 3.6f, .8f, .4f, al(kCrow, .85f), 0, Paint::RingTear); F.flare(q.p, 1.3f, .12f, c.P.hot); F.kick(.3f, q.d, 1); F.flash(kCrow, .05f); F.play("hueter.ruf", q.p, .8f, 1.5f); }
void schuss(Ctx& c, const ArmShot& s, Seen& S, float dt) {
	FxKit& F = c.F; const V3 d = norm(s.v, {1, 0, 0}), w = norm(cross(d, kUp), side(d)), u = cross(w, d); const float flap = std::sin(s.t * 26 + float(s.part) * 1.7f);
	for (float sg : {-1.f, 1.f}) { const V3 tip = s.p + w * (sg * .62f) + u * (.34f * flap) - d * .12f; holdBeam(F, s.p, tip, .42f, .3f, al(kCrow, .95f), 0, Paint::SlashInk); holdBeam(F, s.p + u * .02f, tip, .10f, .3f, al(c.P.cold, .9f), 1.2f, Paint::Needle); } holdBeam(F, s.p - d * .5f, s.p + d * .34f, .26f, .3f, al(kCrow, .95f), 0, Paint::SlashInk); F.hold(Form::Card, int(Paint::Star), 0, s.p + d * .3f, .16f, .3f, c.P.hot, 3); // Fluegel, Leib, Auge
	S.wake.span = .16f; S.wake.add(s.p - u * .12f, s.p + u * .12f, c.X.st.clock); S.wake.draw(F, al(c.P.main, .7f), al(c.P.cold, 0), 1.6f, Paint::Needle); if (F.every(S.acc[0], 9, dt)) F.burst(s.p, -d, 1, feather(.8f));
}
void beruehrt(Ctx& c, const ArmCue& q) { FxKit& F = c.F; const V3 d = norm(q.d, {1, 0, 0}), w = norm(cross(d, kUp), side(d)); F.beam(q.p - w * .9f - d * .3f, q.p + w * .9f + d * .3f, .16f, .2f, c.P.hot, 2.8f, Paint::Needle); F.burst(q.p, kUp, 7, feather(1.1f)); F.burst(q.p, d, 5, halm(1)); F.blink(q.p, c.P.main, 5, 2, .15f); F.kick(.12f, d); F.play("hueter.stoss", q.p, .5f, 1.5f); }
void schluss(Ctx&, const ArmCue&) {}
} // namespace kraehe

// ================================================================== Teichlaterne (Unk): Laternenlicht im gruenen Wasser
namespace teich {
Burst blase(const Pal& P, float s) { Burst b = mote(Mote::Bubble, al(P.cold, .9f), al(P.cold, 0), 1.2f, .05f * s, 1.4f, .2f, .8f); b.sizeVar = .7f; b.grav = -1.3f; b.drag = 1.5f; b.curl = .3f; b.radius = .12f * s; return b; }
Burst gluehwurm(const Pal& P, float s) { Burst b = mote(Mote::Moth, P.main, al(P.main, 0), 3, .04f * s, 2.2f, .2f, 1); b.curl = .8f; b.drag = 1; b.grav = -.3f; b.radius = .4f * s; b.lifeVar = .6f; return b; }
void klinge(Ctx& c, Hand& H, const Blade& B, bool sw, float dt) {
	FxKit& F = c.F; const V3 L = (B.x * Xf{{1.02f, 0, .163f}, Quat{}}).at({0, 0, -.12f}); H.tr[0].span = .22f; if (H.hot > 0) { H.tr[0].draw(F, al(c.P.cold, .8f * H.hot), al(c.P.dark, 0), 1.2f, Paint::Wave); H.tr[0].draw(F, al(c.P.main, H.hot), al(c.P.main, 0), 2.6f, Paint::BeamHot); }
	F.lamp(L, c.P.main, 5, 1.0f + .2f * std::sin(c.X.st.now() * 2.3f)); F.hold(Form::Card, int(Paint::Glow), 0, L, .42f, .3f, al(c.P.main, .7f), 2.2f);
	if (sw) { for (int i = 0; i < 2 && F.every(H.acc[0], 34, dt); ++i) F.burst(mix(B.a, B.b, F.rng.range(.4f, 1)), kUp, 1, blase(c.P, 1)); } else if (F.every(H.acc[2], 1.5f, dt)) F.burst(L, kUp, 1, gluehwurm(c.P, .6f));
}
void treffer(Ctx& c, V3 p, V3 d, float s) {
	FxKit& F = c.F; F.shape(Form::Card, int(Paint::Splash), 0, p, .3f * s, 1.3f * s, .3f, c.P.cold, al(c.P.cold, 0), 1.5f); F.flare(p, .8f * s, .12f, c.P.hot, 3); F.burst(p, kUp, int(8 * s), blase(c.P, 1.2f)); F.burst(p, kUp - d * .3f, int(3 * s), gluehwurm(c.P, 1)); F.blink(p, c.P.main, 5, 2, .25f);
	const V3 g = F.onGround(p); F.after(.15f, [=, P = c.P](FxKit& k) { k.decal(g, .85f * s, 3.5f, al(P.dark, .7f), al(P.cold, .5f), Paint::Puddle, 0, .7f); });
}
void los(Ctx& c, const ArmCue& q) { c.F.flare(q.p, 1.5f, .16f, c.P.hot); c.F.burst(q.p, q.d + kUp, 10, gluehwurm(c.P, 1.2f)); c.F.play("kraft.wasser", q.p, .8f, .7f); }
void feld(Ctx& c, const ArmField& f, Seen& S, float dt) {
	FxKit& F = c.F; if (f.part != 0 || f.wait > 0) return; const float t = c.X.st.now(), on = sat(f.t * 5);
	if (!S.born) { S.born = true; F.ring(f.p + kUp * .1f, kUp, .3f, 2.2f, .5f, .35f, c.P.main, 1.6f, Paint::RingInk); F.shape(Form::Card, int(Paint::Splash), 0, f.p + kUp * .5f, .6f, 2.4f, .35f, c.P.cold, al(c.P.cold, 0), 1.5f); F.play("schritt.wasser", f.p, 1, .7f); }
	{ Shape& q = F.hold(Form::Decal, int(Paint::Puddle), 0, f.p, f.r * 1.08f, .3f, al(c.P.dark, .9f * on), .8f); q.u = {1, 0, 0}; q.c1 = rgba(al(c.P.cold, .7f * on)); } holdRing(F, f.p + kUp * .08f, f.r, .3f, .3f, al(c.P.cold, on), 1.6f, Paint::RingSoft); F.lamp(f.p + kUp * 1.2f, c.P.main, 6 + f.r * 2, 1.8f * on); F.lamp(f.p + kUp * .3f, c.P.cold, 5 + f.r, 1.2f * on);
	for (int i = 0; i < 5; ++i) { const float a = float(i) * 2.4f + .4f, rr = f.r * (.25f + .14f * float(i % 4)), h = .4f + 1.3f * sat(f.t * .7f - .08f * float(i)) + .12f * std::sin(t * 2 + float(i)); if (f.t < .22f * float(i)) continue; const V3 L = ringAt(f.p, a + .2f * std::sin(t * .7f + float(i)), rr) + kUp * h; F.hold(Form::Card, int(Paint::Glow), 0, L, .95f, .3f, al(c.P.main, .85f), 2.4f); F.hold(Form::Ball, int(Paint::Shield), 0, L, .2f, .3f, al(c.P.hot, .9f), 2.6f); holdBeam(F, ringAt(f.p, a, rr) + kUp * .05f, L, .06f, .3f, al(c.P.cold, .6f), 1.2f, Paint::Needle); } // Laternen steigen an ihren Stielen aus dem Teich
	if (F.every(S.acc[0], 2.6f, dt)) { F.ring(f.p + kUp * .1f, kUp, f.r, .5f, .45f, .5f, al(c.P.main, .6f), 1.4f, Paint::RingSoft); F.push(f.p, f.r + 2, .5f); } for (int i = 0; i < 3 && F.every(S.acc[1], 30, dt); ++i) F.burst(ringAt(f.p, F.rng.range(0, kTau), F.rng.range(.2f, f.r)), kUp, 1, i ? blase(c.P, 1.4f) : gluehwurm(c.P, 1));
	if (F.every(S.acc[2], 7, dt)) { Burst m = mote(Mote::Mist, al(c.P.cold, .28f), al(c.P.cold, 0), .25f, 1.3f, 1.8f, .1f, .5f); m.grow = 1.8f; m.radius = f.r * .7f; F.burst(f.p + kUp * .3f, kUp, 2, m); }
}
void beruehrt(Ctx& c, const ArmCue& q) { c.F.burst(q.p, kUp, 3, blase(c.P, 1)); }
void schluss(Ctx& c, const ArmCue& q) {
	FxKit& F = c.F; const V3 p = F.onGround(q.p); const float R = std::max(2.f, q.k); for (int i = 0; i < 5; ++i) { const V3 L = ringAt(p, float(i) * 2.4f + .4f, R * (.25f + .14f * float(i % 4))) + kUp * 1.7f; F.after(.035f * float(i), [=, P = c.P](FxKit& k) { k.flare(L, 1.9f, .14f, P.hot, 3.2f); k.ring(L, kUp, .1f, 1.5f, .3f, .3f, P.main, 2, Paint::RingSoft); k.burst(L, kUp, 8, gluehwurm(P, 1.4f)); k.blink(L, P.main, 9, 3, .25f); }); }
	F.column(p, 6, R * .5f, .55f, c.P.main, 2.2f); F.shape(Form::Card, int(Paint::Splash), 0, p + kUp, 1, R * 1.3f, .4f, c.P.cold, al(c.P.cold, 0), 1.7f); F.ring(p + kUp * .1f, kUp, .5f, R + 2, 1.2f, .5f, c.P.cold, 1.7f, Paint::Shockwave); Burst w = mote(Mote::Drop, c.P.hot, al(c.P.cold, 0), 1.4f, .06f, 1.3f, 5, 12); w.grav = 10; w.cone = .7f; w.stretch = .03f; w.floor = p.z; F.burst(p + kUp * .3f, kUp, 60, w); F.burst(p + kUp * .5f, kUp, 30, blase(c.P, 2.4f));
	F.decal(p, R * 1.05f, 6, al(c.P.dark, .7f), al(c.P.cold, .5f), Paint::Puddle, 0, .8f); F.push(p, 10); F.kick(.5f, kUp, 2); F.stop(.05f); F.flash(c.P.main, .05f); F.play("hueter.platzt", p, 1, .8f); F.after(.4f, [=, P = c.P](FxKit& k) { k.burst(p + kUp * .8f, kUp, 30, gluehwurm(P, R * 2)); });
}
} // namespace teich

// ================================================================== Gaertnerscheren (Hecke): Stahl und Buchs, gerade Schnitte
namespace schere {
const Col kBox = hex(0x3f9a55);
Burst blatt(float s) { Burst b = mote(Mote::Leaf, kBox, al(kBox, 0), .25f, .075f * s, 1.3f, 2, 6); b.spin = 6; b.drag = 2; b.grav = 3; b.cone = 1.1f; b.curl = .4f; b.wind = .8f; b.flags = kLit; return b; }
Burst funke(const Pal& P, float s) { Burst b = mote(Mote::Streak, P.hot, al(P.cold, 0), 3, .03f * s, .35f, 5, 12); b.cone = .9f; b.drag = 3; b.grav = 6; b.stretch = .04f; b.wind = 0; return b; }
void klinge(Ctx& c, Hand& H, const Blade& B, bool sw, float dt) {
	FxKit& F = c.F; for (int i = 0; i < 2; ++i) { H.tr[i].span = .12f; if (H.hot > 0) { H.tr[i].draw(F, al(c.P.cold, .9f * H.hot), al(c.P.cold, 0), 1.8f, Paint::SlashInk); H.tr[i].draw(F, al(c.P.main, .9f * H.hot), al(c.P.main, 0), 2.4f, Paint::Slash); } }
	if (sw) { for (int i = 0; i < 2 && F.every(H.acc[0], 30, dt); ++i) F.burst(i ? B.b : B.b2, norm(B.v, kUp), 1, blatt(.8f)); } else if (F.every(H.acc[2], 1.2f, dt)) F.burst(B.a, -kUp, 1, blatt(.6f));
}
void treffer(Ctx& c, V3 p, V3 d, float s) {
	FxKit& F = c.F; for (float u : {-1.f, 1.f}) { const V3 q = norm(side(d) + kUp * (.45f * u)); F.beam(p - q * (1.2f * s), p + q * (1.2f * s), .14f, .16f, c.P.hot, 3, Paint::Needle).arg[0] = .5f; F.beam(p - q * (1.2f * s), p + q * (1.2f * s), .4f, .22f, c.P.main, 1.6f, Paint::Slash); } // zwei gerade Schnitte kreuzen sich
	F.burst(p, kUp - d * .3f, int(9 * s), blatt(1)); F.burst(p, -d + kUp * .4f, int(8 * s), funke(c.P, 1)); F.blink(p, c.P.hot, 4, 2, .12f);
}
void los(Ctx& c, const ArmCue& q) { FxKit& F = c.F; const V3 g = F.onGround(q.p - level(q.d) * .55f), d = level(q.d); F.flare(q.p, 1.4f, .12f, c.P.hot); for (float u : {-1.f, 1.f}) { const V3 o = rot(qYaw(1.25f * u), d); F.burst(g + o * 4 + kUp * .6f, kUp, 14, blatt(1.3f)); F.beam(g + kUp * .3f, g + o * 8 + kUp * .3f, .5f, .34f, al(c.P.dark, .7f), .3f, Paint::Crack); } F.burst(q.p, d + kUp, 16, blatt(1.2f)); F.play("hueter.schwung", q.p, 1, 1.5f); }
void feld(Ctx& c, const ArmField& f, Seen& S, float dt) {
	FxKit& F = c.F; if (f.part == 2) return; // ab hier: die zwei Scherenblaetter
	const V3 o{std::cos(f.ang), std::sin(f.ang), 0}, a = f.p + kUp * 1.0f + o * .6f, b = F.onGround(f.p + o * f.r) + kUp * 1.0f, n = side(o) * (f.spin > 0 ? 1.f : -1.f); const float on = sat(f.t * 14);
	holdBeam(F, a, b, 1.5f, .25f, al(c.P.cold, .95f * on), 2.2f, Paint::BeamHot); holdBeam(F, a - n * .12f, b - n * .12f, .34f, .2f, al(c.P.hot, on), 3.2f, Paint::Needle); holdBeam(F, a + n * .5f, b + n * .5f, 1.2f, .3f, al(c.P.main, .5f * on), 1.3f, Paint::WindLines); F.hold(Form::Card, int(Paint::Flare), 0, a, 1.3f, .3f, c.P.hot, 2.6f); F.lamp(mix(a, b, .5f), c.P.main, 9, 2);
	S.wake.span = .2f; S.wake.add(a, b, c.X.st.clock); S.wake.draw(F, al(c.P.main, .6f), al(c.P.main, 0), 1.6f, Paint::Slash); for (int i = 0; i < 4 && F.every(S.acc[0], 120, dt); ++i) { const V3 q = mix(a, b, F.rng.range(.15f, 1)); F.burst(F.onGround(q) + kUp * F.rng.range(.1f, .9f), kUp + n, 1, blatt(1.2f)); }
}
void beruehrt(Ctx& c, const ArmCue& q) { c.F.burst(q.p, kUp, 6, blatt(1)); c.F.burst(q.p, kUp, 6, funke(c.P, 1)); c.F.flare(q.p, .7f, .08f, c.P.hot); }
void schluss(Ctx& c, const ArmCue& q) {
	FxKit& F = c.F; if (q.part != 2) return; const V3 p = F.onGround(q.p); V3 d{1, 0, 0}; for (const ArmCue& o : c.X.g.mod.waffen.cues) if (o.sig == q.sig && o.note == ArmNote::Fire && o.pl == q.pl) d = level(o.d); const V3 s = side(d), a = p - d * 4.2f + kUp * .9f, b = p + d * 5.4f + kUp * .9f;
	F.beam(a, b, .6f, .3f, c.P.hot, 3.4f, Paint::Needle).arg[0] = .12f; F.beam(a, b, 2.6f, .4f, c.P.main, 1.8f, Paint::Slash).arg[0] = .12f; F.flash(c.P.hot, .07f); F.stop(.07f); F.kick(.6f, d, 3); F.play("krug.bruch", p, 1, 1.4f); // der Schnitt faellt
	for (float u : {-1.f, 1.f}) { F.arc(p + kUp * 1.0f, kUp, d, 1.3f, 3.6f, .7f, 1.1f, .2f, c.P.cold, 2.4f, Paint::SlashWide).spin = 5 * u; F.beam(p - d * 4 + s * (.1f * u), p + d * 5 + s * (.1f * u), .5f, 4, al(c.P.dark, .8f), .3f, Paint::Crack); }
	for (int i = 0; i < 6; ++i) { const V3 g = F.onGround(p + d * (-3.5f + 1.6f * float(i))); F.after(.03f * float(i), [=, P = c.P](FxKit& k) { k.burst(g + kUp * .4f, kUp, 12, blatt(1.5f)); k.burst(g + kUp * .3f, kUp, 5, funke(P, 1.3f)); k.debris(g + kUp * .3f, kUp + s * k.rng.range(-.6f, .6f), 2, 6, .14f, hex(0x4a6a3a), FxKit::Wood); k.dust(g, .9f, 3); }); }
	F.ring(p + kUp * .1f, kUp, .5f, 4.6f, 1, .45f, c.P.main, 1.7f, Paint::RingTear); F.push(p, 10, 1.2f); F.blink(p + kUp, c.P.hot, 14, 5, .3f); F.after(.4f, [=](FxKit& k) { Burst l = blatt(1.3f); l.radius = 3; l.v0 = 0; l.v1 = 1; l.grav = 1.2f; l.life = 2.4f; k.burst(p + kUp * 3.2f, -kUp, 36, l); });
}
} // namespace schere

// ================================================================== Mutterranke (Ysra): Rosen, die festhalten
namespace rose {
const Col kVine = hex(0x3f7a3a);
Burst bluete(const Pal& P, float s) { Burst b = mote(Mote::Petal, P.main, al(P.main, 0), .7f, .085f * s, 1.5f, 1, 4); b.spin = 4; b.drag = 2; b.grav = 1; b.curl = .6f; b.cone = 1.2f; b.wind = .8f; return b; }
void klinge(Ctx& c, Hand& H, const Blade& B, bool sw, float dt) {
	FxKit& F = c.F; H.tr[0].span = .26f; if (H.hot > 0) { H.tr[0].draw(F, al(c.P.main, .85f * H.hot), al(c.P.main, 0), 1.8f, Paint::Veil); H.tr[0].draw(F, al(c.P.cold, .9f * H.hot), al(c.P.dark, 0), 1.2f, Paint::SlashInk); }
	if (sw) { for (int i = 0; i < 3 && F.every(H.acc[0], 40, dt); ++i) F.burst(mix(B.a, B.b, F.rng.range(.5f, 1)), norm(B.v, kUp), 1, bluete(c.P, .9f)); } else if (F.every(H.acc[2], 1.1f, dt)) F.burst(B.b, -kUp, 1, bluete(c.P, .6f)); F.lamp(B.b, c.P.main, 3, .6f);
}
void treffer(Ctx& c, V3 p, V3 d, float s) { FxKit& F = c.F; F.shape(Form::Card, int(Paint::Petals), 0, p, .3f * s, 1.5f * s, .34f, c.P.main, al(c.P.main, 0), 1.8f); F.arc(p, d, kUp, .9f, .3f, 1.0f * s, .4f, .22f, c.P.cold, 1.6f, Paint::Claw); F.flare(p, .7f * s, .1f, c.P.hot); F.burst(p, kUp - d * .3f, int(12 * s), bluete(c.P, 1.1f)); F.blink(p, c.P.main, 5, 2, .2f); }
void los(Ctx& c, const ArmCue& q) { FxKit& F = c.F; const V3 g = F.onGround(q.p - level(q.d) * .55f); F.decal(g, 3.4f, 1.8f, al(kVine, .8f), al(c.P.main, .5f), Paint::Vines, yawOf(q.d), 1); F.flare(q.p, 1.5f, .15f, c.P.hot); F.burst(q.p, kUp, 18, bluete(c.P, 1.2f)); F.play("ton.harfe", q.p, .9f, 1.2f); }
void feld(Ctx& c, const ArmField& f, Seen& S, float dt) {
	FxKit& F = c.F; if (f.wait > 0) return; const float t = c.X.st.now();
	if (!S.born) { S.born = true; for (int i = 0; i < 6; ++i) { const V3 o = ringAt({}, kTau * float(i) / 6 + float(f.id % 7), 1); F.spikes(F.onGround(f.p + o * 1.35f), kUp - o * .55f, 1, 2.3f + .3f * float(i % 2), .12f, f.life + .35f, kVine, FxKit::Root, c.P.main, .8f); } F.decal(f.p, 2.3f, f.life + 2.5f, al(kVine, .8f), al(c.P.main, .45f), Paint::Vines, float(f.id), 1); F.dust(f.p, 1.1f, 6); F.burst(f.p + kUp * .5f, kUp, 14, bluete(c.P, 1.1f)); F.ring(f.p + kUp * .1f, kUp, 2.4f, .4f, .5f, .3f, c.P.cold, 1.5f, Paint::RingTear); F.play("hueter.schritt", f.p, .6f, 1.4f); } // Ranken schliessen sich ueber dem Gegner
	holdRing(F, f.p + kUp * .1f, f.r * (1 - .25f * sat(f.t / f.life)), .35f, .3f, al(c.P.main, .8f), 1.7f, Paint::RingSoft); F.lamp(f.p + kUp * 1.2f, c.P.main, 6, 1.5f); F.hold(Form::Card, int(Paint::Glow), 0, f.p + kUp * (2.2f + .1f * std::sin(t * 4)), .5f + 1.2f * sat(f.t / f.life), .3f, al(c.P.main, .8f), 2.4f); // die Knospe schwillt
	for (int i = 0; i < 2 && F.every(S.acc[0], 24, dt); ++i) { Burst b = bluete(c.P, 1); b.orbit = 4; b.v0 = .2f; b.v1 = 1.2f; b.grav = -.6f; b.radius = 1.2f; F.burst(f.p + kUp * .6f, kUp, 1, b); }
}
void beruehrt(Ctx& c, const ArmCue& q) { c.F.burst(q.p, kUp, 2, bluete(c.P, .9f)); }
void schluss(Ctx& c, const ArmCue& q) {
	FxKit& F = c.F; const V3 p = F.onGround(q.p), top = p + kUp * 2.2f; F.shape(Form::Card, int(Paint::Petals), 0, top, .6f, 4.4f, .5f, c.P.main, al(c.P.main, 0), 2.2f).spin = 1.5f; F.shape(Form::Card, int(Paint::Petals), 0, top, .3f, 2.4f, .4f, c.P.hot, al(c.P.hot, 0), 2.8f).spin = -2; F.flare(top, 2.4f, .14f, c.P.hot, 3.2f);
	F.ring(p + kUp * .1f, kUp, .4f, 3.6f, .9f, .45f, c.P.main, 1.8f, Paint::Shockwave); Burst b = bluete(c.P, 1.5f); b.v0 = 3; b.v1 = 9; b.life = 2.2f; F.burst(top, kUp, 64, b); Burst g = mote(Mote::Pollen, c.P.hot, al(c.P.main, 0), 2.6f, .03f, 1.6f, 1, 4); g.curl = .5f; g.grav = -.4f; F.burst(top, kUp, 20, g); F.shards(p + kUp * .8f, kUp, 6, 6, .12f, kVine, 0); F.push(p, 7); F.kick(.3f + (q.part ? 0.f : .2f), kUp, 2); if (!q.part) { F.stop(.05f); F.flash(c.P.hot, .05f); } F.blink(top, c.P.main, 12, 4, .35f); F.play("hueter.platzt", p, .8f, 1.3f);
}
} // namespace rose

// ================================================================== Donnerschlaegel (Trommler): Takt aus Schiefer und Donner
namespace trommel {
const Col kSlate = hex(0x5a6472);
Burst funke(const Pal& P, float s) { Burst b = mote(Mote::Streak, P.hot, al(P.main, 0), 3, .034f * s, .4f, 4, 11); b.cone = 1.0f; b.drag = 3; b.grav = 5; b.stretch = .04f; b.wind = 0; return b; }
void klinge(Ctx& c, Hand& H, const Blade& B, bool sw, float dt) {
	FxKit& F = c.F; H.tr[0].span = .2f; if (H.hot > 0) { H.tr[0].draw(F, al(c.P.cold, .6f * H.hot), al(c.P.dark, 0), .9f, Paint::SlashWide); H.tr[0].draw(F, al(c.P.main, H.hot), al(c.P.main, 0), 2.8f, Paint::Bolt); }
	if (sw) { for (int i = 0; i < 2 && F.every(H.acc[0], 36, dt); ++i) F.burst(B.b, norm(B.v, kUp), 1, funke(c.P, 1)); } else if (F.every(H.acc[2], .8f, dt)) F.bolt(B.x.at({.74f, .12f, 0}), B.x.at({.74f, -.12f, 0}) + V3{0, 0, .1f}, .03f, .1f, c.P.main, 1, .3f); // zwischen den Fellen knistert es
}
void treffer(Ctx& c, V3 p, V3 d, float s) {
	FxKit& F = c.F; for (int i = 0; i < 2; ++i) F.after(.06f * float(i), [=, P = c.P](FxKit& k) { k.ring(p, d, .15f, (1.0f + .6f * float(i)) * s, .16f, .24f, i ? P.hot : P.main, 2.2f, Paint::RingInk); }); // der Schlag hallt doppelt
	F.bolt(p + kUp * (1.5f * s) + side(d) * .5f, p, .06f, .14f, c.P.main, 2); F.debris(p, kUp - d * .5f, int(4 * s), 5, .09f, kSlate, FxKit::Rock); F.burst(p, kUp - d * .4f, int(10 * s), funke(c.P, 1)); F.blink(p, c.P.main, 6, 2.5f, .15f);
}
void los(Ctx& c, const ArmCue& q) { c.F.flare(q.p, 1.4f, .12f, c.P.hot); c.F.burst(q.p, kUp, 14, funke(c.P, 1.3f)); }
void feld(Ctx& c, const ArmField& f, Seen& S, float dt) {
	FxKit& F = c.F; const bool lang = f.part == 2; if (f.wait > 0) { if (f.wait < .22f) holdRing(F, f.p + kUp * .1f, .5f + 4 * f.wait, .25f, .3f, al(c.P.hot, .8f), 1.6f, Paint::RingInk); return; }
	if (!S.born) { S.born = true; F.dome(f.p, .5f, lang ? 3.4f : 2.2f, .24f, c.P.main, 1.2f, Paint::Shockwave); F.cracks(f.p, lang ? 3.6f : 2.0f, 4, c.P.main, float(f.part) * 2.1f); F.flare(f.p + kUp * .5f, lang ? 3 : 1.8f, .12f, c.P.hot, 3.2f); F.dust(f.p, lang ? 2.4f : 1.4f, lang ? 16 : 8); F.kick(lang ? .6f : .28f, -kUp, lang ? 3 : 1); if (lang) { F.stop(.06f); F.flash(c.P.hot, .07f); } F.push(f.p, lang ? 14 : 7, lang ? 1.5f : 1); F.play("hueter.einschlag", f.p, lang ? 1 : .7f, lang ? .7f : 1.3f); }
	const float u = sat(f.t / f.life); holdRing(F, f.p + kUp * .12f, f.r, lang ? 1.7f : 1.1f, u * .7f, c.P.main, 2, Paint::Shockwave); holdRing(F, f.p + kUp * .16f, f.r + .2f, .22f, .3f, al(c.P.hot, 1 - u * .6f), 2.6f, Paint::RingInk); { Shape& w = F.hold(Form::Wall, int(Paint::DustWall), 0, f.p, f.r, u, al(c.P.cold, .5f * (1 - u)), .8f); w.w = lang ? 1.6f : .9f; } F.lamp(f.p + kUp, c.P.main, 8 + f.r, 2.2f * (1 - u));
	for (int i = 0; i < 3 && F.every(S.acc[0], lang ? 46 : 30, dt); ++i) { const float a = F.rng.range(0, kTau); const V3 g = F.onGround(ringAt(f.p, a, f.r)); F.plates(g, 1, .5f, lang ? 3.6f : 2.2f, kSlate, FxKit::Rock, c.P.main, .5f); F.burst(g + kUp * .2f, kUp, 2, funke(c.P, 1.2f)); if (lang && i == 0) F.bolt(g + kUp * F.rng.range(5, 8) + V3{F.rng.range(-1, 1), F.rng.range(-1, 1), 0}, g, .1f, .16f, c.P.main, 2); } // der Rand wirft Schiefer auf
}
void beruehrt(Ctx& c, const ArmCue& q) { c.F.burst(q.p, kUp, 8, funke(c.P, 1.1f)); c.F.ring(q.p, level(q.d), .1f, .9f, .15f, .2f, c.P.hot, 2.2f, Paint::RingInk); }
void schluss(Ctx& c, const ArmCue& q) {
	FxKit& F = c.F; if (q.part != 2) return; const V3 p = F.onGround(q.p); Pal S = c.P; for (int i = 0; i < 4; ++i) { const V3 g = F.onGround(ringAt(p, 1.3f + kTau * float(i) / 4, q.k * .92f)); F.after(.05f * float(i), [=](FxKit& k) { recipe::lightning(k, g, S, .55f); }); } F.ring(p + kUp * .1f, kUp, q.k * .8f, q.k + 2.5f, 1, .4f, al(c.P.cold, .7f), 1, Paint::RingTear); F.play("hueter.grollt", p, 1, .9f);
}
} // namespace trommel

// ================================================================== Achte Schnur (Siebenschnur): Papier, Tusche, Schnur
namespace drache {
const Col kPaper = hex(0xf6efe0), kInk = hex(0x1c1e28);
Burst fetzen(float s) { Burst b = mote(Mote::Petal, kPaper, al(kPaper, 0), .25f, .08f * s, 1.4f, 1, 5); b.spin = 6; b.drag = 2.2f; b.grav = 1.4f; b.curl = .5f; b.cone = 1.2f; b.wind = .9f; b.flags = kLit; return b; }
Burst tusche(float s) { Burst b = mote(Mote::Ink, kInk, al(kInk, 0), 0, .09f * s, .6f, 2, 7); b.grav = 8; b.cone = 1.1f; b.stretch = .02f; b.wind = 0; return b; }
std::shared_ptr<const PropMesh> kite() { static const auto M = [] { auto p = std::make_shared<PropMesh>(); p->id = "relikt.drache"; Geo g; Kit k(g, {}, 5); k.collide = false; const V3 n{.55f, 0, 0}, t{-.75f, 0, 0}, l{-.05f, .42f, 0}, r{-.05f, -.42f, 0}, up{0, 0, .001f}; k.triFace(Mat::Paper, n, l, t, kPaper); k.triFace(Mat::Paper, n, t, r, kPaper * .95f); k.triFace(Mat::Paper, n - up, t - up, l - up, kPaper * .9f); k.triFace(Mat::Paper, n - up, r - up, t - up, kPaper * .9f);
	k.path(Mat::Timber, {n, t}, .012f, 4, kInk); k.path(Mat::Timber, {l, r}, .010f, 4, kInk); k.sphere(Mat::Glow, {.12f, .12f, .012f}, {.06f, .05f, .004f}, 8, hex(0x8fdcff)); k.sphere(Mat::Glow, {.12f, -.12f, .012f}, {.06f, .05f, .004f}, 8, hex(0x8fdcff)); for (int i = 0; i < 3; ++i) k.path(Mat::Cloth, {t, t + V3{-.3f, .1f * float(i - 1), -.05f}, t + V3{-.7f, .22f * float(i - 1), .04f}, t + V3{-1.1f, .3f * float(i - 1), -.06f}}, .022f, 4, hex(0x3a4270), .006f); p->lod.push_back(std::move(g)); p->upTo.push_back(1e9f); p->bound(); return std::shared_ptr<const PropMesh>(p); }(); return M; }
void klinge(Ctx& c, Hand& H, const Blade& B, bool sw, float dt) { FxKit& F = c.F; H.tr[0].span = .16f; if (H.hot > 0) { H.tr[0].draw(F, al(kPaper, .7f * H.hot), al(kPaper, 0), 1.2f, Paint::Veil); H.tr[0].draw(F, al(c.P.main, .9f * H.hot), al(c.P.main, 0), 2.2f, Paint::Needle); } if (sw ? F.every(H.acc[0], 14, dt) : F.every(H.acc[2], .8f, dt)) F.burst(B.b, kUp, 1, fetzen(.7f)); }
void treffer(Ctx& c, V3 p, V3 d, float s) { FxKit& F = c.F; F.arc(p, d, kUp, 1.1f, .2f, 1.0f * s, .3f, .2f, kInk, .1f, Paint::SlashInk); F.arc(p, d, -kUp, .8f, .2f, .8f * s, .14f, .16f, c.P.main, 2.4f, Paint::Slash); F.burst(p, kUp - d * .3f, int(8 * s), fetzen(1)); F.burst(p, -d, int(6 * s), tusche(1)); F.blink(p, c.P.main, 4, 1.6f, .15f); }
void los(Ctx& c, const ArmCue& q) { FxKit& F = c.F; const V3 g = F.onGround(q.p), d = level(q.d); F.flare(q.p, 1.4f, .12f, c.P.hot); for (int i = 0; i < 3; ++i) F.ring(q.p + q.d * (.5f + .5f * float(i)), q.d, .2f, 1.2f + .4f * float(i), .2f, .25f + .05f * float(i), al(kPaper, .8f), 1.3f, Paint::RingInk); F.burst(q.p, q.d + kUp * .4f, 46, fetzen(1.2f)); F.burst(q.p, q.d, 14, tusche(1.2f)); F.arc(q.p, kUp, d, 1.6f, .3f, 2.2f, .4f, .3f, kInk, .1f, Paint::SlashInk); F.shape(Form::Card, int(Paint::Glow), 0, q.p, .6f, 2.6f, .3f, al(c.P.main, .8f), al(c.P.main, 0), 2.2f); F.decal(g, 1.8f, 4, al(kInk, .7f), al(kInk, .2f), Paint::Scorch, yawOf(d), .1f); F.dust(g, 1.4f, 8, kPaper); for (float sg : {-1.f, 0.f, 1.f}) { const V3 o = rot(qYaw(sg * .3f), d); F.beam(q.p + o, q.p + o * 9, 1.1f, .5f, al(kPaper, .5f), 1.2f, Paint::WindLines).arg[0] = .1f; } F.kick(.3f, q.d, 2); F.play("hueter.wurf", q.p, 1, 1.3f); }
void schuss(Ctx& c, const ArmShot& s, Seen& S, float dt) {
	FxKit& F = c.F; const V3 d = norm(s.v, {1, 0, 0}), w = norm(cross(d, kUp), side(d)); const Player& Q = c.X.g.players[size_t(std::clamp(s.pl, 0, int(c.X.g.players.size()) - 1))]; const V3 hand = Q.m.p + kUp * 1.35f;
	c.X.st.put(kite(), Xf{s.p, lookQuat(d, kUp) * Quat::axis({1, 0, 0}, .5f * std::sin(s.t * 9 + float(s.part)))}, {}, 0x44520000u + s.id, {1.7f, 1.7f, 1.7f}); F.lamp(s.p, c.P.main, 6, 1.5f);
	std::vector<V3> cord; for (int i = 0; i <= 10; ++i) { const float u = float(i) / 10; cord.push_back(mix(hand, s.p, u) - kUp * ((s.back ? .15f : 1.1f) * std::sin(u * kPi)) + w * (.12f * std::sin(u * 9 + s.t * 14))); } F.band(cord, s.back ? .09f : .06f, al(c.P.hot, s.back ? 1.f : .8f), al(c.P.main, .6f), s.back ? 2.6f : 1.6f, Paint::Needle); // die Schnur: beim Einholen straff und hell
	S.wake.span = .22f; S.wake.add(s.p - w * .7f, s.p + w * .7f, c.X.st.clock); S.wake.draw(F, al(kPaper, .55f), al(c.P.main, 0), 1.3f, Paint::Veil); for (int i = 0; i < 2 && F.every(S.acc[0], 34, dt); ++i) F.burst(s.p - d * .6f + w * F.rng.range(-.6f, .6f), -d, 1, i ? tusche(.7f) : fetzen(.9f)); F.hold(Form::Card, int(Paint::Glow), 0, s.p, 1.6f, .3f, al(c.P.main, .5f), 1.8f);
	if (s.back && !S.back) { S.back = true; F.ring(s.p, d, .3f, 2.4f, .3f, .3f, c.P.hot, 2.4f, Paint::RingInk); F.flare(s.p, 1.6f, .12f, c.P.hot); F.burst(s.p, kUp, 16, fetzen(1.2f)); F.kick(.16f, d); F.play("hueter.schwung", s.p, .8f, 1.5f); } // der Ruck an der Schnur
}
void beruehrt(Ctx& c, const ArmCue& q) { FxKit& F = c.F; const V3 d = norm(q.d, {1, 0, 0}), w = norm(cross(d, kUp), side(d)); F.beam(q.p - w * 1.1f, q.p + w * 1.1f, .5f, .22f, kInk, .1f, Paint::SlashInk); F.beam(q.p - w * 1.2f, q.p + w * 1.2f, .14f, .18f, c.P.hot, 2.8f, Paint::Needle); F.burst(q.p, kUp, 8, fetzen(1.1f)); F.burst(q.p, d, 6, tusche(1.1f)); F.blink(q.p, c.P.main, 5, 2, .15f); F.kick(.14f, d); }
} // namespace drache

// ================================================================== Scherbenflug (Skerrin): Glas, praezise, zweimal
namespace glas {
Burst scherbe(const Pal& P, float s) { Burst b = mote(Mote::Shard, P.main, al(P.cold, 0), 1.6f, .07f * s, 1.0f, 3, 10); b.spin = 9; b.grav = 8; b.drag = 1; b.cone = 1.0f; return b; }
Burst glanz(const Pal& P, float s) { Burst b = mote(Mote::Star, P.hot, al(P.cold, 0), 3.2f, .07f * s, .9f, .2f, 1.5f); b.grav = -.5f; b.drag = 2; b.curl = .3f; b.radius = .3f * s; return b; }
void klinge(Ctx& c, Hand& H, const Blade& B, bool sw, float dt) { FxKit& F = c.F; H.tr[0].span = .14f; if (H.hot > 0) { H.tr[0].draw(F, al(c.P.main, .8f * H.hot), al(c.P.cold, 0), 2, Paint::Slash); H.tr[0].draw(F, al(c.P.hot, .9f * H.hot), al(c.P.main, 0), 2.6f, Paint::Rays); } if (sw ? F.every(H.acc[0], 16, dt) : F.every(H.acc[2], 1.2f, dt)) F.burst(mix(B.a, B.b, F.rng.f()), kUp, 1, glanz(c.P, .6f)); }
void treffer(Ctx& c, V3 p, V3 d, float s) { FxKit& F = c.F; F.flare(p, 1.0f * s, .1f, c.P.hot, 3.4f); F.shape(Form::Card, int(Paint::Star), 0, p, .3f, 1.6f * s, .22f, c.P.hot, al(c.P.main, 0), 3); F.burst(p, kUp - d * .4f, int(12 * s), scherbe(c.P, 1)); F.burst(p, kUp, int(4 * s), glanz(c.P, 1)); F.blink(p, c.P.main, 6, 2.4f, .15f); }
void los(Ctx& c, const ArmCue& q) { FxKit& F = c.F; F.flare(q.p, 1.8f, .12f, c.P.hot, 3.4f); F.ring(q.p + q.d * .5f, q.d, .15f, 1.6f, .22f, .22f, c.P.main, 2.2f, Paint::RingInk); F.beam(q.p, q.p + norm(q.d) * 20, .5f, .3f, c.P.hot, 3, Paint::Needle).arg[0] = .1f; F.kick(.3f, q.d, 2); F.play("ton.glocke", q.p, .9f, 1.8f); }
void schuss(Ctx& c, const ArmShot& s, Seen&, float) { FxKit& F = c.F; const V3 d = norm(s.v, {1, 0, 0}); holdBeam(F, s.p - d * 5, s.p + d * .6f, .7f, .2f, c.P.main, 2.6f, Paint::BeamHot); holdBeam(F, s.p - d * 7, s.p + d * .8f, .2f, .2f, c.P.hot, 3.6f, Paint::Needle); F.hold(Form::Card, int(Paint::Star), 0, s.p, 1.3f, .3f, c.P.hot, 3.4f); F.lamp(s.p, c.P.main, 10, 2.6f); F.burst(s.p - d * F.rng.range(0, 3), kUp, 2, glanz(c.P, .8f)); }
void feld(Ctx& c, const ArmField& f, Seen& S, float dt) {
	FxKit& F = c.F; if (f.part != 1 || f.wait <= 0) return; const float u = sat(f.wait / .85f), t = c.X.st.now(); holdRing(F, f.p + kUp * .1f, 2.7f * (.35f + .65f * u), .18f, .3f, al(c.P.hot, .9f), 2, Paint::RingInk); F.lamp(f.p + kUp * 2, c.P.cold, 9, 1.6f * (1 - u));
	for (int i = 0; i < 9; ++i) { const float a = kTau * float(i) / 9 + t * .8f; const V3 o = ringAt({}, a, 1), top = f.p + o * (1.6f + 1.2f * u) + kUp * (3.2f + 4.5f * u); holdBeam(F, top + kUp * 1.3f + o * .3f, top, .34f, .3f, al(c.P.main, 1 - u * .6f), 2.4f, Paint::Needle); F.hold(Form::Card, int(Paint::Star), 0, top, .5f, .3f, c.P.hot, 3); } if (F.every(S.acc[0], 20, dt)) F.burst(f.p + kUp * (4 + 4 * u) + ringAt({}, F.rng.range(0, kTau), 2), -kUp, 1, glanz(c.P, 1)); // die Scherben haengen ueber dem Ziel und sinken
}
void beruehrt(Ctx& c, const ArmCue& q) { c.F.flare(q.p, 1.1f, .1f, c.P.hot, 3.4f); c.F.shape(Form::Card, int(Paint::Star), 0, q.p, .3f, 1.8f, .2f, c.P.hot, al(c.P.main, 0), 3); c.F.burst(q.p, q.d, 12, scherbe(c.P, 1.2f)); c.F.kick(.15f, q.d); }
void schluss(Ctx& c, const ArmCue& q) {
	FxKit& F = c.F; if (q.part != 1) return; const V3 p = F.onGround(q.p); for (int i = 0; i < 9; ++i) { const V3 o = ringAt({}, kTau * float(i) / 9, 1); F.beam(p + o * 1.8f + kUp * 8, p + o * (.4f + .25f * float(i % 3)), .5f, .22f, c.P.hot, 3.2f, Paint::Needle).arg[0] = .25f; F.spikes(p + o * (.5f + .3f * float(i % 3)), kUp + o * .55f, 1, 2.0f + .5f * float(i % 2), .15f, 1.5f, c.P.main, FxKit::Crystal, c.P.hot, 1.4f); }
	F.flare(p + kUp, 3.6f, .14f, c.P.hot, 3.6f); F.shape(Form::Card, int(Paint::Star), 0, p + kUp * 1.2f, 1, 6, .3f, c.P.hot, al(c.P.main, 0), 3); F.ring(p + kUp * .1f, kUp, .5f, 5, 1.1f, .45f, c.P.main, 2, Paint::Shockwave); F.cracks(p, 2.8f, 4, c.P.cold); Burst b = scherbe(c.P, 1.5f); b.v0 = 5; b.v1 = 14; b.cone = .9f; b.floor = p.z; F.burst(p + kUp * .4f, kUp, 80, b);
	F.push(p, 10); F.kick(.62f, -kUp, 3); F.stop(.07f); F.flash(c.P.hot, .08f); F.blink(p + kUp * 2, c.P.main, 16, 5, .35f); F.play("krug.bruch", p, 1, 1.1f); F.after(.35f, [=, P = c.P](FxKit& k) { Burst g = glanz(P, 1.3f); g.radius = 2.2f; g.life = 2; k.burst(p + kUp * .5f, kUp, 36, g); });
}
} // namespace glas

// ================================================================== Rauh und Reif: gezacktes Eis sofort, glatter Reif spaeter
namespace reif {
Burst schnee(const Pal& P, float s) { Burst b = mote(Mote::Snow, P.hot, al(P.main, 0), 1.2f, .05f * s, 1.6f, .5f, 3); b.drag = 2; b.grav = .8f; b.curl = .5f; b.cone = 1.2f; b.wind = .8f; return b; }
Burst splitter(const Pal& P, float s) { Burst b = mote(Mote::Shard, P.main, al(P.cold, 0), 1.3f, .07f * s, .9f, 3, 9); b.spin = 8; b.grav = 9; b.cone = 1.0f; return b; }
void klinge(Ctx& c, Hand& H, const Blade& B, bool sw, float dt) { FxKit& F = c.F; H.tr[0].span = .14f; H.tr[1].span = .30f; if (H.hot > 0) { H.tr[0].draw(F, al(c.P.cold, .9f * H.hot), al(c.P.cold, 0), 2, Paint::Slash); H.tr[1].draw(F, al(c.P.hot, .7f * H.hot), al(c.P.main, 0), 1.5f, Paint::SlashWide); } // Rauh schneidet kurz und scharf, Reif zieht einen langen weissen Schleier
	if (sw) { for (int i = 0; i < 2 && F.every(H.acc[0], 30, dt); ++i) F.burst(i ? B.b : B.b2, norm(B.v, kUp), 1, i ? splitter(c.P, .8f) : schnee(c.P, .9f)); } else if (F.every(H.acc[2], 2, dt)) F.burst(B.b2, -kUp, 1, schnee(c.P, .6f)); }
void treffer(Ctx& c, V3 p, V3 d, float s) { FxKit& F = c.F; F.arc(p, d, kUp, 1.0f, .2f, 1.0f * s, .22f, .16f, c.P.cold, 2.4f, Paint::Slash); F.burst(p, kUp - d * .4f, int(9 * s), splitter(c.P, 1)); F.blink(p, c.P.main, 5, 2, .15f); const V3 g = F.onGround(p);
	F.after(.22f, [=, P = c.P](FxKit& k) { k.ring(p, d, .1f, 1.3f * s, .2f, .4f, al(P.hot, .8f), 1.6f, Paint::RingSoft); k.burst(p, kUp, int(8 * s), schnee(P, 1)); k.decal(g, .8f * s, 3, al(P.hot, .5f), al(P.main, .3f), Paint::FrostPatch, 0, .8f); }); } // der zweite Kopf antwortet spaeter
void los(Ctx& c, const ArmCue& q) { FxKit& F = c.F; F.flare(q.p, 1.5f, .12f, c.P.hot); F.burst(q.p, kUp, 16, schnee(c.P, 1.2f)); F.play("hueter.schwung", q.p, 1, .8f); }
void feld(Ctx& c, const ArmField& f, Seen& S, float dt) {
	FxKit& F = c.F; if (f.part != 1 || f.wait <= 0) return; const float u = 1 - sat(f.wait / 1.0f); { Shape& q = F.hold(Form::Decal, int(Paint::FrostPatch), 0, F.onGround(f.p), .6f + (f.r - .2f) * u, .3f, al(c.P.hot, .75f), 1); q.u = {1, 0, 0}; q.c1 = rgba(al(c.P.main, .5f)); } holdRing(F, F.onGround(f.p) + kUp * .08f, .5f + (f.r - .2f) * u, .16f, .3f, al(c.P.hot, .7f), 1.5f, Paint::RingSoft); F.lamp(f.p + kUp * .6f, c.P.main, 7, 1.0f * u);
	if (F.every(S.acc[0], 18, dt)) { Burst m = mote(Mote::Mist, al(c.P.hot, .22f), al(c.P.hot, 0), .3f, 1.1f, 1.5f, .1f, .5f); m.grow = 1.8f; m.radius = f.r * .9f * u; F.burst(f.p + kUp * .25f, kUp, 1, m); F.burst(f.p + ringAt({}, F.rng.range(0, kTau), F.rng.range(0, f.r * u)) + kUp * .1f, kUp, 1, schnee(c.P, .8f)); } // der Reif kriecht lautlos heran
}
void schluss(Ctx& c, const ArmCue& q) {
	FxKit& F = c.F; const V3 p = F.onGround(q.p); V3 d{1, 0, 0}; for (const ArmCue& o : c.X.g.mod.waffen.cues) if (o.sig == q.sig && o.note == ArmNote::Fire && o.pl == q.pl) d = level(o.d);
	if (q.part == 0) { recipe::frostField(F, p, c.P, 1.15f); for (int i = 0; i < 11; ++i) { const V3 o = ringAt({}, F.rng.range(0, kTau), F.rng.range(.2f, 2.6f)); F.spikes(p + o, kUp + d * .6f + o * .2f, 1, 1.6f + 1.6f * F.rng.f(), .2f, 1.3f, mix(c.P.cold, c.P.main, .4f), FxKit::Ice, c.P.hot, .9f); } F.burst(p + kUp * .5f, kUp + d, 50, splitter(c.P, 1.5f)); F.kick(.55f, d, 3); F.stop(.06f); F.flash(c.P.hot, .06f); F.play("hueter.bricht", p, 1, 1); return; }
	for (int i = 0; i < 26; ++i) { const V3 o = ringAt({}, kTau * float(i) / 26 + .2f * float(i % 3), 1.2f + 3.2f * float(i % 4) / 3); F.spikes(p + o, kUp + o * .12f, 1, 2.6f + .9f * float(i % 3), .08f, 1.6f, c.P.hot, FxKit::Ice, c.P.hot, 1.5f); } F.column(p, 8, .8f, .5f, c.P.hot, 3); F.ring(p + kUp * .1f, kUp, .8f, 6.4f, .6f, .5f, c.P.hot, 2, Paint::RingSoft); F.decal(p, 4.8f, 5, al(c.P.hot, .7f), al(c.P.main, .4f), Paint::FrostPatch, 0, 1);
	Burst n = schnee(c.P, 1.4f); n.v0 = 3; n.v1 = 9; n.life = 2.4f; F.burst(p + kUp * .6f, kUp, 70, n); F.push(p, 9); F.kick(.55f, kUp, 3); F.stop(.06f); F.flash(c.P.hot, .07f); F.blink(p + kUp * 2, c.P.main, 15, 5, .4f); F.play("ton.glocke", p, 1, 1.5f);
}
} // namespace reif

// ================================================================== Letzter Tanz (Frostine): Kufenspuren, ein Band, eine Drehung
namespace tanz {
Burst glitzer(const Pal& P, float s) { Burst b = mote(Mote::Snow, P.hot, al(P.main, 0), 2.2f, .04f * s, 1.5f, .5f, 3); b.drag = 2; b.grav = .6f; b.curl = .5f; b.cone = 1.2f; return b; }
void klinge(Ctx& c, Hand& H, const Blade& B, bool sw, float dt) { FxKit& F = c.F; H.tr[0].span = .3f; if (H.hot > 0) { H.tr[0].draw(F, al(c.P.cold, .7f * H.hot), al(c.P.cold, 0), 1.6f, Paint::BeamWeave); H.tr[0].draw(F, al(c.P.hot, H.hot), al(c.P.main, 0), 2.8f, Paint::Needle); } if (sw ? F.every(H.acc[0], 30, dt) : F.every(H.acc[2], 1.5f, dt)) F.burst(mix(B.a, B.b, F.rng.range(.4f, 1)), kUp, 1, glitzer(c.P, .8f)); }
void treffer(Ctx& c, V3 p, V3 d, float s) { FxKit& F = c.F; F.arc(p, kUp + d * .3f, d, 2.4f, .3f, 1.0f * s, .12f, .24f, c.P.hot, 2.8f, Paint::Needle).spin = 12; F.arc(p, kUp - d * .2f, d, 2.0f, .3f, .8f * s, .3f, .3f, c.P.cold, 1.6f, Paint::BeamWeave).spin = -9; F.burst(p, kUp, int(10 * s), glitzer(c.P, 1)); F.blink(p, c.P.main, 5, 2, .15f); } // eine kleine Drehung
void los(Ctx& c, const ArmCue& q) { FxKit& F = c.F; F.flare(q.p, 1.4f, .12f, c.P.hot); F.ring(q.p, q.d, .2f, 1.6f, .2f, .26f, c.P.cold, 1.8f, Paint::RingSoft); F.burst(q.p, q.d + kUp, 14, glitzer(c.P, 1.2f)); F.play("ton.harfe", q.p, 1, 1.5f); }
void feld(Ctx& c, const ArmField& f, Seen& S, float) {
	FxKit& F = c.F; if (f.part == 2) { if (f.wait > 0) holdRing(F, f.p + kUp * .1f, 3.0f * (.3f + .7f * sat(f.wait / .8f)), .14f, .3f, al(c.P.hot, .7f), 1.6f, Paint::RingInk); return; } if (f.wait > 0 || S.born) return; S.born = true;
	const V3 o{std::cos(f.ang), std::sin(f.ang), 0}, cen = f.p - o * 2.3f, from = F.onGround(cen + ringAt({}, f.ang - kTau * .4f, 2.3f)) + kUp * .12f, to = F.onGround(f.p) + kUp * .12f, d = norm(to - from, o); // ein Schritt: Kufenspur vom vorigen Sternpunkt hierher
	F.beam(from, to, .22f, 1.5f, c.P.hot, 2.8f, Paint::Needle).arg[0] = .06f; F.beam(from, to, 1.0f, .5f, al(c.P.main, .7f), 1.4f, Paint::WindLines).arg[0] = .06f; F.beam(from + kUp * 1.1f, to + kUp * 1.3f, .7f, .45f, c.P.cold, 1.7f, Paint::BeamWeave).arg[0] = .08f; // darueber das Band
	F.arc(to + kUp * 1.0f, kUp + d * .25f, d, 1.5f, .5f, 2.0f, .2f, .22f, c.P.hot, 3, Paint::Slash); F.shape(Form::Card, int(Paint::Glow), 0, to + kUp * 1.0f, 1.6f, .6f, .3f, al(c.P.main, .8f), al(c.P.main, 0), 2.2f); F.decal(to, 1.2f, 3.5f, al(c.P.hot, .6f), al(c.P.main, .3f), Paint::FrostPatch, f.ang, .9f);
	F.burst(to + kUp * .5f, kUp + d, 14, glitzer(c.P, 1.2f)); F.blink(to + kUp, c.P.main, 7, 2.5f, .2f); F.kick(.14f, d); F.play("hueter.schwung", to, .6f, 1.6f + .1f * float(f.id % 4));
}
void schluss(Ctx& c, const ArmCue& q) {
	FxKit& F = c.F; if (q.part != 2) return; const V3 p = F.onGround(q.p), hub = p + kUp * 1.1f; for (int i = 0; i < 3; ++i) { F.arc(hub + kUp * (.3f * float(i - 1)), kUp, ringAt({}, 2.1f * float(i), 1), 2.6f, .6f, 3.4f - .5f * float(i), .28f, .34f, i == 1 ? c.P.cold : c.P.hot, 2.8f, i == 1 ? Paint::BeamWeave : Paint::Slash).spin = (i % 2 ? -1.f : 1.f) * 14; }
	F.ring(p + kUp * .1f, kUp, .4f, 4.6f, .6f, .45f, c.P.main, 2, Paint::RingSoft); F.column(p, 6, .7f, .5f, c.P.hot, 2.8f); F.decal(p, 3.3f, 5.5f, al(c.P.hot, .7f), al(c.P.main, .4f), Paint::FrostPatch, 0, 1); for (int i = 0; i < 8; ++i) { const V3 o = ringAt({}, kTau * float(i) / 8, 1); F.spikes(p + o * 2.5f, kUp + o * .4f, 1, 1.5f, .1f, 1.2f, c.P.main, FxKit::Ice, c.P.hot, 1.2f); }
	Burst g = glitzer(c.P, 1.5f); g.v0 = 3; g.v1 = 9; g.orbit = 5; g.life = 2.4f; F.burst(hub, kUp, 70, g); F.push(p, 9); F.kick(.55f, {}, 3); F.stop(.06f); F.flash(c.P.hot, .06f); F.blink(hub + kUp, c.P.main, 15, 5, .4f); F.play("ton.glocke", p, 1, 1.3f);
}
} // namespace tanz

// ================================================================== Gletscherzunge (Firnvater): schwer, langsam, kalbt
namespace firn {
Burst brocken(const Pal& P, float s) { Burst b = mote(Mote::Shard, P.hot, al(P.main, 0), 1.2f, .09f * s, 1.0f, 3, 9); b.spin = 6; b.grav = 9; b.cone = 1.0f; b.flags = kLit; return b; }
Burst dunst(const Pal& P, float s) { Burst b = mote(Mote::Mist, al(P.hot, .3f), al(P.hot, 0), .3f, .8f * s, 1.6f, .2f, 1); b.grow = 2; b.radius = .6f * s; b.grav = -.1f; return b; }
std::shared_ptr<const PropMesh> block() { static const auto M = [] { auto p = std::make_shared<PropMesh>(); p->id = "relikt.eisblock"; Geo g; Kit k(g, {}, 5); k.collide = false; const Col ice = hex(0x8fc8f2), deep = hex(0x3f8fe0); k.box(Mat::Crystal, {0, 0, 0}, {1.0f, .8f, .95f}, ice, .28f, Quat::axis({1, 0, 0}, .2f)); k.box(Mat::Crystal, {.5f, .3f, .7f}, {.5f, .45f, .6f}, deep, .16f, Quat::axis({0, 1, 0}, .5f)); k.box(Mat::Crystal, {-.5f, -.4f, .55f}, {.45f, .4f, .7f}, ice * 1.1f, .14f, Quat::axis({0, 1, 1}, .7f)); k.box(Mat::Crystal, {.75f, -.3f, -.2f}, {.4f, .35f, .5f}, deep * 1.1f, .12f, Quat::axis({1, 1, 0}, .4f)); for (int i = 0; i < 5; ++i) k.sphere(Mat::Rock, {.9f * std::cos(1.3f * float(i)), .7f * std::sin(2.1f * float(i)), .5f * std::sin(1.7f * float(i))}, {.16f, .12f, .12f}, 6, hex(0x5a6066)); k.sphere(Mat::Glow, {0, 0, .1f}, {.5f, .4f, .5f}, 8, hex(0xdaf2ff)); p->lod.push_back(std::move(g)); p->upTo.push_back(1e9f); p->bound(); return std::shared_ptr<const PropMesh>(p); }(); return M; }
void klinge(Ctx& c, Hand& H, const Blade& B, bool sw, float dt) { FxKit& F = c.F; H.tr[0].span = .24f; if (H.hot > 0) { H.tr[0].draw(F, al(c.P.main, .8f * H.hot), al(c.P.dark, 0), 1.5f, Paint::SlashWide); H.tr[0].draw(F, al(c.P.hot, .7f * H.hot), al(c.P.main, 0), 1.4f, Paint::Wave); } if (sw) { for (int i = 0; i < 2 && F.every(H.acc[0], 30, dt); ++i) F.burst(mix(B.a, B.b, F.rng.range(.3f, 1)), norm(B.v, kUp), 1, brocken(c.P, .8f)); } else if (F.every(H.acc[2], 1.4f, dt)) { Burst d = mote(Mote::Drop, c.P.hot, al(c.P.main, 0), 1, .04f, .7f, 0, .2f); d.grav = 9; F.burst(mix(B.a, B.b, F.rng.f()), -kUp, 1, d); } } // sie taut
void treffer(Ctx& c, V3 p, V3 d, float s) { FxKit& F = c.F; F.ring(p, d, .2f, 1.3f * s, .4f, .28f, c.P.main, 1.6f, Paint::RingTear); F.debris(p, kUp - d * .5f, int(5 * s), 5, .12f, c.P.hot, FxKit::Ice, c.P.hot, .5f); F.burst(p, kUp - d * .3f, int(8 * s), brocken(c.P, 1)); F.burst(p, kUp, 2, dunst(c.P, .8f)); F.blink(p, c.P.main, 6, 2, .2f); const V3 g = F.onGround(p); F.decal(g, .9f * s, 3, al(c.P.hot, .5f), al(c.P.main, .3f), Paint::FrostPatch, 0, .8f); }
void los(Ctx& c, const ArmCue& q) { FxKit& F = c.F; const V3 g = F.onGround(q.p + level(q.d) * .9f); F.flare(q.p, 1.8f, .14f, c.P.hot); F.cracks(g, 2.4f, 4, c.P.main, yawOf(q.d)); F.debris(g + kUp * .5f, kUp + q.d, 8, 6, .2f, c.P.hot, FxKit::Ice, c.P.hot, .5f); F.dust(g, 1.6f, 10, hex(0xdaf2ff)); F.kick(.4f, q.d, 2); F.play("hueter.bricht", q.p, 1, .7f); }
void schuss(Ctx& c, const ArmShot& s, Seen& S, float dt) {
	FxKit& F = c.F; const V3 d = level(s.v), w = side(d); S.roll += dt; c.X.st.put(block(), Xf{s.p + kUp * (1.1f + .05f * std::sin(S.roll * 23)), qYaw(yawOf(d)) * Quat::axis({0, 1, 0}, .12f * std::sin(S.roll * 7)) * Quat::axis({1, 0, 0}, .08f * std::sin(S.roll * 5))}, {}, 0x45490000u + s.id, {1.15f, 1.15f, 1.15f}); F.lamp(s.p + kUp * 1.5f, c.P.main, 12, 2.4f);
	S.wake.span = .7f; S.wake.add(s.p - w * 1.5f + kUp * .06f, s.p + w * 1.5f + kUp * .06f, c.X.st.clock); S.wake.draw(F, al(c.P.hot, .6f), al(c.P.main, 0), 1.1f, Paint::DustWall); for (int i = 0; i < 4 && F.every(S.acc[0], 90, dt); ++i) F.burst(s.p + w * F.rng.range(-1.4f, 1.4f) + d * 1.0f + kUp * .2f, kUp + d * .6f + w * F.rng.range(-1, 1), 1, brocken(c.P, 1.3f));
	if (F.every(S.acc[1], 9, dt)) { F.decal(s.p - d * .6f, 1.7f, 5, al(c.P.hot, .65f), al(c.P.main, .35f), Paint::FrostPatch, yawOf(d), .9f); F.burst(s.p + kUp * .4f, kUp, 2, dunst(c.P, 1.6f)); F.push(s.p, 7, .9f); F.kick(.12f); } if (F.every(S.acc[2], 5, dt)) F.play("hueter.mahlen", s.p, .6f, .7f);
}
void beruehrt(Ctx& c, const ArmCue& q) {
	FxKit& F = c.F; if (q.note != ArmNote::Burst) { F.burst(q.p, kUp + q.d, 10, brocken(c.P, 1.2f)); F.flare(q.p, .9f, .1f, c.P.hot); F.kick(.16f, q.d); return; } const V3 p = F.onGround(q.p), d = level(q.d); // der Block kalbt
	recipe::frostField(F, p, c.P, 1.35f); F.debris(p + kUp * 1.2f, kUp + d * .4f, 18, 9, .42f, hex(0x9fd0f4), FxKit::Ice, c.P.hot, .6f); F.plates(p, 12, 2.6f, 6, hex(0x8fc8f2), FxKit::Ice, c.P.hot, .5f); F.column(p, 7, 2.4f, .5f, c.P.main, 2); F.ring(p + kUp * .12f, kUp, .6f, 6.2f, 1.5f, .5f, c.P.hot, 1.8f, Paint::Shockwave); F.burst(p + kUp, kUp, 60, brocken(c.P, 2)); F.burst(p + kUp * .5f, kUp, 12, dunst(c.P, 3));
	for (int i = 0; i < 7; ++i) { const V3 o = ringAt({}, kTau * float(i) / 7 + .3f, 1); F.spikes(p + o * (1 + .5f * float(i % 2)), kUp + o * .5f, 1, 2.2f + .8f * float(i % 3), .25f, 2.2f, hex(0x8fc8f2), FxKit::Ice, c.P.hot, .8f); } F.push(p, 12, 1.4f); F.kick(.68f, d, 3); F.stop(.08f); F.flash(c.P.hot, .08f); F.blink(p + kUp * 2, c.P.main, 18, 5, .5f); F.play("hueter.einschlag", p, 1, .75f);
}
} // namespace firn

// ================================================================== Schlackenfaust (Schlacke): Glut, die bleibt
namespace glutfaust {
Burst funke(const Pal& P, float s) { Burst b = mote(Mote::Ember, P.hot, al(P.main, 0), 3, .036f * s, 1.3f, 1, 5); b.grav = -.6f; b.drag = 1.3f; b.curl = .5f; b.cone = .9f; b.lifeVar = .6f; return b; }
Burst flamme(const Pal& P, float s) { Burst b = mote(Mote::Flame, P.main, al(P.cold, 0), 2.4f, .34f * s, .7f, .5f, 1.8f); b.grow = .5f; b.grav = -2; b.drag = 1; b.cone = .3f; b.radius = .1f; return b; }
Burst russ(const Pal& P, float s) { Burst b = mote(Mote::Smoke, al(P.dark, .7f), al(P.dark, 0), 0, .5f * s, 2.2f, .4f, 1.2f); b.grow = 2.4f; b.grav = -.5f; b.drag = 1.5f; b.spin = .6f; b.flags = kLit; return b; }
void klinge(Ctx& c, Hand& H, const Blade& B, bool sw, float dt) { FxKit& F = c.F; H.tr[0].span = .24f; if (H.hot > 0) { H.tr[0].draw(F, al(c.P.dark, .85f * H.hot), al(c.P.dark, 0), .1f, Paint::SlashInk); H.tr[0].draw(F, al(c.P.main, H.hot), al(c.P.main, 0), 2.6f, Paint::Flame); } if (sw) { for (int i = 0; i < 3 && F.every(H.acc[0], 44, dt); ++i) F.burst(B.b, norm(B.v, kUp), 1, funke(c.P, 1)); } else if (F.every(H.acc[2], 3, dt)) F.burst(B.x.at({.73f, 0, .1f}), kUp, 1, funke(c.P, .7f)); F.lamp(B.x.at({.73f, 0, 0}), c.P.main, 3.5f, .8f); }
void treffer(Ctx& c, V3 p, V3 d, float s) { FxKit& F = c.F; F.flare(p, 1.2f * s, .12f, c.P.hot, 3.2f); F.ring(p, d, .2f, 1.3f * s, .4f, .26f, c.P.main, 2, Paint::RingTear); F.debris(p, kUp - d * .5f, int(5 * s), 6, .11f, hex(0x3a3638), FxKit::Cinder, c.P.main, 1.2f); F.burst(p, kUp - d * .3f, int(14 * s), funke(c.P, 1.2f)); F.burst(p, kUp, 2, russ(c.P, .8f)); F.blink(p, c.P.main, 7, 3, .25f); const V3 g = F.onGround(p); F.decal(g, .8f * s, 3.5f, al(c.P.dark, .8f), al(c.P.main, .7f), Paint::Scorch, 0, 1.4f); }
void los(Ctx& c, const ArmCue& q) { c.F.flare(q.p, 1.8f, .14f, c.P.hot, 3.4f); c.F.burst(q.p, kUp, 20, funke(c.P, 1.4f)); }
void feld(Ctx& c, const ArmField& f, Seen& S, float dt) {
	FxKit& F = c.F; if (f.part != 0) return; const float t = c.X.st.now(), u = sat(f.t / f.life), on = sat(f.t * 6) * (1 - .5f * u * u), fl = .8f + .2f * std::sin(t * 13) * std::sin(t * 7.3f);
	{ Shape& q = F.hold(Form::Decal, int(Paint::Scorch), 0, f.p, f.r * 1.1f, .2f, al(c.P.main, .85f * on), 1.9f * fl); q.u = {1, 0, 0}; q.c1 = rgba(al(c.P.dark, .9f)); } { Shape& q = F.hold(Form::Decal, int(Paint::Crack), 0, f.p, f.r * 1.2f, .3f, al(c.P.hot, on), 2.6f * fl); q.u = yawDir(1.3f); q.c1 = rgba(al(c.P.main, .8f)); } holdRing(F, f.p + kUp * .08f, f.r, .3f, .3f, al(c.P.main, .7f * on), 1.6f, Paint::RingTear); F.lamp(f.p + kUp * .8f, c.P.main, 12, 2.6f * on * fl);
	for (int i = 0; i < 4 && F.every(S.acc[0], 46 * on, dt); ++i) { const V3 g = ringAt(f.p, F.rng.range(0, kTau), f.r * std::sqrt(F.rng.f())); F.burst(g + kUp * .15f, kUp, 1, i % 3 == 0 ? flamme(c.P, 1.2f) : funke(c.P, 1.2f)); } if (F.every(S.acc[1], 3.2f, dt)) { const V3 g = ringAt(f.p, F.rng.range(0, kTau), f.r * .7f * F.rng.f()); F.flare(g + kUp * .3f, 1.2f, .12f, c.P.hot, 3); F.burst(g + kUp * .2f, kUp, 8, funke(c.P, 1.6f)); F.ring(g + kUp * .1f, kUp, .1f, .9f, .2f, .3f, c.P.hot, 2, Paint::RingSoft); } // Blasen platzen
	if (F.every(S.acc[2], 2.2f, dt)) { F.burst(f.p + kUp * .6f, kUp, 2, russ(c.P, 2)); F.warp(f.p + kUp * .8f, f.r * .5f, f.r * 1.1f, .5f, .5f); }
}
void beruehrt(Ctx& c, const ArmCue& q) { if (q.note == ArmNote::Tick) return; c.F.burst(q.p, kUp, 5, funke(c.P, 1)); }
void schluss(Ctx& c, const ArmCue& q) {
	FxKit& F = c.F; const V3 p = F.onGround(q.p); V3 d{1, 0, 0}; for (const ArmCue& o : c.X.g.mod.waffen.cues) if (o.sig == q.sig && o.note == ArmNote::Fire && o.pl == q.pl) d = level(o.d);
	if (q.part == 1) { recipe::impact(F, p, d, c.P, 1.25f); F.column(p, 6.5f, 2, .5f, c.P.main, 2.4f); Burst e = funke(c.P, 1.8f); e.v0 = 5; e.v1 = 13; e.grav = 5; e.life = 1.6f; F.burst(p + kUp * .4f, kUp, 90, e); F.debris(p + kUp * .5f, kUp + d * .3f, 12, 9, .3f, hex(0x3a3638), FxKit::Cinder, c.P.main, 1.4f); F.burst(p + kUp, kUp, 8, russ(c.P, 2.4f)); F.play("kraft.glut", p, 1, .9f); F.play("hueter.einschlag", p, .9f, .9f); return; } // der Abstich
	F.ring(p + kUp * .1f, kUp, q.k * .6f, q.k + 2.2f, 1.1f, .5f, c.P.main, 1.9f, Paint::Shockwave); F.plates(p, 12, q.k * .8f, 4, hex(0x3a3638), FxKit::Cinder, c.P.main, 1.2f); F.burst(p + kUp * .3f, kUp, 40, funke(c.P, 2)); F.burst(p + kUp * .5f, kUp, 10, russ(c.P, 3)); F.decal(p, q.k * 1.1f, 7, al(c.P.dark, .9f), al(c.P.main, .35f), Paint::Scorch, .7f, .9f); F.kick(.4f, kUp, 2); F.blink(p + kUp, c.P.main, 14, 4, .4f); F.play("hueter.platzt", p, .9f, .8f); // die Schlacke erstarrt
}
} // namespace glutfaust

// ================================================================== Schleierschnitt (Aschenbraut): Asche, Glutsaum, ein Schleier
namespace schleier {
Burst glut(const Pal& P, float s) { Burst b = mote(Mote::Ember, P.main, al(P.cold, 0), 2.8f, .034f * s, 1.5f, .5f, 3); b.grav = -.9f; b.drag = 1.5f; b.curl = .6f; b.cone = 1.0f; b.lifeVar = .6f; return b; }
Burst asche(const Pal& P, float s) { Burst b = mote(Mote::Smoke, al(P.cold, .45f), al(P.cold, 0), 0, .30f * s, 1.8f, .3f, 1.2f); b.grow = 1.6f; b.grav = -.3f; b.drag = 1.6f; b.spin = .5f; b.flags = kLit; return b; }
Burst fetzen(const Pal& P, float s) { Burst b = mote(Mote::Petal, P.cold, al(P.main, 0), .5f, .10f * s, 1.6f, 1, 4); b.spin = 5; b.drag = 2.4f; b.grav = .8f; b.curl = .6f; b.cone = 1.2f; b.flags = kLit; return b; }
void klinge(Ctx& c, Hand& H, const Blade& B, bool sw, float dt) { FxKit& F = c.F; H.tr[0].span = .42f; if (H.hot > 0) { H.tr[0].draw(F, al(c.P.cold, .55f * H.hot), al(c.P.cold, 0), .5f, Paint::Veil); H.tr[0].draw(F, al(c.P.main, H.hot), al(c.P.main, 0), 2.8f, Paint::Flame); } if (sw) { for (int i = 0; i < 2 && F.every(H.acc[0], 32, dt); ++i) F.burst(mix(B.a, B.b, F.rng.range(.5f, 1)), norm(B.v, kUp), 1, i ? glut(c.P, 1) : asche(c.P, .5f)); } else if (F.every(H.acc[2], 2.5f, dt)) F.burst(mix(B.a, B.b, F.rng.range(.6f, 1)), kUp, 1, glut(c.P, .7f)); }
void treffer(Ctx& c, V3 p, V3 d, float s) { FxKit& F = c.F; F.arc(p, kUp + d * .2f, d, 1.3f, .2f, 1.3f * s, .5f, .34f, al(c.P.cold, .7f), .6f, Paint::Veil); F.arc(p, kUp - d * .1f, d, 1.1f, .2f, 1.1f * s, .10f, .2f, c.P.main, 2.8f, Paint::Flame); F.burst(p, kUp - d * .3f, int(6 * s), fetzen(c.P, 1)); F.burst(p, kUp, int(8 * s), glut(c.P, 1)); F.blink(p, c.P.main, 5, 2, .15f);
	F.after(.38f, [=, P = c.P](FxKit& k) { k.flare(p, .9f * s, .12f, P.hot); k.column(p - kUp * .6f, 1.8f * s, .35f, .4f, P.main, 2.4f); k.burst(p, kUp, int(10 * s), glut(P, 1.3f)); k.blink(p, P.main, 5, 2.4f, .2f); }); } // was der Schleier gestreift hat, flammt nach
void los(Ctx& c, const ArmCue& q) { FxKit& F = c.F; F.flare(q.p, 1.6f, .14f, c.P.hot); F.arc(q.p, kUp, level(q.d), 1.4f, .4f, 3, .9f, .4f, al(c.P.cold, .7f), .6f, Paint::Veil); F.burst(q.p, q.d + kUp * .4f, 20, fetzen(c.P, 1.2f)); F.burst(q.p, q.d, 14, glut(c.P, 1.2f)); F.kick(.3f, q.d, 2); F.play("hueter.schwung", q.p, 1, .7f); F.play("ton.chor", q.p, .6f, 1.2f); }
void feld(Ctx& c, const ArmField& f, Seen& S, float dt) {
	FxKit& F = c.F; const V3 d = level(f.v), w = side(d), g = F.onGround(f.p); const float t = c.X.st.now(), u = sat(f.t / f.life), on = sat(f.t * 8);
	for (int i = 0; i < 3; ++i) { const float h = 2.6f - .5f * float(i), bow = .5f * std::sin(t * 3 + float(i) * 2); holdBeam(F, g - w * f.r + kUp * (h * .5f + .1f) - d * (.5f * float(i) + bow * .3f), g + w * f.r + kUp * (h * .5f + .1f) - d * (.5f * float(i) - bow * .3f), h, .3f, al(c.P.cold, (.5f - .12f * float(i)) * on), .5f, Paint::Veil); } // drei Lagen Schleier, quer zur Fahrt
	holdBeam(F, g - w * (f.r + .1f) + kUp * .12f, g + w * (f.r + .1f) + kUp * .12f, .5f + .5f * u, .3f, al(c.P.main, on), 2.6f + u, Paint::Flame); holdBeam(F, g - w * f.r + kUp * 2.7f, g + w * f.r + kUp * 2.7f, .16f, .3f, al(c.P.hot, .8f * on), 2.4f, Paint::Needle); F.lamp(g + kUp * 1.2f, c.P.main, 10, 2 + 2 * u);
	S.wake.span = .8f; S.wake.add(g - w * f.r + kUp * .06f, g + w * f.r + kUp * .06f, c.X.st.clock); S.wake.draw(F, al(c.P.dark, .7f), al(c.P.main, .2f), .5f, Paint::DustWall); for (int i = 0; i < 4 && F.every(S.acc[0], 80, dt); ++i) F.burst(g + w * F.rng.range(-f.r, f.r) + kUp * F.rng.range(.1f, 2.6f), kUp - d * .4f, 1, i % 2 ? glut(c.P, 1.2f) : (i ? fetzen(c.P, 1) : asche(c.P, 1.2f))); if (F.every(S.acc[1], 7, dt)) F.decal(g - d * .6f, 1.6f, 5, al(c.P.dark, .8f), al(c.P.main, .4f), Paint::Scorch, yawOf(d), .9f);
}
void beruehrt(Ctx& c, const ArmCue& q) {
	FxKit& F = c.F; if (q.note == ArmNote::Impact) { F.ring(q.p, kUp, 1.3f, .5f, .5f, 1.0f, al(c.P.cold, .8f), .7f, Paint::RingSoft); F.ring(q.p - kUp * .5f, kUp, 1.0f, .6f, .12f, 1.0f, c.P.main, 2.6f, Paint::RingInk); F.burst(q.p, kUp, 8, glut(c.P, 1)); F.burst(q.p, kUp, 3, fetzen(c.P, 1)); F.kick(.12f, q.d); return; } if (q.note != ArmNote::Burst) return; // gestreift: der Schleier legt sich um
	const V3 p = F.onGround(q.p); F.column(p, 7, 1.2f, .6f, c.P.main, 2.8f); F.column(p, 4.5f, .5f, .5f, c.P.hot, 3.4f); F.flare(p + kUp * 1.2f, 3, .16f, c.P.hot, 3.4f); F.ring(p + kUp * .1f, kUp, .4f, 4.2f, .9f, .5f, c.P.main, 2.2f, Paint::Shockwave); F.ring(p + kUp * 1.2f, kUp, 2.2f, .3f, .5f, .45f, al(c.P.cold, .8f), .7f, Paint::RingSoft); F.decal(p, 2.6f, 7, al(c.P.dark, .9f), al(c.P.main, .6f), Paint::Scorch, 0, 1.3f); F.cracks(p, 2.2f, 4, c.P.main);
	Burst e = glut(c.P, 1.8f); e.v0 = 3; e.v1 = 11; e.life = 2; F.burst(p + kUp * .5f, kUp, 70, e); Burst fl = mote(Mote::Flame, c.P.main, al(c.P.cold, 0), 2.6f, .5f, .8f, 1, 4); fl.grav = -3; fl.cone = .5f; fl.radius = .5f; F.burst(p + kUp * .3f, kUp, 16, fl); F.burst(p + kUp, kUp, 8, asche(c.P, 2.4f)); F.burst(p + kUp * 1.5f, kUp, 14, fetzen(c.P, 1.4f));
	F.push(p, 9); F.kick(.55f, kUp, 3); F.stop(.06f); F.flash(c.P.main, .07f); F.blink(p + kUp * 2, c.P.main, 16, 5, .45f); F.play("kraft.glut", p, 1, 1.1f); F.play("hueter.platzt", p, .8f, 1.2f);
}
void schluss(Ctx& c, const ArmCue& q) { FxKit& F = c.F; const V3 p = F.onGround(q.p); F.flare(p + kUp * 1.3f, 2.4f, .2f, c.P.main, 3); F.burst(p + kUp * 1.3f, kUp, 40, fetzen(c.P, 1.5f)); F.burst(p + kUp, kUp, 30, glut(c.P, 1.5f)); F.burst(p + kUp, kUp, 8, asche(c.P, 2)); F.ring(p + kUp * .1f, kUp, 2.6f, .4f, .5f, .5f, c.P.main, 2, Paint::RingTear); F.play("ton.chor", p, .7f, .8f); } // der Schleier verglueht
} // namespace schleier

// ================================================================== Erster Amboss (Vharok): Weissglut, jedes Mal eine andere Waffe
namespace esse {
Burst funke(const Pal& P, float s) { Burst b = mote(Mote::Ember, P.hot, al(P.main, 0), 3.4f, .034f * s, 1.2f, 3, 9); b.grav = 9; b.drag = .6f; b.cone = 1.0f; b.stretch = .03f; b.lifeVar = .6f; return b; }
Burst zunder(const Pal& P, float s) { Burst b = mote(Mote::Smoke, al(P.dark, .6f), al(P.dark, 0), 0, .5f * s, 2, .4f, 1.2f); b.grow = 2.2f; b.grav = -.5f; b.drag = 1.5f; b.flags = kLit; return b; }
void klinge(Ctx& c, Hand& H, const Blade& B, bool sw, float dt) { FxKit& F = c.F; H.tr[0].span = .2f; if (H.hot > 0) { H.tr[0].draw(F, al(c.P.main, .8f * H.hot), al(c.P.cold, 0), 2, Paint::SlashWide); H.tr[0].draw(F, al(c.P.hot, H.hot), al(c.P.main, 0), 3.4f, Paint::BeamHot); } if (sw) { for (int i = 0; i < 3 && F.every(H.acc[0], 50, dt); ++i) F.burst(B.b, norm(B.v, kUp), 1, funke(c.P, 1)); } else if (F.every(H.acc[2], 2, dt)) F.burst(B.x.at({.73f, 0, .11f}), kUp, 1, funke(c.P, .6f)); F.lamp(B.x.at({.73f, 0, .1f}), c.P.main, 3.5f, .9f); }
void treffer(Ctx& c, V3 p, V3 d, float s) { FxKit& F = c.F; F.flare(p, 1.3f * s, .1f, c.P.hot, 3.6f); F.shape(Form::Card, int(Paint::Star), 0, p, .4f, 2.4f * s, .2f, c.P.hot, al(c.P.main, 0), 3.2f); F.ring(p, d, .2f, 1.5f * s, .3f, .24f, c.P.main, 2.2f, Paint::Shockwave); Burst f = funke(c.P, 1.3f); f.floor = F.onGround(p).z; F.burst(p, kUp - d * .4f, int(22 * s), f); F.blink(p, c.P.main, 8, 3.4f, .2f); F.play("ton.amboss", p, .7f, 1.2f); } // ein Schlag auf den Amboss
void waffe(FxKit& F, const Pal& P, int var, V3 p, V3 d, float len, float w) { const V3 a = p - d * (len * .5f), b = p + d * (len * .5f); if (var == 0) { holdBeam(F, a, b, w * .35f, .3f, P.main, 2.6f, Paint::BeamHot); holdBeam(F, b - d * (w * 1.1f), b + d * (w * .7f), w * 2.6f, .3f, P.hot, 3.4f, Paint::BeamHot); holdBeam(F, b - d * (w * 1.3f), b + d * (w * .9f), w * 3.4f, .3f, al(P.main, .5f), 1.6f, Paint::Flame); } // Hammer: Stiel und Kopf
	else if (var == 1) { holdBeam(F, a, a + d * (len * .16f), w * .4f, .3f, P.main, 2.4f, Paint::BeamHot); holdBeam(F, a + d * (len * .14f), b, w * 1.3f, .3f, P.hot, 3.4f, Paint::Needle); holdBeam(F, a + d * (len * .14f), b, w * 2.4f, .3f, al(P.main, .5f), 1.6f, Paint::Flame); const V3 s = side(d); holdBeam(F, a + d * (len * .15f) - s * w, a + d * (len * .15f) + s * w, w * .4f, .3f, P.main, 2.6f, Paint::BeamHot); } // Klinge mit Parierstange
	else { holdBeam(F, a, b, w * .3f, .3f, P.main, 2.6f, Paint::BeamHot); holdBeam(F, b - d * (len * .22f), b + d * (len * .1f), w * 1.2f, .3f, P.hot, 3.6f, Paint::Needle); holdBeam(F, a, b + d * (len * .1f), w * 1.6f, .3f, al(P.main, .4f), 1.4f, Paint::Flame); } F.lamp(b, P.main, 12, 3); } // Lanze
void los(Ctx& c, const ArmCue& q) { FxKit& F = c.F; const V3 top = q.p + kUp * 1.6f; F.flare(top, 2.6f, .16f, c.P.hot, 3.6f); F.shape(Form::Card, int(Paint::Star), 0, top, .6f, 4.4f, .3f, c.P.hot, al(c.P.main, 0), 3.2f); F.ring(top, kUp, .3f, 2.6f, .3f, .3f, c.P.main, 2.4f, Paint::RingInk); Burst f = funke(c.P, 1.5f); f.floor = F.onGround(q.p).z; F.burst(top, kUp, 50, f); F.rays(top, 3, .3f, c.P.main, 2); F.kick(.3f, q.d, 2); F.play("ton.amboss", q.p, 1, q.part == 0 ? .8f : q.part == 1 ? 1.f : 1.25f); F.play("kraft.glut", q.p, .8f, 1.2f); } // die Esse schlaegt Funken, die Waffe steht in der Luft
void feld(Ctx& c, const ArmField& f, Seen& S, float dt) {
	FxKit& F = c.F; if (f.wait <= 0) return; const V3 g = F.onGround(f.p);
	if (f.part == 0) { const float u = sat(f.wait / .34f), h = 1.4f + 9 * u * u; waffe(F, c.P, 0, g + kUp * (h + 2.6f) + level(c.X.g.players[size_t(f.pl)].m.p - g) * (1.2f * u), -kUp, 5.2f, .85f); holdRing(F, g + kUp * .1f, f.r * (.4f + .6f * u), .22f, .3f, c.P.main, 2.2f, Paint::RingInk); holdBeam(F, g + kUp * h, g, 1.6f, .3f, al(c.P.main, .35f), 1.2f, Paint::Flame); } // der Hammer faellt
	else { const float u = 1 - sat(f.wait / .30f), a = yawOf(level(c.X.g.players[size_t(f.pl)].aim)) - 2.6f + 5.2f * u; const V3 d = yawDir(a); waffe(F, c.P, 1, g + kUp * 1.1f + d * (f.r * .5f), d, f.r, .5f); S.wake.span = .3f; S.wake.add(g + kUp * 1.1f + d * 1.2f, g + kUp * 1.1f + d * f.r, c.X.st.clock); S.wake.draw(F, al(c.P.hot, .9f), al(c.P.main, 0), 3, Paint::SlashWide); if (F.every(S.acc[0], 60, dt)) F.burst(g + kUp * 1.1f + d * f.r, d, 2, funke(c.P, 1.2f)); } // die Klinge holt rundum aus
}
void schuss(Ctx& c, const ArmShot& s, Seen& S, float dt) { FxKit& F = c.F; const V3 d = norm(s.v, {1, 0, 0}); waffe(F, c.P, 2, s.p - d * 2.4f, d, 7, .7f); holdRing(F, s.p, 1.1f, .2f, .2f, c.P.hot, 2.6f, Paint::RingInk).d = d; S.wake.span = .3f; S.wake.add(s.p - kUp * .5f, s.p + kUp * .5f, c.X.st.clock); S.wake.draw(F, al(c.P.hot, .8f), al(c.P.main, 0), 2.8f, Paint::BeamHot); for (int i = 0; i < 3 && F.every(S.acc[0], 120, dt); ++i) F.burst(s.p - d * F.rng.range(0, 3), -d, 1, funke(c.P, 1.2f)); if (!S.born) { S.born = true; for (int i = 0; i < 4; ++i) F.ring(s.p + d * (2 + 3.5f * float(i)), d, .3f, 2.2f - .3f * float(i), .3f, .3f + .06f * float(i), c.P.main, 2.4f, Paint::RingInk); F.kick(.5f, d, 3); F.flash(c.P.hot, .05f); F.play("hueter.stoss", s.p, 1, 1.2f); } }
void beruehrt(Ctx& c, const ArmCue& q) { FxKit& F = c.F; F.flare(q.p, 1.8f, .12f, c.P.hot, 3.6f); F.shape(Form::Card, int(Paint::Star), 0, q.p, .4f, 3, .22f, c.P.hot, al(c.P.main, 0), 3.2f); F.ring(q.p, q.d, .3f, 2.4f, .5f, .3f, c.P.main, 2.2f, Paint::Shockwave); Burst f = funke(c.P, 1.5f); f.floor = F.onGround(q.p).z; F.burst(q.p, q.d + kUp, 40, f); F.kick(.4f, q.d, 2); F.stop(.05f); F.blink(q.p, c.P.main, 12, 4, .3f); F.play("ton.amboss", q.p, 1, 1.3f); }
void schluss(Ctx& c, const ArmCue& q) {
	FxKit& F = c.F; const V3 p = F.onGround(q.p); Burst f = funke(c.P, 2); f.v0 = 5; f.v1 = 16; f.floor = p.z; f.life = 1.8f;
	if (q.part == 0) { recipe::impact(F, p, {1, 0, 0}, c.P, 1.5f); F.column(p, 9, 2.4f, .55f, c.P.hot, 3); F.shape(Form::Card, int(Paint::Star), 0, p + kUp, 1, 9, .34f, c.P.hot, al(c.P.main, 0), 3.4f); F.cracks(p, 4.2f, 6, c.P.main); F.plates(p, 14, 3, 5, hex(0x2e3038), FxKit::Cinder, c.P.main, 1.4f); F.ring(p + kUp * .12f, kUp, .6f, 7, 1.4f, .5f, c.P.main, 2.2f, Paint::Shockwave); F.burst(p + kUp * .4f, kUp, 130, f); F.burst(p + kUp, kUp, 10, zunder(c.P, 2.6f)); F.decal(p, 3.6f, 9, al(c.P.dark, .9f), al(c.P.main, .7f), Paint::Scorch, 0, 1.6f); F.push(p, 12, 1.4f); F.kick(.72f, -kUp, 3); F.stop(.09f); F.flash(c.P.hot, .09f); F.blink(p + kUp * 2, c.P.main, 20, 6, .5f); F.play("ton.amboss", p, 1, .6f); F.play("hueter.einschlag", p, 1, .8f); return; }
	const V3 hub = p + kUp * 1.1f; F.arc(hub, kUp, {1, 0, 0}, kPi, q.k * .5f, q.k + .6f, 1.6f, .36f, c.P.hot, 3.4f, Paint::SlashWide); F.arc(hub, kUp, {0, 1, 0}, kPi, q.k * .7f, q.k + 1.2f, .5f, .5f, c.P.main, 2.6f, Paint::Needle); F.ring(p + kUp * .12f, kUp, q.k * .6f, q.k + 2, 1.0f, .45f, c.P.main, 2.2f, Paint::Shockwave); for (int i = 0; i < 16; ++i) { const V3 o = ringAt({}, kTau * float(i) / 16, q.k); F.burst(hub + o, o + kUp * .5f, 7, f); if (i % 2) F.decal(p + o * .9f, 1.1f, 6, al(c.P.dark, .8f), al(c.P.main, .7f), Paint::Scorch, kTau * float(i) / 16, 1.5f); }
	F.flare(hub, 3.4f, .14f, c.P.hot, 3.6f); F.burst(hub, kUp, 8, zunder(c.P, 2)); F.push(p, 11, 1.4f); F.kick(.66f, {}, 3); F.stop(.08f); F.flash(c.P.hot, .08f); F.blink(hub + kUp, c.P.main, 20, 6, .45f); F.play("ton.amboss", p, 1, 1.0f); F.play("hueter.schwung", p, 1, .6f);
}
} // namespace esse

// ================================================================== Stundenstachel (Zeigerstich): Bronze, Tuerkis, ein Zifferblatt
namespace zeiger {
Burst span(const Pal& P, float s) { Burst b = mote(Mote::Streak, P.hot, al(P.main, 0), 3, .03f * s, .7f, 2, 7); b.grav = 7; b.cone = 1.0f; b.stretch = .03f; return b; }
Burst zahn(const Pal& P, float s) { Burst b = mote(Mote::Shard, P.main, al(P.cold, 0), 1.4f, .06f * s, 1.0f, 2, 6); b.spin = 10; b.grav = 8; b.cone = 1.0f; return b; }
void blatt(FxKit& F, const Pal& P, V3 c, float r, float hand, float a) { holdRing(F, c + kUp * .08f, r, .16f, .3f, al(P.main, .9f * a), 1.8f, Paint::RingInk); holdRing(F, c + kUp * .08f, r * .86f, .06f, .3f, al(P.cold, .8f * a), 2, Paint::RingInk); for (int i = 0; i < 12; ++i) { const V3 o = ringAt({}, kTau * float(i) / 12, 1); holdBeam(F, c + o * (r * (i % 3 ? .78f : .68f)) + kUp * .08f, c + o * (r * .86f) + kUp * .08f, i % 3 ? .10f : .2f, .3f, al(i % 3 ? P.main : P.hot, a), 2.2f, Paint::Needle); } const V3 h = ringAt({}, hand, 1); holdBeam(F, c - h * (r * .12f) + kUp * .1f, c + h * (r * .8f) + kUp * .1f, .22f, .3f, al(P.hot, a), 2.8f, Paint::Needle); const V3 m = ringAt({}, hand * 12, 1); holdBeam(F, c + kUp * .1f, c + m * (r * .5f) + kUp * .1f, .3f, .3f, al(P.cold, a), 2.2f, Paint::Needle); }
void klinge(Ctx& c, Hand& H, const Blade& B, bool sw, float dt) { FxKit& F = c.F; H.tr[0].span = .12f; if (H.hot > 0) { H.tr[0].draw(F, al(c.P.hot, H.hot), al(c.P.main, 0), 2.8f, Paint::Needle); H.tr[0].draw(F, al(c.P.cold, .8f * H.hot), al(c.P.cold, 0), 2.2f, Paint::Bolt); } if (sw ? F.every(H.acc[0], 12, dt) : F.every(H.acc[2], 1, dt)) { F.burst(B.b, kUp, 1, span(c.P, 1)); if (sw) F.ring(B.b, norm(B.v, kUp), .05f, .35f, .05f, .16f, c.P.cold, 2.2f, Paint::RingInk); } } // jeder Zwoelftel ein Ticken
void treffer(Ctx& c, V3 p, V3 d, float s) { FxKit& F = c.F; F.ring(p, d, .5f * s, .52f * s, .08f, .5f, c.P.main, 2.2f, Paint::RingInk); F.arc(p, d, kUp, .12f, .0f, .5f * s, .5f, .5f, c.P.hot, 2.8f, Paint::Needle).spin = -10; F.arc(p, d, -kUp, .2f, .0f, .34f * s, .4f, .5f, c.P.cold, 2.4f, Paint::Needle).spin = -3; F.flare(p, .8f * s, .1f, c.P.hot); F.burst(p, kUp - d * .4f, int(9 * s), span(c.P, 1)); F.burst(p, kUp, int(3 * s), zahn(c.P, 1)); F.blink(p, c.P.main, 5, 2, .15f); F.play("ton.glocke", p, .5f, 1.8f); } // ein kleines Zifferblatt, der Zeiger laeuft zurueck
void los(Ctx& c, const ArmCue& q) { FxKit& F = c.F; F.flare(q.p, 1.6f, .12f, c.P.hot); F.ring(q.p + q.d * .6f, q.d, .2f, 1.4f, .2f, .22f, c.P.cold, 2.2f, Paint::RingInk); F.burst(q.p, q.d, 14, span(c.P, 1.2f)); F.kick(.24f, q.d, 2); F.play("hueter.stoss", q.p, .9f, 1.5f); }
void feld(Ctx& c, const ArmField& f, Seen& S, float dt) { FxKit& F = c.F; if (!S.born) { S.born = true; S.dir = F.onGround(f.p); F.ring(S.dir + kUp * .1f, kUp, .5f, f.r, .3f, .3f, c.P.main, 2, Paint::RingInk); F.decal(S.dir, f.r * .9f, 4, al(c.P.dark, .5f), al(c.P.main, .25f), Paint::Scorch, 0, .6f); } const float a = sat(f.t * 6) * sat((f.life - f.t) * 5); blatt(F, c.P, S.dir, f.r, -float(f.n) * kTau / 12 - .5f * (f.t - float(f.n) * f.every), a); F.lamp(S.dir + kUp * 2, c.P.main, 12, 1.4f * a); if (F.every(S.acc[0], 14, dt)) F.burst(S.dir + ringAt({}, F.rng.range(0, kTau), f.r * .86f) + kUp * .1f, kUp, 1, span(c.P, .8f)); } // die Arena ist das Zifferblatt
void beruehrt(Ctx& c, const ArmCue& q) {
	FxKit& F = c.F; if (q.note != ArmNote::Tick) return; const V3 from = q.p - q.d, d = norm(q.d, {1, 0, 0}); const float n = q.k; F.beam(from, q.p, .34f, .3f, c.P.hot, 3.4f, Paint::Needle).arg[0] = .2f; F.beam(from, q.p, .9f, .34f, c.P.cold, 2.2f, Paint::Bolt).arg[0] = .2f; F.bolt(from, q.p, .06f, .2f, c.P.main, 2, .1f);
	F.flare(q.p, 1.5f, .1f, c.P.hot, 3.4f); F.ring(q.p, d, .2f, 1.5f, .1f, .34f, c.P.main, 2.4f, Paint::RingInk); F.arc(q.p, d, kUp, .1f, 0, 1.3f, .5f, .4f, c.P.hot, 3, Paint::Needle).spin = -14; for (int i = 0; i < 12; ++i) { const V3 o = rot(Quat::axis(d, kTau * float(i) / 12), side(d)); if (float(i) < n * 2) F.beam(q.p + o * 1.0f, q.p + o * 1.3f, .1f, .34f, c.P.cold, 2.6f, Paint::Needle); } // so viele Striche, wie es geschlagen hat
	F.burst(q.p, kUp - d * .3f, 16, span(c.P, 1.3f)); F.burst(q.p, kUp, 5, zahn(c.P, 1.2f)); F.kick(.2f + .05f * n, d, 2); F.blink(q.p, c.P.main, 8, 3, .15f); F.play("ton.glocke", q.p, .8f, 1.2f + .12f * n); F.play("hueter.stoss", q.p, .6f, 1.4f + .1f * n);
}
void schluss(Ctx& c, const ArmCue& q) { FxKit& F = c.F; const V3 p = F.onGround(q.p); F.column(p, 8, .8f, .5f, c.P.hot, 3); F.ring(p + kUp * .1f, kUp, 3.4f, .3f, .4f, .5f, c.P.main, 2.2f, Paint::RingInk); F.ring(p + kUp * .1f, kUp, .3f, 4.5f, .6f, .5f, c.P.cold, 2, Paint::Shockwave); F.shape(Form::Card, int(Paint::Star), 0, p + kUp * 1.2f, .6f, 5, .3f, c.P.hot, al(c.P.main, 0), 3); Burst z = zahn(c.P, 1.6f); z.v0 = 4; z.v1 = 10; z.floor = p.z; F.burst(p + kUp, kUp, 40, z); F.burst(p + kUp, kUp, 30, span(c.P, 1.6f)); F.kick(.5f, -kUp, 3); F.stop(.05f); F.flash(c.P.hot, .05f); F.blink(p + kUp * 2, c.P.main, 14, 4, .4f); F.play("ton.glocke", p, 1, .8f); } // es schlaegt die Stunde
} // namespace zeiger

// ================================================================== Traumglas (Sandmann): Sand, Mondblau, Schlaf
namespace traum {
const Col kSand = hex(0xe8d09a);
Burst sand(const Pal& P, float s) { Burst b = mote(Mote::Sand, al(P.cold, .7f), al(P.cold, 0), .5f, .14f * s, 1.3f, 9, 17); b.drag = 2.2f; b.grav = 1.5f; b.cone = .5f; b.grow = 1.2f; b.curl = .5f; b.flags = kLit; return b; }
Burst stern(const Pal& P, float s) { Burst b = mote(Mote::Star, P.hot, al(P.main, 0), 3, .08f * s, 2.2f, .2f, 1.2f); b.grav = -.4f; b.drag = 2; b.curl = .4f; b.radius = .4f * s; return b; }
void klinge(Ctx& c, Hand& H, const Blade& B, bool sw, float dt) { FxKit& F = c.F; H.tr[0].span = .4f; if (H.hot > 0) { H.tr[0].draw(F, al(c.P.cold, .6f * H.hot), al(c.P.cold, 0), .8f, Paint::DustWall); H.tr[0].draw(F, al(c.P.main, .7f * H.hot), al(c.P.main, 0), 1.8f, Paint::Veil); } if (sw ? F.every(H.acc[0], 20, dt) : F.every(H.acc[2], 1.5f, dt)) F.burst(B.b, sw ? norm(B.v, kUp) : -kUp, 1, sw ? stern(c.P, .8f) : [&] { Burst d = mote(Mote::Dust, al(c.P.cold, .8f), al(c.P.cold, 0), .6f, .03f, .9f, 0, .2f); d.grav = 5; return d; }()); } // aus dem Glas rieselt Sand
void treffer(Ctx& c, V3 p, V3 d, float s) { FxKit& F = c.F; F.ring(p, d, .2f, 1.4f * s, .5f, .5f, al(c.P.main, .8f), 1.6f, Paint::RingSoft); F.shape(Form::Card, int(Paint::Glow), 0, p, .5f, 1.8f * s, .5f, al(c.P.main, .7f), al(c.P.main, 0), 2); Burst b = sand(c.P, .8f); b.v0 = 2; b.v1 = 6; b.cone = 1.0f; F.burst(p, kUp - d * .3f, int(12 * s), b); F.burst(p, kUp, int(5 * s), stern(c.P, 1)); F.blink(p, c.P.main, 5, 1.8f, .25f); F.play("ton.harfe", p, .5f, .7f); }
void los(Ctx& c, const ArmCue& q) { FxKit& F = c.F; F.flare(q.p + kUp * .6f, 2.2f, .2f, c.P.hot); F.rays(q.p + kUp * .6f, 2.6f, .5f, c.P.main, 1.6f); F.burst(q.p + kUp * .6f, kUp, 14, stern(c.P, 1.2f)); F.play("ton.harfe", q.p, 1, .6f); F.play("ton.floete", q.p, .7f, .8f); }
void feld(Ctx& c, const ArmField& f, Seen& S, float dt) { FxKit& F = c.F; const V3 d = yawDir(f.ang), o = F.onGround(f.p) + kUp * 1.2f + d * .6f; const float a = sat(f.t * 8) * sat((f.life - f.t) * 4 + .3f); for (int i = -3; i <= 3; ++i) { const V3 e = yawDir(f.ang + f.band * float(i) / 3); holdBeam(F, o + e * .5f, o + e * f.r - kUp * .7f, 1.5f, .3f, al(c.P.cold, .34f * a), .8f, i % 2 ? Paint::WindLines : Paint::DustWall); } F.lamp(o + d * 3, c.P.main, 12, 1.6f * a); for (int i = 0; i < 4 && F.every(S.acc[0], 110, dt); ++i) { Burst b = sand(c.P, 1); F.burst(o, yawDir(f.ang + f.band * F.rng.range(-1, 1)) - kUp * .06f, 1, b); } if (F.every(S.acc[1], 12, dt)) F.burst(o + yawDir(f.ang + f.band * F.rng.range(-1, 1)) * F.rng.range(2, f.r), kUp, 1, stern(c.P, 1.2f)); }
void beruehrt(Ctx& c, const ArmCue& q) {
	FxKit& F = c.F; if (q.note != ArmNote::Tick) return; const V3 d = level(q.d), o = F.onGround(q.p) + kUp * 1.2f + d * .6f; for (int i = 0; i < 3; ++i) F.arc(o - kUp * (.35f * float(i)), kUp, d, .5f, 1.2f, q.k + .5f * float(i), 1.6f - .3f * float(i), .5f + .08f * float(i), al(i == 1 ? c.P.main : c.P.cold, .8f), i == 1 ? 1.8f : 1.0f, i == 1 ? Paint::Veil : Paint::DustWall); // der Faecher weht hinaus
	Burst b = sand(c.P, 1.3f); b.cone = .52f; F.burst(o, d, 70, b); F.burst(o + d * 3, d + kUp * .3f, 12, stern(c.P, 1.3f)); F.flare(o, 1.6f, .14f, c.P.hot); F.shape(Form::Card, int(Paint::Glow), 0, o + d * 4, 2, 7, .5f, al(c.P.main, .5f), al(c.P.main, 0), 1.6f); for (int i = 0; i < 3; ++i) F.decal(F.onGround(o + yawDir(yawOf(d) + .35f * float(i - 1)) * (3 + 2.4f * float(i))), 1.8f, 6, al(kSand, .6f), al(c.P.main, .3f), Paint::FrostPatch, yawOf(d), .7f);
	F.push(o + d * 2, 8, 1.2f); F.kick(.3f, d, 2); F.blink(o + d * 3, c.P.main, 14, 3, .35f); F.play("hueter.schwung", o, .8f, .6f); F.play("ton.harfe", o, .7f, .9f + .15f * float(int(c.X.st.now() * 3.6f) % 3));
}
void schluss(Ctx& c, const ArmCue& q) { FxKit& F = c.F; const V3 d = level(c.X.g.players[size_t(std::clamp(q.pl, 0, int(c.X.g.players.size()) - 1))].aim), o = F.onGround(q.p) + d * 5; for (int i = 0; i < 5; ++i) { const V3 p = o + ringAt({}, 1.3f * float(i), 2.4f) + kUp * (1.4f + .3f * float(i % 3)); F.shape(Form::Card, int(Paint::Glow), 0, p, 1.2f, .3f, 1.4f, al(c.P.main, .7f), al(c.P.main, 0), 1.8f); F.burst(p, kUp, 6, stern(c.P, 1.4f)); } F.ring(o + kUp * .1f, kUp, 1, 5.5f, 1.2f, 1.2f, al(c.P.main, .5f), 1.3f, Paint::RingSoft); F.play("ton.floete", o, .8f, .6f); } // Traumlichter steigen auf
} // namespace traum

// ================================================================== Letzte Stunde (Orun): Sandgold und Lapis, die Zeit haelt an und laeuft zurueck
namespace stunde {
Burst korn(const Pal& P, float s, float grav) { Burst b = mote(Mote::Streak, P.cold, al(P.main, 0), 2.4f, .034f * s, 1.6f, 1, 5); b.grav = grav; b.drag = 2.6f; b.cone = 1.1f; return b; }
void blatt(FxKit& F, const Pal& P, V3 c, float r, float t, float a) { holdRing(F, c + kUp * .08f, r, .14f, .3f, al(P.cold, .9f * a), 2, Paint::RingInk); for (int i = 0; i < 12; ++i) { const V3 o = ringAt({}, kTau * float(i) / 12, 1); holdBeam(F, c + o * (r * (i % 3 ? .84f : .74f)) + kUp * .08f, c + o * (r * .94f) + kUp * .08f, i % 3 ? .08f : .16f, .3f, al(i % 3 ? P.cold : P.hot, a), 2.2f, Paint::Needle); } for (int i = 0; i < 2; ++i) { const V3 h = ringAt({}, -t * (i ? 9.f : 1.6f), 1); holdBeam(F, c + kUp * .1f, c + h * (r * (i ? .82f : .55f)) + kUp * .1f, i ? .14f : .24f, .3f, al(i ? P.hot : P.main, a), 2.6f, Paint::Needle); } } // die Zeiger laufen rueckwaerts
void klinge(Ctx& c, Hand& H, const Blade& B, bool sw, float dt) { FxKit& F = c.F; H.tr[0].span = .5f; if (H.hot > 0) { H.tr[0].draw(F, al(c.P.cold, .9f * H.hot), al(c.P.cold, 0), 2.4f, Paint::Slash); H.tr[0].draw(F, al(c.P.main, .7f * H.hot), al(c.P.main, 0), 1.8f, Paint::BeamWeave); } if (sw ? F.every(H.acc[0], 26, dt) : F.every(H.acc[2], 2, dt)) F.burst(mix(B.a, B.b, F.rng.range(.3f, 1)), kUp, 1, korn(c.P, 1, sw ? 0.f : 4.f)); } // die Spur bleibt lange stehen
void treffer(Ctx& c, V3 p, V3 d, float s) { FxKit& F = c.F; F.arc(p, d, kUp, 1.1f, .2f, 1.2f * s, .2f, .16f, c.P.cold, 2.8f, Paint::Slash); F.burst(p, kUp - d * .3f, int(10 * s), korn(c.P, 1, 0)); F.blink(p, c.P.cold, 5, 2, .15f); F.after(.3f, [=, P = c.P](FxKit& k) { k.arc(p, d, kUp, 1.1f, 1.2f * s, .2f, .3f, .3f, al(P.main, .9f), 2.2f, Paint::BeamWeave); k.ring(p, d, 1.2f * s, .1f, .1f, .3f, P.main, 2, Paint::RingInk); }); } // derselbe Schnitt, einen Atemzug spaeter rueckwaerts
void los(Ctx& c, const ArmCue& q) { FxKit& F = c.F; F.flare(q.p, 1.6f, .12f, c.P.hot); F.ring(q.p, q.d, .2f, 1.6f, .12f, .3f, c.P.cold, 2.2f, Paint::RingInk); F.burst(q.p, q.d, 12, korn(c.P, 1.2f, 0)); F.play("hueter.schwung", q.p, 1, 1.1f); }
void feld(Ctx& c, const ArmField& f, Seen& S, float dt) { FxKit& F = c.F; if (f.part != 1 || f.wait <= 0) return; const V3 g = F.onGround(f.p); const float t = c.X.st.now(); blatt(F, c.P, g, f.r, t, 1); holdBeam(F, g + kUp * 6, g + kUp * .1f, .12f, .3f, c.P.cold, 2.6f, Paint::Needle); F.hold(Form::Card, int(Paint::Glow), 0, g + kUp * 1.2f, 2.6f, .3f, al(c.P.main, .28f), 1.4f); F.lamp(g + kUp * 1.5f, c.P.main, 10, 1.6f); if (F.every(S.acc[0], 26, dt)) { Burst k = korn(c.P, 1, -1.6f); k.v0 = 0; k.v1 = .3f; k.radius = f.r * .8f; F.burst(g + kUp * .2f, kUp, 1, k); } } // der Sand steigt
void schnitt(FxKit& F, const Pal& P, V3 p, V3 d, float r, bool echo) { const V3 hub = p + kUp * 1.1f, s = side(d); const Col a = echo ? P.main : P.cold, b = echo ? al(P.hot, .8f) : P.hot; const Paint k = echo ? Paint::BeamWeave : Paint::Slash; for (int i = 0; i < 2; ++i) { const V3 n = norm(kUp * (i ? .5f : 1.f) + s * (i ? .9f : -.5f)); Shape& q = F.arc(hub, n, d, 1.5f, echo ? r * 1.2f : .4f, echo ? .4f : r * 1.2f, echo ? .5f : .34f, echo ? .5f : .3f, i ? b : a, echo ? 2.2f : 3.2f, k); q.spin = echo ? -6.f : 6.f; } F.beam(hub - s * r - d * .4f, hub + s * r + d * .4f, echo ? .5f : .26f, echo ? .5f : .34f, b, echo ? 2.2f : 3.4f, Paint::Needle).arg[0] = echo ? .4f : .12f; }
void schluss(Ctx& c, const ArmCue& q) {
	FxKit& F = c.F; const V3 p = F.onGround(q.p); V3 d{1, 0, 0}; for (const ArmCue& o : c.X.g.mod.waffen.cues) if (o.sig == q.sig && o.note == ArmNote::Fire && o.pl == q.pl) d = level(o.d);
	if (q.part == 0) { schnitt(F, c.P, p, d, q.k, false); F.flare(p + kUp * 1.1f, 3, .14f, c.P.hot, 3.4f); F.ring(p + kUp * .1f, kUp, .4f, q.k + 1.4f, .5f, .4f, c.P.cold, 2.2f, Paint::RingInk); F.column(p, 7, .5f, .4f, c.P.cold, 3); F.dome(p, .5f, q.k + .6f, .7f, al(c.P.main, .5f), 1.2f); Burst k = korn(c.P, 1.5f, 0); k.v0 = 3; k.v1 = 10; k.life = 2.2f; F.burst(p + kUp, kUp, 80, k); F.decal(p, q.k, 5, al(c.P.dark, .6f), al(c.P.cold, .5f), Paint::Scorch, yawOf(d), 1.2f); F.kick(.55f, d, 3); F.stop(.12f); F.flash(c.P.hot, .07f); F.blink(p + kUp * 2, c.P.cold, 16, 5, .4f); F.play("ton.glocke", p, 1, .9f); F.play("kraft.echo", p, .9f, 1); return; } // die Zeit haelt an: der Sand bleibt in der Luft stehen
	schnitt(F, c.P, p, d, q.k * .9f, true); F.ring(p + kUp * .1f, kUp, q.k + 2.4f, .4f, .5f, .5f, c.P.main, 2.2f, Paint::RingInk); F.ring(p + kUp * 1.1f, kUp, q.k + 1, .3f, .9f, .5f, al(c.P.cold, .6f), 1.4f, Paint::RingSoft); F.flare(p + kUp * 1.1f, 2.2f, .14f, c.P.hot); Burst k = korn(c.P, 1.4f, -3); k.v0 = -6; k.v1 = -2; k.radius = q.k; k.cone = 1.5f; F.burst(p + kUp * .4f, kUp, 60, k); F.pull(p + kUp, q.k + 1.5f, 30, .4f, korn(c.P, 1.2f, 0)); F.kick(.4f, -d, 2); F.stop(.05f); F.blink(p + kUp * 2, c.P.main, 14, 4, .4f); F.play("kraft.zurueck", p, 1, 1); F.play("ton.glocke", p, .8f, 1.3f); // noch einmal, rueckwaerts
}
} // namespace stunde

// ================================================================== die fuenf Endbosse
std::shared_ptr<const PropMesh> prop(const char* id, void (*build)(Kit&)) { auto p = std::make_shared<PropMesh>(); p->id = id; Geo g; Kit k(g, {}, 5); k.collide = false; build(k); p->lod.push_back(std::move(g)); p->upTo.push_back(1e9f); p->bound(); return std::shared_ptr<const PropMesh>(p); }

// ================================================================== Letzter Saumstab (Saeumer): tote Laternen gehen wieder an
namespace saum {
std::shared_ptr<const PropMesh> laterne(bool lit) { static const auto A = prop("relikt.laterne.an", [](Kit& k) { const Col iron = hex(0x2c3434), light = hex(0xffe6a8); k.box(Mat::Iron, {0, 0, .30f}, {.20f, .20f, .03f}, iron, .01f); k.box(Mat::Iron, {0, 0, -.30f}, {.17f, .17f, .03f}, iron, .01f); k.lathe(Mat::Iron, {0, 0, .33f}, {{.16f, 0}, {.08f, .10f}, {0, .15f}}, 4, iron); for (int i = 0; i < 4; ++i) { const float a = kTau * (float(i) + .5f) / 4; k.path(Mat::Iron, {{std::cos(a) * .22f, std::sin(a) * .22f, .30f}, {std::cos(a) * .19f, std::sin(a) * .19f, -.30f}}, .018f, 4, iron); } k.box(Mat::Glass, {0, 0, 0}, {.15f, .15f, .27f}, light * .7f, .01f); k.sphere(Mat::Glow, {0, 0, -.06f}, {.10f, .10f, .17f}, 8, light); k.sphere(Mat::Glow, {0, 0, -.10f}, {.05f, .05f, .09f}, 6, hex(0xffffff)); k.path(Mat::Iron, {{0, 0, .48f}, {0, .02f, .9f}, {0, 0, 1.4f}}, .014f, 4, iron); });
	static const auto B = prop("relikt.laterne.aus", [](Kit& k) { const Col iron = hex(0x2c3434); k.box(Mat::Iron, {0, 0, .30f}, {.20f, .20f, .03f}, iron, .01f); k.box(Mat::Iron, {0, 0, -.30f}, {.17f, .17f, .03f}, iron, .01f); k.lathe(Mat::Iron, {0, 0, .33f}, {{.16f, 0}, {.08f, .10f}, {0, .15f}}, 4, iron); for (int i = 0; i < 4; ++i) { const float a = kTau * (float(i) + .5f) / 4; k.path(Mat::Iron, {{std::cos(a) * .22f, std::sin(a) * .22f, .30f}, {std::cos(a) * .19f, std::sin(a) * .19f, -.30f}}, .018f, 4, iron); } k.box(Mat::Glass, {0, 0, 0}, {.15f, .15f, .27f}, hex(0x4a5a5a), .01f); k.path(Mat::Iron, {{0, 0, .48f}, {0, .02f, .9f}, {0, 0, 1.4f}}, .014f, 4, iron); }); return lit ? A : B; }
Burst falter(const Pal& P, float s) { Burst b = mote(Mote::Moth, P.hot, al(P.main, 0), 1.6f, .07f * s, 2.2f, .3f, 1.2f); b.curl = 1.2f; b.drag = 1.5f; b.grav = -.2f; b.radius = .5f * s; return b; }
Burst funke(const Pal& P, float s) { Burst b = mote(Mote::Ember, P.main, al(P.main, 0), 3, .034f * s, 1.2f, 1, 5); b.grav = 3; b.drag = 1.2f; b.cone = 1.0f; return b; }
Burst nebel(const Pal& P, float s) { Burst b = mote(Mote::Mist, al(P.cold, .28f), al(P.cold, 0), .2f, .9f * s, 2.2f, .1f, .5f); b.grow = 1.8f; b.radius = .8f * s; return b; }
void klinge(Ctx& c, Hand& H, const Blade& B, bool sw, float dt) { FxKit& F = c.F; H.tr[0].span = .26f; if (H.hot > 0) { H.tr[0].draw(F, al(c.P.cold, .5f * H.hot), al(c.P.cold, 0), .8f, Paint::WindLines); H.tr[0].draw(F, al(c.P.main, .9f * H.hot), al(c.P.main, 0), 2.6f, Paint::Flame); } F.lamp(B.x.at({.80f, 0, -.10f}), c.P.main, 4, .9f); if (sw ? F.every(H.acc[0], 14, dt) : F.every(H.acc[2], .8f, dt)) F.burst(B.x.at({.80f, 0, -.10f}), kUp, 1, sw ? funke(c.P, 1) : falter(c.P, .7f)); } // Falter suchen das Licht
void treffer(Ctx& c, V3 p, V3 d, float s) { FxKit& F = c.F; F.flare(p, 1.1f * s, .12f, c.P.hot); F.arc(p, d, kUp, 1.9f, .5f * s, .52f * s, .10f, .3f, c.P.cold, .8f, Paint::SlashInk); F.ring(p, d, .2f, 1.2f * s, .3f, .4f, al(c.P.main, .8f), 1.8f, Paint::RingSoft); F.burst(p, kUp - d * .3f, int(9 * s), funke(c.P, 1)); F.burst(p, kUp, int(3 * s), falter(c.P, 1)); F.shape(Form::Card, int(Paint::Glow), 0, p, .9f * s, .3f, 1.2f, al(c.P.main, .8f), al(c.P.main, 0), 2); F.blink(p, c.P.main, 6, 2.2f, .5f); } // ein Haken reisst, ein Licht bleibt einen Atemzug stehen
void los(Ctx& c, const ArmCue& q) { FxKit& F = c.F; const V3 g = F.onGround(q.p); F.flare(q.p, 1.8f, .16f, c.P.hot); F.ring(g + kUp * .1f, kUp, .3f, 3, .4f, .5f, al(c.P.main, .7f), 1.6f, Paint::RingSoft); F.burst(g + kUp * .4f, kUp, 8, nebel(c.P, 1.4f)); F.burst(q.p, kUp, 14, falter(c.P, 1.2f)); F.kick(.3f, q.d, 2); F.play("ton.glocke", q.p, .6f, .6f); F.play("hueter.ruf", q.p, .5f, 1.4f); }
void feld(Ctx& c, const ArmField& f, Seen& S, float dt) {
	FxKit& F = c.F; const float t = c.X.st.now(), ph = f.ang * 1.3f, sw = .22f * std::sin(t * 2.1f + ph), h = 2.4f + .15f * std::sin(ph * 2); const V3 g = F.onGround(f.p), top = g + kUp * (h + 2.2f), pos = top - rot(Quat::axis({0, 1, 0}, sw), kUp) * 2.2f; const bool lit = f.wait <= 0;
	c.X.st.put(laterne(lit), Xf{pos, Quat::axis({0, 1, 0}, sw) * qYaw(ph)}, {}, 0x534c0000u + f.id, {1.25f, 1.25f, 1.25f}); holdBeam(F, top + kUp * 2.5f, pos + kUp * 1.7f, .05f, .3f, al(c.P.cold, .7f), .6f, Paint::Needle); if (!lit) return; const float on = sat(f.t * 4), out = sat((f.life - f.t) * 1.5f), a = on * out;
	if (!S.born) { S.born = true; F.flare(pos, 2.2f, .2f, c.P.hot); F.ring(pos, kUp, .2f, 1.8f, .2f, .4f, c.P.main, 2.2f, Paint::RingInk); F.burst(pos, kUp, 10, funke(c.P, 1.2f)); F.blink(pos, c.P.main, 9, 3, .3f); F.play("ton.harfe", pos, .6f, .8f + .1f * f.ang); F.kick(.06f); } // eine nach der andern geht an
	F.lamp(pos, c.P.main, 9, 2.2f * a); F.hold(Form::Card, int(Paint::Glow), 0, pos, 1.5f + .2f * std::sin(t * 9 + ph), .3f, al(c.P.main, .6f * a), 2.2f); holdBeam(F, pos - kUp * .3f, g + kUp * .05f, 1.5f, .3f, al(c.P.main, .16f * a), 1.2f, Paint::Rays); holdRing(F, g + kUp * .07f, f.r, .12f, .3f, al(c.P.main, .7f * a), 1.6f, Paint::RingInk); holdRing(F, pos, .55f + .05f * std::sin(t * 5 + ph), .05f, .3f, al(c.P.hot, .8f * a), 2.4f, Paint::RingInk).d = norm(V3{std::sin(t * .7f + ph), std::cos(t * .7f + ph), .4f}); F.hold(Form::Card, int(Paint::Star), 0, pos, .7f, .3f, al(c.P.hot, a), 3); for (int i = 0; i < 2; ++i) { const V3 o = yawDir(ph + kPi * .5f * float(i)); holdBeam(F, g - o * f.r + kUp * .06f, g + o * f.r + kUp * .06f, .08f, .3f, al(c.P.main, .5f * a), 1.6f, Paint::Needle); } { Shape& q = F.hold(Form::Decal, int(Paint::Glow), 0, g, f.r * 1.5f, .3f, al(c.P.main, .3f * a), 1.4f); q.u = {1, 0, 0}; }
	for (int i = 0; i < 2 && F.every(S.acc[0], 16, dt); ++i) F.burst(pos, kUp, 1, i ? funke(c.P, .8f) : falter(c.P, 1.2f)); if (F.every(S.acc[1], 1.2f, dt)) F.burst(g + kUp * .3f, kUp, 1, nebel(c.P, 1.2f));
}
void beruehrt(Ctx& c, const ArmCue& q) {
	FxKit& F = c.F; if (q.note != ArmNote::Burst) return; const V3 p = F.onGround(q.p), top = p + kUp * 2.4f; F.beam(top + kUp * 4, p, 1.3f, .4f, c.P.hot, 3.4f, Paint::BeamHot).arg[0] = .2f; F.column(p, 6, .9f, .5f, c.P.main, 2.6f); F.flare(p + kUp * 1.2f, 3, .16f, c.P.hot, 3.4f); F.shape(Form::Card, int(Paint::Star), 0, p + kUp * 1.2f, .6f, 5, .3f, c.P.hot, al(c.P.main, 0), 3);
	for (int i = 0; i < 3; ++i) { F.ring(p + kUp * (.4f + .6f * float(i)), kUp, 2.6f, .7f, .10f, .4f + .1f * float(i), c.P.cold, 1.4f, Paint::RingInk); F.after(.4f + .1f * float(i), [=, P = c.P](FxKit& k) { k.ring(p + kUp * (.4f + .6f * float(i)), kUp, .7f, .72f, .08f, 1.6f, al(P.main, .9f), 2, Paint::RingInk); }); } // drei Schlingen ziehen sich zu und halten
	F.ring(p + kUp * .1f, kUp, .3f, 3.6f, .7f, .45f, c.P.main, 2, Paint::Shockwave); F.shards(top, kUp, 14, 5, .07f, al(c.P.main, .8f), 1.4f); Burst e = funke(c.P, 1.6f); e.v0 = 3; e.v1 = 9; F.burst(top, kUp, 40, e); F.burst(top, kUp, 12, falter(c.P, 1.5f)); F.decal(p, 1.8f, 6, al(c.P.dark, .6f), al(c.P.main, .6f), Paint::Scorch, 0, 1.4f); F.push(p, 7); F.kick(.45f, -kUp, 2); F.stop(.05f); F.flash(c.P.hot, .05f); F.blink(top, c.P.main, 14, 5, .4f); F.play("krug.bruch", p, .8f, 1.2f); F.play("ton.glocke", p, .9f, 1.1f);
}
void schluss(Ctx& c, const ArmCue& q) { FxKit& F = c.F; const V3 pos = F.onGround(q.p) + kUp * 2.4f; F.burst(pos, kUp, 3, nebel(c.P, .8f)); F.burst(pos, kUp, 5, funke(c.P, .8f)); F.shape(Form::Card, int(Paint::Glow), 0, pos, 1.4f, .2f, .6f, al(c.P.main, .6f), al(c.P.main, 0), 1.6f); } // unberuehrt erlischt sie wieder
} // namespace saum

// ================================================================== Tuerklopfer (Heimweh): ein Haus aus Licht faellt herab
namespace heim {
std::shared_ptr<const PropMesh> haus() { static const auto M = prop("relikt.haus", [](Kit& k) { const Col beam = hex(0x4a3422), win = hex(0xffbe5c), roof = hex(0x3a3a44); const float w = 2.6f, d = 2.2f, h = 2.8f;
	for (float sx : {-1.f, 1.f}) for (float sy : {-1.f, 1.f}) k.box(Mat::Timber, {sx * w, sy * d, h * .5f}, {.14f, .14f, h * .5f}, beam, .03f); for (float z : {.12f, h * .5f, h}) { for (float sy : {-1.f, 1.f}) k.box(Mat::Timber, {0, sy * d, z}, {w, .11f, .11f}, beam, .03f); for (float sx : {-1.f, 1.f}) k.box(Mat::Timber, {sx * w, 0, z}, {.11f, d, .11f}, beam, .03f); }
	for (float sy : {-1.f, 1.f}) for (float sx : {-1.f, 1.f}) { k.path(Mat::Timber, {{sx * w, sy * d, .12f}, {sx * w * .45f, sy * d, h * .5f}}, .09f, 4, beam); k.path(Mat::Timber, {{sx * w, sy * d, h}, {sx * w * .45f, sy * d, h * .5f}}, .09f, 4, beam); k.box(Mat::Glow, {sx * w * .5f, sy * (d - .02f), h * .74f}, {.46f, .03f, .42f}, win, .02f); k.box(Mat::Timber, {sx * w * .5f, sy * (d + .02f), h * .74f}, {.05f, .04f, .46f}, beam, 0); k.box(Mat::Timber, {sx * w * .5f, sy * (d + .02f), h * .74f}, {.5f, .04f, .05f}, beam, 0); }
	for (float sx : {-1.f, 1.f}) { k.quad(Mat::Shingle, {-w - .3f, sx * (d + .35f), h - .1f}, {w + .3f, sx * (d + .35f), h - .1f}, {w + .3f, 0, h + 2.0f}, {-w - .3f, 0, h + 2.0f}, roof, true); k.path(Mat::Timber, {{sx * (w + .3f), -d - .35f, h - .1f}, {sx * (w + .3f), 0, h + 2.0f}, {sx * (w + .3f), d + .35f, h - .1f}}, .10f, 4, beam); k.box(Mat::Glow, {sx * (w + .02f), 0, h + .7f}, {.03f, .34f, .34f}, win, .02f); } k.box(Mat::Timber, {0, 0, h + 2.0f}, {w + .4f, .10f, .10f}, beam, .03f); k.box(Mat::Stone, {-1.2f, .7f, h + 1.7f}, {.3f, .3f, .7f}, hex(0x5a5650), .04f);
	k.box(Mat::Glow, {w - .02f, 0, 1.05f}, {.03f, .62f, 1.05f}, hex(0xfff2d0), .02f); k.box(Mat::Timber, {w + .03f, -.62f, 1.05f}, {.07f, .07f, 1.12f}, beam, .02f); k.box(Mat::Timber, {w + .03f, .62f, 1.05f}, {.07f, .07f, 1.12f}, beam, .02f); k.box(Mat::Timber, {w + .03f, 0, 2.14f}, {.07f, .70f, .07f}, beam, .02f); k.box(Mat::Glow, {-w + .02f, 0, h * .6f}, {.03f, .5f, .4f}, win, .02f);
	for (int i = 0; i < 7; ++i) { const float a = kTau * float(i) / 7; k.path(Mat::Bark, {{std::cos(a) * w * .8f, std::sin(a) * d * .8f, .15f}, {std::cos(a) * (w + .5f), std::sin(a) * (d + .5f), -.2f}, {std::cos(a) * (w + 1.3f), std::sin(a) * (d + 1.2f), -.7f}}, .16f, 5, beam * .8f, .03f); } }); return M; }
Burst span(const Pal& P, float s) { Burst b = mote(Mote::Straw, P.cold, al(P.cold, 0), .2f, .12f * s, 1.4f, 3, 9); b.spin = 8; b.grav = 8; b.cone = 1.0f; b.flags = kLit; return b; }
Burst staub(const Pal& P, float s) { Burst b = mote(Mote::Dust, al(hex(0xb9a88a), .5f), al(hex(0xb9a88a), 0), 0, .6f * s, 1.8f, .5f, 2); b.grow = 2; b.drag = 1.6f; b.grav = -.2f; b.flags = kLit; (void)P; return b; }
Burst glimmer(const Pal& P, float s) { Burst b = mote(Mote::Soft, P.main, al(P.main, 0), 2.6f, .06f * s, 1.6f, .3f, 1.5f); b.grav = -.6f; b.drag = 1.5f; b.curl = .4f; return b; }
void klinge(Ctx& c, Hand& H, const Blade& B, bool sw, float dt) { FxKit& F = c.F; H.tr[0].span = .22f; if (H.hot > 0) { H.tr[0].draw(F, al(hex(0xb9a88a), .6f * H.hot), al(hex(0xb9a88a), 0), .4f, Paint::DustWall); H.tr[0].draw(F, al(c.P.main, .9f * H.hot), al(c.P.main, 0), 2.6f, Paint::BeamHot); } F.lamp(B.x.at({.73f, 0, .04f}), c.P.main, 3.5f, .8f); if (sw ? F.every(H.acc[0], 18, dt) : F.every(H.acc[2], 1.2f, dt)) F.burst(B.x.at({.73f, 0, .04f}), sw ? norm(B.v, kUp) : kUp, 1, sw ? span(c.P, .7f) : glimmer(c.P, .8f)); }
void treffer(Ctx& c, V3 p, V3 d, float s) { FxKit& F = c.F; for (int i = 0; i < 2; ++i) F.after(.11f * float(i), [=, P = c.P](FxKit& k) { k.ring(p, d, .15f, (1.0f + .5f * float(i)) * s, .16f, .22f, i ? P.main : P.hot, 2.4f, Paint::RingInk); k.flare(p, (.8f + .3f * float(i)) * s, .08f, P.hot); k.play("ton.trommel", p, .7f, 1.5f - .2f * float(i)); }); F.debris(p, kUp - d * .5f, int(5 * s), 6, .10f, hex(0x5a4028), FxKit::Wood); F.burst(p, kUp - d * .3f, int(8 * s), span(c.P, 1)); F.burst(p, kUp, 2, staub(c.P, .8f)); F.blink(p, c.P.main, 6, 2.6f, .25f); } // klopf, klopf
void los(Ctx& c, const ArmCue& q) { FxKit& F = c.F; for (int i = 0; i < 3; ++i) F.after(.09f * float(i), [=, P = c.P](FxKit& k) { k.ring(q.p + q.d * .4f, q.d, .2f, 1.2f + .6f * float(i), .2f, .26f, P.main, 2.4f, Paint::RingInk); k.play("ton.trommel", q.p, .9f, 1.3f - .15f * float(i)); }); F.flare(q.p, 1.8f, .14f, c.P.hot); F.burst(q.p, kUp, 12, glimmer(c.P, 1.2f)); F.kick(.3f, q.d, 2); }
void feld(Ctx& c, const ArmField& f, Seen& S, float dt) {
	FxKit& F = c.F; const V3 g = F.onGround(f.p); const float t = c.X.st.now(); V3 d{1, 0, 0}; for (const ArmCue& o : c.X.g.mod.waffen.cues) if (o.sig == f.sig && o.note == ArmNote::Fire && o.pl == f.pl) d = level(o.d); const Quat yaw = qYaw(yawOf(d * -1.f)); // die Tuer schaut zum Traeger
	if (f.part == 0 && f.wait > 0) { const float u = sat(f.wait / .45f), z = 16 * u * u; c.X.st.put(haus(), Xf{g + kUp * z, yaw * Quat::axis({0, 1, 0}, .2f * u)}, {}, 0x48410000u + f.id, {1, 1, 1}); { Shape& q = F.hold(Form::Decal, int(Paint::Scorch), 0, g, 3.6f * (1.2f - .4f * u), .3f, al(c.P.dark, .7f * (1 - u)), .2f); q.u = d; } holdRing(F, g + kUp * .08f, 3.4f, .2f, .3f, al(c.P.main, .8f), 2, Paint::RingInk); holdBeam(F, g + kUp * (z + 2), g, 3.5f, .3f, al(c.P.main, .2f), 1.2f, Paint::Rays); F.lamp(g + kUp * (z + 1), c.P.main, 16, 3); return; } // es faellt
	if (f.part != 2 || f.wait <= 0 || f.wait > 1.35f) return; const float in = sat((1.35f - f.wait) * 8), fl = .85f + .15f * std::sin(t * 17) * std::sin(t * 5.3f); c.X.st.put(haus(), Xf{g + kUp * (.05f * std::sin(t * 30) * sat(f.wait - 1.1f) * 4), yaw}, {}, 0x48420000u + f.id, {1, 1, 1}); F.lamp(g + kUp * 1.8f, c.P.main, 18, 3.4f * fl * in); F.lamp(g - d * 3.4f + kUp * 1.2f, c.P.hot, 9, 2.4f * fl);
	holdBeam(F, g - d * 2.7f + kUp * 1.05f, g - d * 6.2f + kUp * .3f, 2.4f, .3f, al(c.P.hot, .34f * fl), 1.6f, Paint::Rays); holdRing(F, g + kUp * .08f, 3.4f, .16f, .3f, al(c.P.main, .7f), 1.8f, Paint::RingInk); F.hold(Form::Card, int(Paint::Glow), 0, g + kUp * 2, 7, .3f, al(c.P.main, .22f * fl), 1.4f); // Licht faellt aus der Tuer
	for (int i = 0; i < 3 && F.every(S.acc[0], 60, dt); ++i) { const V3 o = ringAt({}, F.rng.range(0, kTau), F.rng.range(3.2f, 5)); Burst b = glimmer(c.P, 1); b.v0 = 3; b.v1 = 6; b.grav = 0; b.life = .7f; F.burst(g + o + kUp * F.rng.range(.2f, 2), o * -1.f, 1, b); } if (F.every(S.acc[1], 3, dt)) F.burst(g + kUp * 5, kUp, 1, [&] { Burst b = staub(c.P, 1); b.c0 = hex(0x3a3a44); b.v0 = .5f; b.v1 = 1.5f; return b; }()); // Rauch aus dem Kamin, alles zieht hinein
}
void schluss(Ctx& c, const ArmCue& q) {
	FxKit& F = c.F; const V3 p = F.onGround(q.p); V3 d{1, 0, 0}; for (const ArmCue& o : c.X.g.mod.waffen.cues) if (o.sig == q.sig && o.note == ArmNote::Fire && o.pl == q.pl) d = level(o.d);
	if (q.part == 0) { recipe::impact(F, p, d, c.P, 1.4f); F.dust(p, 4.2f, 30, hex(0xb9a88a)); F.cracks(p, 4.4f, 6, c.P.main); F.ring(p + kUp * .12f, kUp, 2.6f, 7, 1.2f, .5f, al(hex(0xb9a88a), .8f), 1, Paint::Shockwave); F.debris(p + kUp, kUp, 14, 8, .2f, hex(0x5a4028), FxKit::Wood); F.burst(p + kUp * .5f, kUp, 12, staub(c.P, 2.4f)); F.burst(p + kUp, kUp, 50, span(c.P, 1.4f)); F.push(p, 12, 1.4f); F.kick(.7f, -kUp, 3); F.stop(.08f); F.flash(c.P.hot, .06f); F.blink(p + kUp * 2, c.P.main, 18, 5, .4f); F.play("hueter.einschlag", p, 1, .7f); F.play("hueter.faellt", p, .9f, 1); return; } // das Haus setzt auf
	if (q.part != 2) return; const V3 hub = p + kUp * 1.6f; F.flare(hub, 5, .2f, c.P.hot, 3.6f); F.shape(Form::Card, int(Paint::Star), 0, hub, 1, 11, .4f, c.P.hot, al(c.P.main, 0), 3.4f); F.rays(hub, 7, .5f, c.P.main, 2.2f); F.column(p, 10, 2.6f, .6f, c.P.main, 2.6f); for (int i = 0; i < 2; ++i) F.ring(p + kUp * (.12f + 1.4f * float(i)), kUp, 1, 7.5f - 2 * float(i), 1.1f, .5f, i ? c.P.hot : c.P.main, 2.2f, Paint::Shockwave);
	F.debris(hub, kUp, 26, 11, .34f, hex(0x4a3422), FxKit::Wood, c.P.main, .6f); F.plates(p, 10, 3, 4, hex(0x4a3422), FxKit::Wood); Burst sp = span(c.P, 2); sp.v0 = 5; sp.v1 = 15; F.burst(hub, kUp, 90, sp); Burst gl = glimmer(c.P, 1.8f); gl.v0 = 2; gl.v1 = 9; gl.life = 2.6f; F.burst(hub, kUp, 80, gl); F.burst(hub, kUp, 12, staub(c.P, 3)); F.decal(p, 3.8f, 9, al(c.P.dark, .8f), al(c.P.main, .6f), Paint::Scorch, yawOf(d), 1.4f);
	F.push(p, 13, 1.5f); F.kick(.8f, {}, 3); F.stop(.1f); F.flash(c.P.hot, .1f); F.blink(hub, c.P.main, 22, 6, .5f); F.play("hueter.platzt", p, 1, .7f); F.play("ton.pauke", p, 1, .8f); F.play("ton.chor", p, .7f, 1); // die Tuer schlaegt zu, das Haus zerspringt in Balken und Licht
}
} // namespace heim

// ================================================================== Nachtschwinge (Velune): Nacht, Falter, gestohlene Lichter
namespace nacht {
Burst falter(const Pal& P, float s) { Burst b = mote(Mote::Moth, P.main, al(P.cold, 0), 1.8f, .09f * s, 2, .5f, 2.5f); b.curl = 1.4f; b.drag = 1.4f; b.grav = -.2f; b.cone = 1.4f; return b; }
Burst staub(const Pal& P, float s) { Burst b = mote(Mote::Soft, al(P.cold, .8f), al(P.cold, 0), 1.2f, .05f * s, 1.6f, .2f, 1); b.grav = .5f; b.drag = 2; b.curl = .5f; return b; }
Burst licht(const Pal& P, float s) { Burst b = mote(Mote::Star, P.hot, al(P.hot, 0), 3.4f, .10f * s, 1.2f, .3f, 1.5f); b.grav = -.8f; b.drag = 2; return b; }
void fluegel(FxKit& F, const Pal& P, V3 p, V3 d, float span, float a) { const V3 w = side(d); for (float sg : {-1.f, 1.f}) { const V3 tipA = p + w * (sg * span) - d * (span * .55f) + kUp * (span * .34f), tipB = p + w * (sg * span * .7f) - d * (span * .95f) - kUp * (span * .12f); holdBeam(F, p, tipA, span * .62f, .3f, al(P.dark, .86f * a), .1f, Paint::Veil); holdBeam(F, p - d * .2f, tipB, span * .5f, .3f, al(P.cold, .6f * a), .6f, Paint::Veil); holdBeam(F, p + d * .1f, tipA + d * .1f, .12f, .3f, al(P.main, a), 2.8f, Paint::Needle); F.hold(Form::Card, int(Paint::Glow), 0, mix(p, tipA, .62f), span * .34f, .3f, al(P.main, .9f * a), 2.4f); F.hold(Form::Card, int(Paint::Star), 0, mix(p, tipA, .62f), span * .16f, .3f, al(P.hot, a), 3.2f); } } // zwei Fluegelpaare mit Augenflecken
void klinge(Ctx& c, Hand& H, const Blade& B, bool sw, float dt) { FxKit& F = c.F; H.tr[0].span = .3f; if (H.hot > 0) { H.tr[0].draw(F, al(c.P.dark, .8f * H.hot), al(c.P.cold, 0), .3f, Paint::Veil); H.tr[0].draw(F, al(c.P.main, .8f * H.hot), al(c.P.main, 0), 2.4f, Paint::Rays); } if (sw ? F.every(H.acc[0], 16, dt) : F.every(H.acc[2], 1, dt)) F.burst(mix(B.a, B.b, F.rng.f()), kUp, 1, sw ? staub(c.P, 1) : falter(c.P, .6f)); }
void treffer(Ctx& c, V3 p, V3 d, float s) { FxKit& F = c.F; for (float sg : {-1.f, 1.f}) F.arc(p, d, side(d) * sg + kUp * .5f, .9f, .1f, 1.2f * s, .7f, .34f, al(c.P.dark, .85f), .2f, Paint::Veil); F.flare(p, .9f * s, .1f, c.P.hot); F.burst(p, kUp - d * .3f, int(5 * s), falter(c.P, 1)); F.burst(p, kUp, int(10 * s), staub(c.P, 1)); F.blink(p, c.P.main, 5, 2, .15f); F.after(.12f, [=, P = c.P](FxKit& k) { k.beam(p, p + kUp * 1.8f - d * .8f, .12f, .4f, P.hot, 3.2f, Paint::Needle).arg[0] = .3f; k.burst(p + kUp * .4f, kUp, 2, licht(P, 1)); }); } // zwei Fluegel schlagen zu, ein Licht steigt aus der Wunde
void los(Ctx& c, const ArmCue& q) { FxKit& F = c.F; const V3 d = level(q.d); for (float sg : {-1.f, 1.f}) { F.arc(q.p, d, side(d) * sg + kUp * .4f, 1.1f, .3f, 3.4f, 1.6f, .45f, al(c.P.dark, .9f), .2f, Paint::Veil); F.arc(q.p, d, side(d) * sg + kUp * .4f, 1.1f, .3f, 3.5f, .14f, .4f, c.P.main, 2.6f, Paint::Needle); } F.flare(q.p, 1.6f, .14f, c.P.main); F.ring(q.p, d, 3, .4f, .5f, .4f, al(c.P.cold, .8f), 1.2f, Paint::RingSoft); F.burst(q.p, d, 40, falter(c.P, 1.3f)); F.burst(q.p, d, 40, staub(c.P, 1.4f)); F.kick(.34f, d, 3); F.flash(c.P.dark, .12f); F.play("hueter.schwung", q.p, 1, .6f); F.play("ton.geigen", q.p, .7f, .7f); } // die Schwinge geht auf, es wird einen Augenblick dunkel
void schuss(Ctx& c, const ArmShot& s, Seen& S, float dt) { FxKit& F = c.F; const V3 d = norm(s.v, {1, 0, 0}), w = side(level(d)); const float beat = .75f + .25f * std::sin(s.t * 30); fluegel(F, c.P, s.p, d, 2.6f * beat + .6f, 1); F.lamp(s.p, c.P.main, 12, 2.6f); F.hold(Form::Card, int(Paint::Glow), 0, s.p, 1.2f, .3f, c.P.hot, 3);
	S.wake.span = .34f; S.wake.add(s.p - w * 2.4f, s.p + w * 2.4f, c.X.st.clock); S.wake.draw(F, al(c.P.dark, .7f), al(c.P.cold, 0), .3f, Paint::Veil); for (int i = 0; i < 4 && F.every(S.acc[0], 160, dt); ++i) F.burst(s.p + w * F.rng.range(-2.4f, 2.4f) - d * F.rng.range(0, 2), -d, 1, i ? staub(c.P, 1.2f) : falter(c.P, 1.2f)); if (F.every(S.acc[1], 9, dt)) F.decal(F.onGround(s.p), 2.2f, 4, al(c.P.dark, .7f), al(c.P.cold, .3f), Paint::Scorch, yawOf(d), .3f); } // ihr Schatten zieht ueber den Boden
void beruehrt(Ctx& c, const ArmCue& q) {
	FxKit& F = c.F; if (q.note != ArmNote::Impact) return; const Player& Q = c.X.g.players[size_t(std::clamp(q.pl, 0, int(c.X.g.players.size()) - 1))]; const V3 home = Q.m.p + kUp * 1.3f, mid = mix(q.p, home, .5f) + kUp * 3;
	F.flare(q.p, 1.8f, .12f, c.P.hot, 3.4f); F.shape(Form::Card, int(Paint::Star), 0, q.p, .5f, 3, .26f, c.P.hot, al(c.P.main, 0), 3.2f); F.ring(q.p, q.d, .2f, 2.2f, .5f, .34f, al(c.P.dark, .9f), .3f, Paint::RingTear); F.burst(q.p, kUp, 12, falter(c.P, 1.2f)); F.burst(q.p, q.d, 16, staub(c.P, 1.3f)); F.kick(.22f, q.d, 2); F.blink(q.p, c.P.main, 9, 3, .2f); F.play("ton.harfe", q.p, .8f, 1.6f);
	F.after(.1f, [=, P = c.P](FxKit& k) { k.beam(q.p, mid, .22f, .5f, P.hot, 3.4f, Paint::Needle).arg[0] = .3f; k.burst(q.p, kUp, 5, licht(P, 1.2f)); }); F.after(.3f, [=, P = c.P](FxKit& k) { k.beam(mid, home, .22f, .5f, P.hot, 3.4f, Paint::Needle).arg[0] = .3f; k.hold(Form::Card, int(Paint::Glow), 0, mid, 1, .3f, P.hot, 3); });
	F.after(.55f, [=, P = c.P](FxKit& k) { k.flare(home, 1.6f, .16f, P.hot, 3.4f); k.ring(home, kUp, 1.4f, .3f, .2f, .4f, P.hot, 2.6f, Paint::RingInk); k.pull(home, 2.2f, 14, .4f, licht(P, 1)); k.blink(home, P.hot, 8, 3, .3f); k.play("ton.glocke", home, .6f, 1.8f); }); // das gestohlene Licht fliegt im Bogen heim
}
} // namespace nacht

// ================================================================== Kloeppel der Ebbe (Ormund): die Glocke, Ebbe, Flut
namespace ebbe {
std::shared_ptr<const PropMesh> glocke() { static const auto M = prop("relikt.glocke", [](Kit& k) { const Col bronze = hex(0x8a8a5a), verd = hex(0x5fd0a8); k.lathe(Mat::Brass, {0, 0, 0}, {{.16f, 0}, {.50f, -.10f}, {.78f, -.42f}, {.95f, -1.15f}, {1.08f, -1.72f}, {1.44f, -2.10f}, {1.52f, -2.22f}, {1.30f, -2.16f}}, 20, bronze); k.path(Mat::Brass, {{-.2f, 0, 0}, {-.16f, 0, .3f}, {0, 0, .42f}, {.16f, 0, .3f}, {.2f, 0, 0}}, .09f, 6, bronze); for (float z : {-.5f, -1.2f, -1.8f}) { const float r = z > -.6f ? .84f : z > -1.5f ? .99f : 1.20f; std::vector<V3> p; for (int i = 0; i <= 24; ++i) { const float a = kTau * float(i) / 24; p.push_back({std::cos(a) * r, std::sin(a) * r, z}); } k.path(Mat::Glow, p, .035f, 4, verd); } { std::vector<V3> p; for (int i = 0; i <= 28; ++i) { const float a = kTau * float(i) / 28; p.push_back({std::cos(a) * 1.5f, std::sin(a) * 1.5f, -2.2f}); } k.path(Mat::Glow, p, .05f, 4, hex(0xe8fff4)); }
	for (int i = 0; i < 9; ++i) { const float a = 2.4f * float(i); k.path(Mat::Glow, {{std::cos(a) * .9f, std::sin(a) * .9f, -.9f}, {std::cos(a + .1f) * 1.02f, std::sin(a + .1f) * 1.02f, -1.5f}, {std::cos(a + .16f) * 1.2f, std::sin(a + .16f) * 1.2f, -1.9f}}, .03f, 4, verd * .8f); } k.path(Mat::Brass, {{0, 0, -.2f}, {0, 0, -1.9f}}, .07f, 6, bronze * .7f); k.sphere(Mat::Brass, {0, 0, -2.05f}, {.26f, .26f, .26f}, 10, bronze * .7f); k.path(Mat::Rope, {{0, 0, .42f}, {0, .05f, 1.6f}, {0, 0, 3.2f}}, .06f, 5, hex(0x6a6048)); }); return M; }
Burst gischt(const Pal& P, float s) { Burst b = mote(Mote::Spray, al(P.hot, .9f), al(P.main, 0), 1.2f, .09f * s, 1.1f, 3, 9); b.grav = 9; b.drag = .8f; b.cone = .9f; return b; }
Burst tropfen(const Pal& P, float s) { Burst b = mote(Mote::Drop, P.hot, al(P.main, 0), 1.4f, .05f * s, 1.3f, 1, 4); b.grav = 9; b.cone = 1.2f; b.stretch = .04f; return b; }
Burst dunst(const Pal& P, float s) { Burst b = mote(Mote::Mist, al(P.main, .26f), al(P.main, 0), .3f, 1.0f * s, 2.2f, .2f, 1); b.grow = 1.8f; b.radius = .8f * s; return b; }
void klinge(Ctx& c, Hand& H, const Blade& B, bool sw, float dt) { FxKit& F = c.F; H.tr[0].span = .26f; if (H.hot > 0) { H.tr[0].draw(F, al(c.P.main, .8f * H.hot), al(c.P.main, 0), 1.6f, Paint::Wave); H.tr[0].draw(F, al(c.P.cold, .7f * H.hot), al(c.P.cold, 0), 2, Paint::BeamWeave); } if (sw) { for (int i = 0; i < 2 && F.every(H.acc[0], 30, dt); ++i) F.burst(B.b, norm(B.v, kUp), 1, tropfen(c.P, 1)); } else if (F.every(H.acc[2], 1.5f, dt)) { Burst d = tropfen(c.P, .8f); d.v0 = 0; d.v1 = .3f; F.burst(B.x.at({.80f, 0, -.12f}), -kUp, 1, d); } } // sie tropft noch
void treffer(Ctx& c, V3 p, V3 d, float s) { FxKit& F = c.F; for (int i = 0; i < 3; ++i) F.after(.09f * float(i), [=, P = c.P](FxKit& k) { k.ring(p, d, .2f + .2f * float(i), (1.1f + .55f * float(i)) * s, .10f, .34f, i == 1 ? P.cold : P.main, 2.2f - .4f * float(i), Paint::RingInk); }); F.flare(p, 1.0f * s, .1f, c.P.hot); F.burst(p, kUp - d * .4f, int(12 * s), gischt(c.P, 1)); F.burst(p, kUp, int(6 * s), tropfen(c.P, 1)); F.blink(p, c.P.main, 6, 2.4f, .25f); F.decal(F.onGround(p), .9f * s, 4, al(c.P.dark, .6f), al(c.P.main, .4f), Paint::FrostPatch, 0, .5f); F.play("ton.glocke", p, .7f, .7f); } // ein Glockenschlag: der Ton laeuft in Ringen hinaus
void los(Ctx& c, const ArmCue& q) { FxKit& F = c.F; const V3 g = F.onGround(q.p); F.flare(q.p, 1.8f, .14f, c.P.hot); F.ring(g + kUp * .1f, kUp, 9.5f, 9, .5f, .5f, al(c.P.main, .7f), 1.4f, Paint::Wave); F.burst(g + kUp * .3f, kUp, 8, dunst(c.P, 1.6f)); F.play("kraft.wasser", q.p, 1, .7f); F.play("ton.braam", q.p, .6f, 1); }
void feld(Ctx& c, const ArmField& f, Seen& S, float dt) {
	FxKit& F = c.F; const float t = c.X.st.now(); const V3 g = F.onGround(f.p);
	if (f.part == 0) { holdRing(F, g + kUp * .15f, f.r, 1.5f, .3f, al(c.P.hot, .8f), 1.6f, Paint::Wave); holdRing(F, g + kUp * .1f, f.r + 1.2f, .5f, .3f, al(c.P.main, .6f), 1.2f, Paint::RingSoft); { Shape& q = F.hold(Form::Decal, int(Paint::FrostPatch), 0, g, 10, .3f, al(c.P.dark, .55f), .3f); q.u = {1, 0, 0}; q.c1 = rgba(al(c.P.main, .25f)); } for (int i = 0; i < 14; ++i) { const V3 o = ringAt({}, kTau * float(i) / 14 + .3f * std::sin(t + float(i)), 1); holdBeam(F, g + o * (f.r + 1.6f) + kUp * .2f, g + o * std::max(.6f, f.r - 1.2f) + kUp * .2f, .7f, .3f, al(c.P.main, .5f), 1.4f, Paint::WindLines); } // das Wasser laeuft ab, zum Traeger hin
		for (int i = 0; i < 5 && F.every(S.acc[0], 150, dt); ++i) { const V3 o = ringAt({}, F.rng.range(0, kTau), 1); Burst b = gischt(c.P, 1); b.v0 = 4; b.v1 = 8; b.grav = 4; F.burst(g + o * f.r + kUp * .3f, o * -1.f + kUp * .4f, 1, b); } F.lamp(g + kUp * 3, c.P.main, 16, 2); }
	if (f.part != 1) return; const bool toll = f.wait <= 0; const float sw = toll ? .5f * std::cos(f.t * 9) * (1 - sat(f.t / f.life)) : -.5f * sat(1 - f.wait / .78f); const V3 hang = g + kUp * 7.2f; c.X.st.put(glocke(), Xf{hang, Quat::axis({0, 1, 0}, sw)}, {}, 0x474c0000u + f.id, {1.5f, 1.5f, 1.5f}); F.lamp(hang - kUp * 2.6f, c.P.main, 14, toll ? 4.f : 2.f); holdBeam(F, hang + kUp * 5, hang + kUp * 12, .1f, .3f, al(c.P.cold, .5f), .8f, Paint::Needle);
	if (!toll) { F.hold(Form::Card, int(Paint::Glow), 0, hang - kUp * 2.4f, 5 + sat(1 - f.wait / .78f) * 2, .3f, al(c.P.main, .3f), 1.6f); return; } holdRing(F, g + kUp * .3f, f.r, 2.2f, .3f, al(c.P.hot, .9f), 2, Paint::Wave); holdRing(F, g + kUp * 1.3f, f.r - .3f, 1.2f, .3f, al(c.P.main, .7f), 1.6f, Paint::Wave); holdRing(F, g + kUp * .1f, f.r + .8f, .4f, .3f, c.P.hot, 2.4f, Paint::RingInk); // die Flut laeuft als Wand hinaus
	if (!S.born) { S.born = true; F.wall(g, .8f, 10, 2.6f, .7f, al(c.P.main, .7f), 1.6f); F.column(g, 10, 2.2f, .6f, c.P.hot, 2.6f); F.flare(hang - kUp * 2.6f, 5, .2f, c.P.hot, 3.4f); F.rays(hang - kUp * 2.6f, 7, .5f, c.P.main, 2); for (int i = 0; i < 4; ++i) F.after(.1f * float(i), [=, P = c.P](FxKit& k) { k.ring(hang - kUp * 3.2f, kUp, 1.6f, 6 + 2.4f * float(i), .14f, .6f, i % 2 ? P.cold : P.hot, 2.4f, Paint::RingInk); }); Burst sp = gischt(c.P, 1.8f); sp.v0 = 5; sp.v1 = 14; F.burst(g + kUp * .4f, kUp, 110, sp); F.burst(g + kUp, kUp, 12, dunst(c.P, 2.6f)); F.warp(g + kUp * 2, 1, 9, .6f, 1); F.push(g, 14, 1.5f); F.kick(.8f, {}, 3); F.stop(.09f); F.flash(c.P.hot, .09f); F.blink(g + kUp * 3, c.P.main, 24, 6, .6f); F.play("ton.glocke", g, 1, .5f); F.play("ton.braam", g, 1, .7f); F.play("kraft.wasser", g, 1, 1); }
	for (int i = 0; i < 6 && F.every(S.acc[0], 200, dt); ++i) { const V3 o = ringAt({}, F.rng.range(0, kTau), 1); F.burst(g + o * f.r + kUp * .4f, o + kUp * 1.2f, 1, gischt(c.P, 1.5f)); }
}
void beruehrt(Ctx& c, const ArmCue& q) { FxKit& F = c.F; if (q.note != ArmNote::Impact) return; F.flare(q.p, 1.2f, .1f, c.P.hot); F.ring(q.p, kUp, .2f, 1.8f, .3f, .34f, c.P.main, 2, Paint::RingInk); F.burst(q.p, kUp, 16, gischt(c.P, 1.3f)); F.kick(.16f, q.d); }
void schluss(Ctx& c, const ArmCue& q) { FxKit& F = c.F; if (q.part != 1) return; const V3 p = F.onGround(q.p); F.decal(p, 9, 8, al(c.P.dark, .6f), al(c.P.main, .3f), Paint::FrostPatch, 0, .4f); for (int i = 0; i < 20; ++i) { const V3 o = ringAt({}, F.rng.range(0, kTau), F.rng.range(1, 9)); Burst d = tropfen(c.P, 1.2f); d.v0 = -9; d.v1 = -5; d.cone = .2f; d.floor = p.z; F.burst(p + o + kUp * 7, kUp, 4, d); } F.burst(p + kUp * .4f, kUp, 14, dunst(c.P, 3)); F.ring(p + kUp * .1f, kUp, 9.5f, 2, .5f, 1.2f, al(c.P.main, .5f), 1.2f, Paint::RingSoft); F.play("ton.glocke", p, .5f, .5f); } // es regnet nach, der Ton haengt nach
} // namespace ebbe

// ================================================================== Kernholz (Eldorn): ein Hain waechst, brennt und zerspringt im Frost
namespace hain {
std::shared_ptr<const PropMesh> baum() { static const auto M = prop("relikt.baum", [](Kit& k) { const Col bark = hex(0x3a2c20), core = hex(0xf0a070); k.path(Mat::Bark, {{0, 0, -.4f}, {.06f, .02f, 1.2f}, {-.05f, .06f, 2.6f}, {.08f, -.04f, 3.9f}, {0, 0, 5.2f}}, .34f, 7, bark, .05f); k.path(Mat::Glow, {{.20f, .16f, .2f}, {.24f, .16f, 1.3f}, {.12f, .20f, 2.5f}}, .05f, 4, core);
	for (int i = 0; i < 9; ++i) { const float a = 2.4f * float(i), z = 1.8f + .38f * float(i), l = 1.9f - .14f * float(i); const V3 o{0, 0, z}, d{std::cos(a), std::sin(a), .5f}; k.path(Mat::Bark, {o, o + d * (l * .5f) + V3{0, 0, .2f}, o + d * l + V3{0, 0, .7f}}, .12f, 5, bark, .02f); const V3 e = o + d * (l * .5f) + V3{0, 0, .2f}; k.path(Mat::Bark, {e, e + V3{-d.y, d.x, .6f} * (l * .34f), e + V3{-d.y, d.x, 1.2f} * (l * .5f)}, .06f, 4, bark, .012f); k.path(Mat::Bark, {e, e + V3{d.y, -d.x, .8f} * (l * .3f)}, .05f, 4, bark, .01f); } // Aeste wie ein Geweih
	for (int i = 0; i < 5; ++i) { const float a = 1.3f * float(i); k.path(Mat::Bark, {{0, 0, .2f}, {std::cos(a) * .7f, std::sin(a) * .7f, .05f}, {std::cos(a) * 1.5f, std::sin(a) * 1.5f, -.3f}}, .14f, 5, bark, .03f); } }); return M; }
const Col kRot = hex(0x9ac84a), kBrand = hex(0xff9a3a), kFrost = hex(0xdaf2ff);
Burst blatt(Col c, float glow, float s) { Burst b = mote(Mote::Leaf, c, al(c, 0), glow, .12f * s, 1.8f, 1, 4); b.spin = 5; b.drag = 2; b.grav = 1.2f; b.curl = .7f; b.cone = 1.3f; b.wind = .8f; if (glow < .5f) b.flags = kLit; return b; }
Burst spore(float s) { Burst b = mote(Mote::Pollen, kRot, al(kRot, 0), 1.8f, .04f * s, 2.2f, .2f, 1); b.grav = -.3f; b.curl = .6f; b.radius = .5f * s; return b; }
Burst flamme(float s) { Burst b = mote(Mote::Flame, kBrand, al(hex(0xa83a1a), 0), 2.6f, .5f * s, .8f, .5f, 2); b.grow = .5f; b.grav = -2.4f; b.cone = .4f; b.radius = .3f * s; return b; }
Burst schnee(float s) { Burst b = mote(Mote::Snow, kFrost, al(kFrost, 0), 1.6f, .06f * s, 2.4f, .3f, 2); b.drag = 2; b.grav = .9f; b.curl = .5f; b.cone = 1.4f; return b; }
void klinge(Ctx& c, Hand& H, const Blade& B, bool sw, float dt) { FxKit& F = c.F; H.tr[0].span = .26f; if (H.hot > 0) { H.tr[0].draw(F, al(c.P.dark, .8f * H.hot), al(c.P.dark, 0), .1f, Paint::SlashInk); H.tr[0].draw(F, al(c.P.main, .8f * H.hot), al(c.P.cold, 0), 2, Paint::WindLines); } const int season = int(c.X.st.now() / 4) % 3; if (sw) { for (int i = 0; i < 2 && F.every(H.acc[0], 26, dt); ++i) F.burst(mix(B.a, B.b, F.rng.range(.3f, 1)), norm(B.v, kUp), 1, season == 0 ? blatt(kRot, .2f, 1) : season == 1 ? blatt(kBrand, 2.6f, 1) : schnee(1)); } else if (F.every(H.acc[2], 1.4f, dt)) F.burst(mix(B.a, B.b, F.rng.f()), kUp, 1, season == 0 ? spore(.8f) : season == 1 ? blatt(kBrand, 2.6f, .7f) : schnee(.7f)); } // die Klinge traegt reihum Laub, Glut und Schnee
void treffer(Ctx& c, V3 p, V3 d, float s) { FxKit& F = c.F; const V3 g = F.onGround(p); F.arc(p, d, kUp, 1.1f, .2f, 1.3f * s, .3f, .2f, c.P.dark, .1f, Paint::SlashInk); F.arc(p, d, -kUp, .9f, .2f, 1.1f * s, .12f, .18f, c.P.main, 2.6f, Paint::Slash); F.debris(p, kUp - d * .5f, int(5 * s), 6, .12f, hex(0x3a2c20), FxKit::Wood, c.P.main, .5f); F.burst(p, kUp - d * .3f, int(8 * s), blatt(kRot, .2f, 1)); F.blink(p, c.P.main, 6, 2.2f, .2f); F.spikes(g, kUp + d * .4f, 3, 1.1f * s, .5f, 1.2f, hex(0x3a2c20), FxKit::Root, c.P.main, .5f); } // Wurzeln brechen unter dem Getroffenen auf
void los(Ctx& c, const ArmCue& q) { FxKit& F = c.F; const V3 g = F.onGround(q.p + level(q.d)); F.flare(q.p, 1.8f, .14f, c.P.hot); F.cracks(g, 2.6f, 4, c.P.main, yawOf(q.d)); recipe::thorns(F, g, level(q.d), 6); F.burst(q.p, kUp, 20, blatt(kRot, .2f, 1.2f)); F.kick(.4f, q.d, 2); F.play("kraft.wurzel", q.p, 1, .8f); F.play("hueter.grollt", q.p, .7f, .8f); }
void feld(Ctx& c, const ArmField& f, Seen& S, float dt) {
	FxKit& F = c.F; if (f.part != 2) return; const V3 g = F.onGround(f.p); const float T = (1.6f - std::max(0.f, f.wait)) + f.t, t = c.X.st.now(), grow = sat(T / .45f), gs = 1 - (1 - grow) * (1 - grow); const int season = T < .8f ? 0 : T < 1.6f ? 1 : 2; const Col sc = season == 0 ? kRot : season == 1 ? kBrand : kFrost;
	for (int i = 0; i < 9; ++i) { const float a = kTau * float(i) / 9 + .2f * std::sin(float(i) * 3.1f), rr = i == 8 ? 0.f : f.r * (.62f + .2f * float(i % 3) / 2), sz = (i == 8 ? 1.25f : .62f + .12f * float(i % 4)) * gs; const V3 at = F.onGround(g + ringAt({}, a, rr)) - kUp * (5.4f * sz * (1 - gs)); c.X.st.put(baum(), Xf{at, qYaw(a * 2.7f) * Quat::axis({1, 0, 0}, .08f * std::sin(t * 3 + float(i)) + (season == 2 ? .0f : .03f))}, {}, 0x42410000u + f.id * 16 + uint32_t(i), {sz, sz, sz}); const V3 crown = at + kUp * (4.4f * sz);
		if (season == 1) { F.hold(Form::Card, int(Paint::Glow), 0, crown, 3.4f * sz, .3f, al(kBrand, .5f), 2.2f); if (F.every(S.acc[0], 30, dt)) F.burst(crown + ringAt({}, F.rng.range(0, kTau), 1.2f * sz), kUp, 1, flamme(1.5f * sz)); } else if (season == 2) { F.hold(Form::Card, int(Paint::Glow), 0, crown, 3.0f * sz, .3f, al(kFrost, .4f), 1.8f); holdBeam(F, at + kUp * (.2f * sz), at + kUp * (5.2f * sz), .5f * sz, .3f, al(kFrost, .5f), 1.6f, Paint::Needle); } else F.hold(Form::Card, int(Paint::Glow), 0, crown, 2.6f * sz, .3f, al(kRot, .28f), 1.4f); }
	{ Shape& q = F.hold(Form::Decal, int(season == 2 ? Paint::FrostPatch : Paint::Scorch), 0, g, f.r * 1.25f, .3f, al(season == 0 ? hex(0x2a3418) : season == 1 ? hex(0x2a1408) : kFrost, .8f * gs), season == 2 ? 1.2f : .5f); q.u = {1, 0, 0}; q.c1 = rgba(al(sc, .6f)); } holdRing(F, g + kUp * .08f, f.r, .26f, .3f, al(sc, .8f * gs), 1.8f, Paint::RingTear); F.lamp(g + kUp * 3, sc, 18, 3 * gs);
	if (!S.born) { S.born = true; F.cracks(g, f.r * 1.1f, 4, c.P.main); F.dust(g, f.r, 24, hex(0x6a5a44)); F.plates(g, 12, f.r * .8f, 2.4f, hex(0x4a3a2a), FxKit::Root); F.push(g, 10); F.kick(.5f, kUp, 3); F.play("kraft.wurzel", g, 1, .6f); F.play("hueter.grollt", g, 1, .6f); } // der Hain bricht aus dem Boden
	if (season == 1 && !S.used) { S.used = true; F.flare(g + kUp * 3, 6, .2f, kBrand, 3); F.ring(g + kUp * .1f, kUp, .5f, f.r + 2, .9f, .5f, kBrand, 2.2f, Paint::Shockwave); F.column(g, 8, 2.6f, .6f, kBrand, 2.2f); F.kick(.45f, {}, 2); F.flash(kBrand, .06f); F.play("kraft.glut", g, 1, .9f); } // der Brand faehrt in die Kronen
	if (season == 2 && !S.back) { S.back = true; F.ring(g + kUp * .1f, kUp, f.r + 3, .5f, .8f, .5f, kFrost, 2, Paint::RingSoft); F.flash(kFrost, .06f); F.kick(.3f, {}, 2); F.burst(g + kUp * 4, kUp, 40, schnee(1.6f)); F.play("kraft.frost", g, 1, 1); } // der Winter kommt von aussen herein
	for (int i = 0; i < 3 && F.every(S.acc[1], season == 1 ? 110.f : 60.f, dt); ++i) { const V3 o = g + ringAt({}, F.rng.range(0, kTau), f.r * std::sqrt(F.rng.f())); if (season == 0) F.burst(o + kUp * F.rng.range(.2f, 4), kUp, 1, i ? spore(1.2f) : blatt(kRot, .2f, 1.2f)); else if (season == 1) F.burst(o + kUp * F.rng.range(.2f, 4.5f), kUp, 1, i ? blatt(kBrand, 2.8f, 1.2f) : flamme(1.2f)); else F.burst(o + kUp * F.rng.range(3, 6), -kUp, 1, schnee(1.3f)); }
	if (season == 0 && F.every(S.acc[2], 8, dt)) F.spikes(g + ringAt({}, F.rng.range(0, kTau), f.r * F.rng.f()), kUp, 1, 1.3f, .2f, 1.0f, hex(0x3a2c20), FxKit::Root, kRot, .6f);
}
void beruehrt(Ctx& c, const ArmCue& q) { FxKit& F = c.F; if (q.note != ArmNote::Tick) return; const V3 p = F.onGround(q.p); if (q.part == 0) F.ring(p + kUp * .1f, kUp, q.k, q.k * .5f, .3f, .34f, al(kRot, .7f), 1.4f, Paint::RingTear); else if (q.part == 1) { F.ring(p + kUp * .1f, kUp, q.k * .4f, q.k, .4f, .3f, al(kBrand, .8f), 2, Paint::RingTear); F.burst(p + kUp * .3f, kUp, 6, flamme(1.6f)); } else F.ring(p + kUp * .1f, kUp, q.k * .6f, q.k, .2f, .4f, kFrost, 1.8f, Paint::RingInk); F.kick(.1f); (void)c; }
void schluss(Ctx& c, const ArmCue& q) {
	FxKit& F = c.F; if (q.part != 2) return; const V3 p = F.onGround(q.p), hub = p + kUp * 2.6f; const Pal ice = [&] { Pal x = c.P; x.main = kFrost; x.cold = hex(0x8fc8f2); return x; }(); recipe::frostField(F, p, ice, 1.5f); F.flare(hub, 6, .2f, c.P.hot, 3.6f); F.shape(Form::Card, int(Paint::Star), 0, hub, 1, 12, .4f, kFrost, al(kFrost, 0), 3.2f); F.column(p, 11, 3, .6f, kFrost, 2.6f); for (int i = 0; i < 2; ++i) F.ring(p + kUp * (.12f + 2 * float(i)), kUp, 1, 8.5f - 2 * float(i), 1.3f, .5f, i ? c.P.main : kFrost, 2.2f, Paint::Shockwave);
	for (int i = 0; i < 9; ++i) { const V3 at = p + ringAt({}, kTau * float(i) / 9, i == 8 ? 0.f : q.k * .7f); F.debris(at + kUp * 2.5f, kUp, 7, 9, .34f, hex(0x3a2c20), FxKit::Wood, kFrost, .5f); F.debris(at + kUp * 3.5f, kUp, 5, 10, .26f, hex(0x9fd0f4), FxKit::Ice, kFrost, .7f); F.spikes(at, kUp + ringAt({}, kTau * float(i) / 9, .3f), 1, 1.6f + .5f * float(i % 3), .2f, 3, hex(0x3a2c20), FxKit::Wood, kFrost, .4f); } // Splitter und Stuempfe bleiben
	F.burst(hub, kUp, 110, schnee(2)); F.burst(hub, kUp, 40, blatt(kFrost, 1.6f, 1.4f)); F.decal(p, q.k * 1.3f, 10, al(kFrost, .7f), al(c.P.main, .4f), Paint::FrostPatch, 0, 1); F.push(p, 14, 1.5f); F.kick(.85f, {}, 3); F.stop(.1f); F.flash(kFrost, .1f); F.blink(hub, kFrost, 24, 6, .6f); F.play("hueter.bricht", p, 1, .7f); F.play("kraft.frost", p, 1, .7f); F.play("ton.pauke", p, 1, .7f);
	F.after(.5f, [=](FxKit& k) { Burst s = schnee(1.4f); s.radius = 4; s.v0 = 0; s.v1 = .5f; s.life = 3; k.burst(p + kUp * 5, -kUp, 50, s); });
}
} // namespace hain

// ------------------------------------------------------------------ der Mitspieler
struct Akt { // was eine Boss-Waffe auf der Buehne tut; nullptr: nichts
	V3 la, lb; // Spur: von hier bis hier auf der Waffe
	void (*klinge)(Ctx&, Hand&, const Blade&, bool, float); void (*treffer)(Ctx&, V3, V3, float); void (*los)(Ctx&, const ArmCue&); void (*beruehrt)(Ctx&, const ArmCue&); void (*schluss)(Ctx&, const ArmCue&); void (*feld)(Ctx&, const ArmField&, Seen&, float); void (*schuss)(Ctx&, const ArmShot&, Seen&, float);
};
const Akt* akt(Relik r) {
	static const std::map<Relik, Akt> T = {
		{Relik::Mahlgast, {{.52f, 0, 0}, {.92f, 0, 0}, [](Ctx& c, Hand& H, const Blade& B, bool sw, float dt) { mahl::klinge(c, H, B.a, B.b, sw, dt); }, mahl::treffer, mahl::los, mahl::beruehrt, mahl::schluss, mahl::feld, nullptr}},
		{Relik::Glimmrachen, {{.10f, 0, 0}, {.66f, 0, -.12f}, [](Ctx& c, Hand& H, const Blade& B, bool sw, float dt) { glimm::klinge(c, H, B.a, B.b, B.a2, B.b2, sw, dt, (B.x * Xf{{.055f, 0, .030f}, Quat{}}).at({.30f, 0, .09f})); }, glimm::treffer, glimm::los, glimm::beruehrt, glimm::schluss, glimm::feld, nullptr}},
		{Relik::Thalassa, {{.72f, 0, 0}, {1.34f, 0, 0}, [](Ctx& c, Hand& H, const Blade& B, bool sw, float dt) { flut::klinge(c, H, B.a, B.b, B.v, sw, dt); }, flut::treffer, flut::los, flut::beruehrt, flut::schluss, flut::feld, nullptr}},
		{Relik::Halmar, {{.84f, 0, 0}, {1.36f, 0, 0}, [](Ctx& c, Hand& H, const Blade& B, bool sw, float dt) { halm::klinge(c, H, B.a, B.b, B.v, sw, dt); }, halm::treffer, halm::los, nullptr, halm::schluss, halm::feld, nullptr}},
		{Relik::Nyxar, {{.95f, 0, .10f}, {.34f, 0, .60f}, [](Ctx& c, Hand& H, const Blade& B, bool sw, float dt) { krone::klinge(c, H, B.a, B.b, B.v, sw, dt); }, krone::treffer, krone::los, krone::beruehrt, krone::schluss, krone::feld, [](Ctx& c, const ArmShot& q, Seen&, float) { krone::schuss(c, q); }}},
		{Relik::Aurelion, {{.30f, 0, 0}, {1.44f, 0, 0}, [](Ctx& c, Hand& H, const Blade& B, bool sw, float dt) { sonne::klinge(c, H, B.a, B.b, B.v, sw, dt); }, sonne::treffer, sonne::los, sonne::beruehrt, sonne::schluss, sonne::feld, nullptr}},
		{Relik::Hortulan, {{.56f, 0, 0}, {.90f, 0, .08f}, korn::klinge, korn::treffer, korn::los, korn::beruehrt, nullptr, nullptr, korn::schuss}},
		{Relik::Strohkoenig, {{.95f, 0, .10f}, {.34f, 0, .62f}, kraehe::klinge, kraehe::treffer, kraehe::los, kraehe::beruehrt, kraehe::schluss, nullptr, kraehe::schuss}},
		{Relik::Unk, {{.62f, 0, 0}, {1.08f, 0, .10f}, teich::klinge, teich::treffer, teich::los, teich::beruehrt, teich::schluss, teich::feld, nullptr}},
		{Relik::Hecke, {{.10f, 0, 0}, {.67f, 0, 0}, schere::klinge, schere::treffer, schere::los, schere::beruehrt, schere::schluss, schere::feld, nullptr}},
		{Relik::Ysra, {{.60f, 0, 0}, {1.07f, 0, 0}, rose::klinge, rose::treffer, rose::los, rose::beruehrt, rose::schluss, rose::feld, nullptr}},
		{Relik::Trommler, {{.56f, 0, 0}, {.90f, 0, 0}, trommel::klinge, trommel::treffer, trommel::los, trommel::beruehrt, trommel::schluss, trommel::feld, nullptr}},
		{Relik::Saeumer, {{.80f, 0, 0}, {1.34f, 0, 0}, saum::klinge, saum::treffer, saum::los, saum::beruehrt, saum::schluss, saum::feld, nullptr}},
		{Relik::Heimweh, {{.56f, 0, 0}, {.90f, 0, 0}, heim::klinge, heim::treffer, heim::los, nullptr, heim::schluss, heim::feld, nullptr}},
		{Relik::Velune, {{-.76f, 0, .05f}, {.76f, 0, .05f}, nacht::klinge, nacht::treffer, nacht::los, nacht::beruehrt, nullptr, nullptr, nacht::schuss}},
		{Relik::Ormund, {{.56f, 0, 0}, {.90f, 0, 0}, ebbe::klinge, ebbe::treffer, ebbe::los, ebbe::beruehrt, ebbe::schluss, ebbe::feld, nullptr}},
		{Relik::Eldorn, {{.30f, 0, 0}, {1.44f, 0, 0}, hain::klinge, hain::treffer, hain::los, hain::beruehrt, hain::schluss, hain::feld, nullptr}},
		{Relik::Aschenbraut, {{.95f, 0, .10f}, {.34f, 0, .62f}, schleier::klinge, schleier::treffer, schleier::los, schleier::beruehrt, schleier::schluss, schleier::feld, nullptr}},
		{Relik::Vharok, {{.56f, 0, 0}, {.90f, 0, 0}, esse::klinge, esse::treffer, esse::los, esse::beruehrt, esse::schluss, esse::feld, esse::schuss}},
		{Relik::Zeigerstich, {{.80f, 0, 0}, {1.34f, 0, 0}, zeiger::klinge, zeiger::treffer, zeiger::los, zeiger::beruehrt, zeiger::schluss, zeiger::feld, nullptr}},
		{Relik::Sandmann, {{.70f, 0, 0}, {1.07f, 0, 0}, traum::klinge, traum::treffer, traum::los, traum::beruehrt, traum::schluss, traum::feld, nullptr}},
		{Relik::Orun, {{.14f, 0, 0}, {1.06f, 0, 0}, stunde::klinge, stunde::treffer, stunde::los, nullptr, stunde::schluss, stunde::feld, nullptr}},
		{Relik::Siebenschnur, {{-.76f, 0, .05f}, {.76f, 0, .05f}, drache::klinge, drache::treffer, drache::los, drache::beruehrt, nullptr, nullptr, drache::schuss}},
		{Relik::Skerrin, {{-.76f, 0, .05f}, {.76f, 0, .05f}, glas::klinge, glas::treffer, glas::los, glas::beruehrt, glas::schluss, glas::feld, glas::schuss}},
		{Relik::Reif, {{.10f, 0, 0}, {.67f, 0, .14f}, reif::klinge, reif::treffer, reif::los, nullptr, reif::schluss, reif::feld, nullptr}},
		{Relik::Frostine, {{.14f, 0, 0}, {1.07f, 0, 0}, tanz::klinge, tanz::treffer, tanz::los, nullptr, tanz::schluss, tanz::feld, nullptr}},
		{Relik::Firnvater, {{.30f, 0, 0}, {1.44f, 0, 0}, firn::klinge, firn::treffer, firn::los, firn::beruehrt, nullptr, nullptr, firn::schuss}},
		{Relik::Schlacke, {{.56f, 0, 0}, {.90f, 0, 0}, glutfaust::klinge, glutfaust::treffer, glutfaust::los, glutfaust::beruehrt, glutfaust::schluss, glutfaust::feld, nullptr}},
	}; const auto i = T.find(r); return i == T.end() ? nullptr : &i->second;
}
struct RelicActor final : StageActor {
	std::vector<Hand> h; std::vector<V3> tip; std::map<uint32_t, Seen> seenF, seenS; uint32_t seen = 0; bool first = true;
	void reset() override { h.clear(); tip.clear(); seenF.clear(); seenS.clear(); seen = 0; first = true; }
	void event(StageCtx& X, const GameEvent& e) override {
		if (e.kind != EvKind::Effect || e.a != "klinge.treffer") return; const Arms& W = X.g.mod.waffen;
		for (size_t i = 0; i < X.g.players.size(); ++i) { const Player& Q = X.g.players[i]; const Relik R = W.relic(X.g, int(i)); const Akt* A = akt(R); if (!A || Q.fight.cur == Strike::None || dist(e.p, Q.m.p) > strikeDef(Q.fight.cur).reach + 2.5f) continue;
			Ctx c{X, X.fx, palOf(R)}; if (A->treffer) A->treffer(c, e.p, level(len(e.d) > .1f ? e.d : e.p - Q.m.p), .75f + .25f * std::min(2.f, e.k)); break; }
	}
	void blade(StageCtx& X, size_t i, Relik R, const Akt& A) {
		const Figure& fg = X.s.pl[i]; const FightState& FS = X.g.players[i].fight; Hand& H = h[i]; Ctx c{X, X.fx, palOf(R)}; const bool sw = FS.swinging() && fg.bladeOn; H.hot = sw ? 1.f : std::max(0.f, H.hot - X.dt * 5); if (!fg.bladeOn) { H.tr[0].clear(); H.tr[1].clear(); return; }
		Blade B; B.x = fg.blade; B.a = fg.blade.at(A.la); B.b = fg.blade.at(A.lb); B.a2 = fg.blade2.at(A.la); B.b2 = fg.blade2.at(A.lb); B.v = len(tip[i]) > 0 ? (B.b - tip[i]) * (1 / std::max(X.dt, 1e-3f)) : V3{}; tip[i] = B.b; H.tr[0].add(B.a, B.b, X.st.clock); if (fg.arm == Arm::Twin) H.tr[1].add(B.a2, B.b2, X.st.clock); if (A.klinge) A.klinge(c, H, B, sw, X.dt);
	}
	void tick(StageCtx& X) override {
		const Arms& W = X.g.mod.waffen; const size_t n = std::min(X.g.players.size(), X.s.pl.size()); if (h.size() < n) { h.resize(n); tip.resize(n); }
		for (size_t i = 0; i < n; ++i) { const Relik R = W.relic(X.g, int(i)); const Akt* A = akt(R); if (!A || dist(X.g.players[i].m.p, X.eye) > 90) { h[i].tr[0].clear(); h[i].tr[1].clear(); tip[i] = {}; continue; } blade(X, i, R, *A); }
		if (!W.cues.empty() && W.cues.back().n < seen) seen = 0; if (first) { first = false; if (!W.cues.empty()) seen = W.cues.back().n; }
		for (const ArmCue& q : W.cues) { if (q.n <= seen) continue; seen = q.n; if (!q.sig || dist(q.p, X.eye) > 110) continue; const Relik R = Relik(q.sig - 1); const Akt* A = akt(R); if (!A) continue; Ctx c{X, X.fx, palOf(R)};
			if (q.note == ArmNote::Fire) { if (q.k < 1.5f && A->los) A->los(c, q); } else if (q.note == ArmNote::Final) { if (A->schluss) A->schluss(c, q); } else if ((q.note == ArmNote::Impact || q.note == ArmNote::Tick || q.note == ArmNote::Burst) && A->beruehrt) A->beruehrt(c, q); }
		for (auto& e : seenF) e.second.used = false; for (auto& e : seenS) e.second.used = false;
		for (const ArmField& f : W.fields) { if (!f.sig || dist(f.p, X.eye) > 110) continue; const Relik R = Relik(f.sig - 1); const Akt* A = akt(R); if (!A) continue; Ctx c{X, X.fx, palOf(R)}; Seen& S = seenF[f.id]; S.used = true; if (A->feld) A->feld(c, f, S, X.dt); }
		for (const ArmShot& q : W.shots) { if (!q.sig || q.done || dist(q.p, X.eye) > 110) continue; const Relik R = Relik(q.sig - 1); const Akt* A = akt(R); if (!A) continue; Ctx c{X, X.fx, palOf(R)}; Seen& S = seenS[q.id]; S.used = true; if (A->schuss) A->schuss(c, q, S, X.dt); }
		std::erase_if(seenF, [](const auto& e) { return !e.second.used; }); std::erase_if(seenS, [](const auto& e) { return !e.second.used; });
	}
};
} // namespace
std::unique_ptr<StageActor> relicActor() { return std::make_unique<RelicActor>(); }
} // namespace aether
