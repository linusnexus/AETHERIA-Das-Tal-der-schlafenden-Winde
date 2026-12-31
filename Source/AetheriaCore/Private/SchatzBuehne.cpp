// Buehne der Schaetze: Karten, die herausfallen, Erde, die fliegt, die Truhe, die sich hebt, Waechter, die aufwachen, das Licht, wenn der Deckel aufgeht.
#include "Aether/FxKit.h"
#include "Aether/Game.h"
#include "Aether/Schatz.h"
#include "Aether/Show.h"
#include <map>

namespace aether {
namespace {
constexpr V3 kUp{0, 0, 1};
Col mitA(Col c, float a) { c.a = a; return c; }
const Col kErdig = hex(0x4a3626), kStaub = hex(0x8a745a), kGold = hex(0xffc860), kHell = hex(0xfff0c8), kDunkel{.03f, .035f, .05f, .8f}, kGrab = hex(0x9fe8d8);
struct SchatzActor final : StageActor {
	std::map<int, float> wild; float acc[4] = {};
	void reset() override { wild.clear(); for (float& a : acc) a = 0; }
	void event(StageCtx& c, const GameEvent& e) override {
		if (e.kind != EvKind::Effect || e.a.rfind("schatz.", 0) != 0 || dist(e.p, c.eye) > 120) return; const std::string w = e.a.substr(7); FxKit& f = c.fx; const bool gross = e.k > .5f; const float s = gross ? 1.35f : 1.f; const V3 g0 = f.onGround(e.p + kUp * .5f); Burst b; b.c0 = kHell; b.c1 = mitA(kGold, 0); b.glow = 1.8f;
		if (w == "faellt") { b.look = Mote::Star; b.size = .035f; b.v0 = .6f; b.v1 = 2.2f; b.grav = 1.5f; b.life = 1; f.burst(e.p, kUp, gross ? 30 : 16, b); f.flare(e.p, .9f * s, .35f, kGold, 1.8f); f.play("zettel", e.p, 1); f.play(gross ? "ui.fund.gross" : "ui.fund", e.p, .55f); }
		else if (w == "nimm") { b.look = Mote::Soft; b.size = .03f; b.glow = .8f; b.v0 = .3f; b.v1 = 1.2f; b.life = .8f; f.burst(e.p, kUp, 14, b); f.play("zettel", e.p, 1, .9f); }
		else if (w == "hebt") { // erst Beben, dann bricht die Erde auf
			f.kick(.35f * s); f.play("bau", g0, .8f, .8f); f.play("hueter.mahlen", g0, .55f, 1.3f); f.cracks(g0, 1.7f * s, 4, mitA(kGold, .7f)); f.debris(g0 + kUp * .1f, kUp, 18, 3.6f, .10f * s, kErdig, FxKit::Rock); f.dust(g0, 1.3f * s, 18, kStaub); f.smoke(g0, 12, 1.1f * s, .8f, .8f, 1.6f, {.30f, .24f, .18f, .45f});
			for (int i = 1; i < 8; ++i) f.after(kTruheHebt * float(i) / 8, [g0, s, i](FxKit& k) { k.debris(g0 + V3{0, 0, .15f}, {0, 0, 1}, 5, 2.2f, .07f * s, kErdig, FxKit::Rock); k.dust(g0, .9f * s, 5, kStaub); if (i % 2) k.play("schaufel", g0, .5f, .7f); }); f.after(kTruheHebt, [g0, s](FxKit& k) { k.play("landung.hart", g0, .8f, .8f); k.kick(.2f); k.ring(g0 + V3{0, 0, .06f}, {0, 0, 1}, .4f, 2.6f * s, .4f, .6f, mitA(kGold, .8f), 1.4f); k.dust(g0, 1.2f * s, 14, kStaub); }); }
		else if (w == "erwacht") { // Hand voll Dunkel, die aus der Erde steigt
			f.smoke(g0, 14, .8f, 1.3f, .8f, 1.3f, kDunkel); f.ring(g0 + kUp * .05f, kUp, .1f, 1.6f, .3f, .6f, kGrab, 1.6f); f.column(g0, 2.6f, .5f, .5f, mitA(kGrab, .6f), 1.6f); f.debris(g0, kUp, 8, 3, .08f, kErdig, FxKit::Rock); if (e.b == "0") { f.play("hueter.ruf", g0, .5f, gross ? 1.05f : 1.4f); f.play("nyxar.sog", g0, .5f, 1.2f); f.kick(.25f); } }
		else if (w == "frei") { f.debris(e.p, kUp, 14, 3.2f, .05f, hex(0x4b4a4c), FxKit::Rock); f.flare(e.p, 1.4f * s, .3f, kGrab, 2); f.ring(e.p, kUp, .3f, 2.2f * s, .3f, .6f, kGrab, 1.6f); f.play("kette", e.p, .9f, .8f); f.play("paket.los", e.p, .7f); }
		else if (w == "auf") {
			f.play("tuer.auf", e.p, .9f, .8f); f.play("beute.gold", e.p, .9f); f.after(.25f, [p = e.p, s, gross](FxKit& k) { Burst q; q.look = Mote::Star; q.c0 = kHell; q.c1 = mitA(kGold, 0); q.size = .05f; q.glow = 2; q.v0 = 1.5f; q.v1 = 5; q.cone = .55f; q.grav = 4.5f; q.life = 1.5f; k.burst(p, {0, 0, 1}, gross ? 90 : 46, q); k.rays(p + V3{0, 0, .3f}, 1.5f * s, 1.4f, kGold, 1.3f); k.flare(p + V3{0, 0, .2f}, 1.6f * s, .4f, kHell, 2.4f); k.blink(p + V3{0, 0, .8f}, kGold, 9 * s, 2.4f, 1.2f); if (gross) { k.column(p - V3{0, 0, .6f}, 12, 1.1f, 1.6f, mitA(kGold, .7f), 2); for (int i = 0; i < 3; ++i) k.ring(p, {0, 0, 1}, .4f, 2.5f + 1.2f * float(i), .35f, .8f + .2f * float(i), kGold, 1.6f); k.kick(.3f); } k.play(gross ? "ui.fund.gross" : "fertig", p, .8f); }); }
		else if (w == "geht") { f.dust(g0, 1.1f * s, 12, kStaub); f.debris(g0, kUp, 6, 1.4f, .06f, kErdig, FxKit::Rock); f.play("schaufel", g0, .4f, .8f); }
	}
	void tick(StageCtx& c) override {
		const Game& g = c.g; FxKit& f = c.fx; const float t = float(std::fmod(g.time, 512.0));
		for (const Rolle& r : g.mod.schatz.rollen) { if (r.k.stand == Truhe::Offen || dist(r.at, c.eye) > 60) continue; const V3 p = r.at + kUp * .22f; const float an = smooth(.2f, .9f, r.t); f.lamp(p + kUp * .2f, kGold, 3.2f, .55f * an, 2); f.hold(Form::Card, int(Paint::Glow), 0, p, .55f + .05f * std::sin(t * 2.2f), .5f, mitA(kGold, .30f * an), 1.2f); if (f.every(acc[0], 3, c.dt)) { Burst b; b.look = Mote::Pollen; b.c0 = kHell; b.c1 = mitA(kGold, 0); b.size = .02f; b.glow = 1.4f; b.v0 = .1f; b.v1 = .5f; b.grav = -.4f; b.life = 1.6f; b.radius = .3f; f.burst(p, kUp, 1, b); } }
		for (const Schatzkarte& k : g.mod.schatz.alle) { if (dist(k.p, c.eye) > 90) continue; const float s = k.gross ? 1.32f : 1.f; float& w = wild[k.id];
			if (k.stand == Truhe::Tief && k.eifer > 0) { const auto ueber = [&](float ph) { return std::floor(w - ph) < std::floor(k.wild - ph) && k.wild > w; }; const V3 g0 = f.onGround(k.p + kUp * .5f); if (ueber(.12f)) { f.play("schaufel", g0, .9f, .92f + .12f * float(k.saat % 7) / 7); f.dust(g0, .35f, 4, kStaub); } // Spatenstich und Wurf im Takt der Haende
				if (ueber(.64f)) for (const Player& P : g.players) if (P.used && P.holdUse && distXY(P.m.p, k.p) < 3) { const V3 o = P.m.p + rot(qYaw(P.m.yaw), V3{.46f, .80f, .66f}), d = rot(qYaw(P.m.yaw), norm(V3{-.1f, .8f, .5f})); f.debris(o, d, 9, 2.9f, .055f, kErdig, FxKit::Rock); Burst b; b.look = Mote::Dust; b.c0 = mitA(kErdig, .8f); b.c1 = mitA(kStaub, 0); b.glow = 0; b.size = .06f; b.v0 = 1; b.v1 = 3; b.cone = .5f; b.grav = 6; b.life = .7f; f.burst(o, d, 12, b); } }
			w = k.wild;
			if (k.stand == Truhe::Wacht) { f.hold(Form::Card, int(Paint::Glow), 0, k.p + kUp * (.45f * s), 1.5f * s, .5f, mitA(kGrab, .16f + .05f * std::sin(t * 3)), 1); f.lamp(k.p + kUp * 1.1f, kGrab, 5, .6f, 2); if (f.every(acc[1], 5, c.dt)) f.smoke(f.onGround(k.p + kUp), 1, .8f * s, .35f, .6f, 1.5f, {.04f, .06f, .07f, .45f}); }
			if (k.stand == Truhe::Frei && k.t > kTruheHebt && f.every(acc[2], 4, c.dt)) { Burst b; b.look = Mote::Star; b.c0 = kHell; b.c1 = mitA(kGold, 0); b.size = .03f; b.glow = 1.6f; b.v0 = .1f; b.v1 = .5f; b.life = 1; b.radius = .5f * s; f.burst(k.p + kUp * (.5f * s), kUp, 1, b); }
			if (k.stand == Truhe::Offen) { const float an = smooth(.15f, .7f, k.t) * (1 - smooth(kTruheBleibt - 3.5f, kTruheBleibt - 2, k.t)); const V3 p = k.p + kUp * (.62f * s); f.lamp(p + kUp * .5f, kGold, 6.5f * s, 1.5f * an * (.95f + .05f * std::sin(t * 6)), 3); f.hold(Form::Card, int(Paint::Glow), 0, p, 1.25f * s, .5f, mitA(kGold, .38f * an), 1.3f); if (f.every(acc[3], 9 * an, c.dt)) { Burst b; b.look = Mote::Pollen; b.c0 = kHell; b.c1 = mitA(kGold, 0); b.size = .025f; b.glow = 1.8f; b.v0 = .3f; b.v1 = .9f; b.cone = .5f; b.grav = -.2f; b.life = 1.8f; b.radius = .3f * s; f.burst(p, kUp, 1, b); } } }
	}
};
}
std::unique_ptr<StageActor> schatzActor() { return std::make_unique<SchatzActor>(); }
} // namespace aether
