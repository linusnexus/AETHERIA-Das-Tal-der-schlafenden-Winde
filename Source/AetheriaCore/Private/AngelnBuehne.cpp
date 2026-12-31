// Buehne fuers Angeln und Kochen: Ringe und Spritzer auf dem Wasser, das Schwirren der Schnur, der Fang, Dampf und Glut am Topf.
#include "Aether/AngelnDaten.h"
#include "Aether/FxKit.h"
#include "Aether/Game.h"
#include "Aether/Outland.h"
#include "Aether/Show.h"

namespace aether {
namespace {
constexpr V3 kUp{0, 0, 1}; Col mitA(Col c, float a) { c.a = a; return c; }
struct AngelActor final : StageActor {
	float ringT[16] = {}, spritz[16] = {}, surr[16] = {}, dampf = 0, glut = 0; float spring = 0, such = 0; std::vector<V3> orte; Rng rng{771}; void reset() override { for (int i = 0; i < 16; ++i) ringT[i] = spritz[i] = surr[i] = 0; dampf = glut = spring = such = 0; orte.clear(); }
	static bool heiss(V3 p) { const float z = lavaAt(p.x, p.y); return std::fabs(z - p.z) < 1; } // in der Glut spritzen Funken statt Tropfen
	static Col gischt(const Game& g) { const float k = mix(.30f, 1.f, g.sun()); return {.80f * k, .90f * k, .94f * k, .9f}; }
	static void ring(FxKit& f, const Game& g, V3 p, float r, float life, float a) { if (heiss(p)) { f.ring(p + kUp * .04f, kUp, r * .15f, r, .06f + .04f * r, life, mitA(hex(0xffb050), a), 1.6f, Paint::RingSoft); return; } f.ring(p + kUp * .025f, kUp, r * .15f, r, .06f + .04f * r, life, mitA(gischt(g), a), .35f, Paint::RingSoft); }
	static void tropfen(FxKit& f, const Game& g, V3 p, V3 d, int n, float v, float size) { if (heiss(p)) { Burst b; b.look = Mote::Ember; b.c0 = hex(0xffd080); b.c1 = mitA(hex(0xff5a10), 0); b.glow = 2.4f; b.size = size * 1.5f; b.v0 = v * .3f; b.v1 = v * 1.1f; b.cone = .9f; b.grav = 6; b.drag = .5f; b.life = 1.1f; f.burst(p + kUp * .05f, d, n, b); return; } Burst b; b.look = Mote::Drop; b.c0 = gischt(g); b.c1 = mitA(gischt(g), 0); b.glow = .25f; b.size = size; b.v0 = v * .3f; b.v1 = v; b.cone = .9f; b.grav = 9; b.drag = .4f; b.life = .7f; f.burst(p, d, n, b); }
	void event(StageCtx& c, const GameEvent& e) override {
		if (e.kind != EvKind::Effect || dist(e.p, c.eye) > 70) return; FxKit& f = c.fx; const Game& g = c.g; const float gross = e.k >= 0 && e.k < float(fische().size()) ? clampf(fische()[size_t(e.k)].cm1 * .01f, .3f, 2.2f) : .4f;
		if (e.a == "kraut.zupf") { Burst b; b.look = Mote::Leaf; b.c0 = hex(0x9cc070); b.c1 = mitA(hex(0x6f8f4c), 0); b.size = .035f; b.v0 = .4f; b.v1 = 1.5f; b.cone = .9f; b.grav = 1.6f; b.drag = 1.6f; b.life = 1.2f; b.curl = .6f; f.burst(e.p, kUp, 12, b); f.play("tuch", e.p, .35f, 1.7f); return; } if (e.a == "angel.verkauf") { f.play("beute", e.p, .8f, 1.2f); Burst b; b.look = Mote::Star; b.c0 = hex(0xffd878); b.c1 = mitA(hex(0xffb040), 0); b.glow = 1.6f; b.size = .04f; b.v0 = .4f; b.v1 = 1.6f; b.cone = .8f; b.life = .9f; f.burst(e.p, kUp, 14, b); return; } if (e.a == "koch.rezept") { f.after(.7f, [p = e.p](FxKit& k) { k.play("ui.fund.gross", p, .5f, 1.2f); k.rays(p, .9f, 1, hex(0xffe0a0), 1); }); return; }
		if (e.a.rfind("koch.", 0) == 0) { if (e.a == "koch.start") { f.play("zisch", e.p, .5f, 1.1f); Burst b; b.look = Mote::Ember; b.c0 = hex(0xffd080); b.c1 = mitA(hex(0xff7020), 0); b.glow = 2; b.size = .03f; b.v0 = .5f; b.v1 = 2; b.cone = .7f; b.life = 1.1f; b.curl = .5f; f.burst(e.p + kUp * .15f, kUp, 18, b); } else { f.play("besteck", e.p, .9f); f.play("fertig", e.p, .55f, 1.1f); f.smoke(e.p + kUp * .5f, 8, .2f, .9f, .4f, 1.6f, {.9f, .88f, .82f, .35f}); f.rays(e.p + kUp * .6f, .8f, .7f, hex(0xffd890), 1); } return; }
		if (e.a.rfind("angel.", 0) != 0) return; const std::string w = e.a.substr(6);
		if (w == "wurf") { f.play("tuch", e.p, .5f, 1.35f); f.after(.42f, [p = e.p](FxKit& k) { k.play("krug.wurf", p, .6f, 1.5f); }); }
		else if (w == "platsch") { ring(f, g, e.p, .8f, 1.2f, .7f); f.after(.18f, [&g, p = e.p](FxKit& k) { ring(k, g, p, 1.2f, 1.5f, .45f); }); tropfen(f, g, e.p, kUp, 9, 1.7f, .022f); f.play("platsch", e.p, .35f, 1.9f); }
		else if (w == "zupf") { ring(f, g, e.p, .5f, .9f, .6f); f.play("auftauchen", e.p, .25f, 1.9f); }
		else if (w == "biss") { for (int i = 0; i < 3; ++i) f.after(.09f * float(i), [&g, p = e.p, i](FxKit& k) { ring(k, g, p, .7f + .4f * float(i), .9f, .85f); }); tropfen(f, g, e.p, kUp, 14, 2.4f, .026f); f.play("platsch", e.p, .75f, 1.35f); f.play("ui.fund", e.p, .5f, 1.3f); }
		else if (w == "haken") { tropfen(f, g, e.p, kUp, 16, 3, .03f); ring(f, g, e.p, 1.4f, .8f, .8f); f.play("seilzug", e.p, .6f, 1.5f); f.kick(.10f); }
		else if (w == "flucht" || w == "sprung") { const float s = w == "sprung" ? 1.6f : 1.f; tropfen(f, g, e.p, kUp, int(16 * s * (.6f + gross)), (2.6f + gross) * s, .03f + .012f * gross); ring(f, g, e.p, (1 + gross) * s, .9f, .9f); f.smoke(e.p, 4, .3f * gross, .7f, .5f, .6f, mitA(gischt(g), .35f)); f.play("platsch", e.p, .5f + .3f * gross, 1.4f - .3f * gross); f.kick(.06f + .06f * gross); }
		else if (w == "riss") { f.play("hieb.stich", e.p, .7f, 1.7f); tropfen(f, g, e.p, kUp, 22, 3.6f, .03f); ring(f, g, e.p, 2, 1.1f, .8f); f.kick(.18f); }
		else if (w == "weg") { ring(f, g, e.p, 1.1f, 1, .7f); f.play("platsch", e.p, .4f, 1.2f); }
		else if (w == "fang") { const FischArt& a = fische()[size_t(std::clamp(int(e.k), 0, int(fische().size()) - 1))]; const V3 p = e.p; tropfen(f, g, p, kUp, 20, 2.6f, .025f); f.play("platsch", p, .5f, 1.1f); f.after(.85f, [p, a, neu = !e.b.empty()](FxKit& k) { const Col q = a.selten == 2 ? hex(0xffc850) : a.selten ? hex(0x9fd8ff) : hex(0xfff0d0); k.flare(p + kUp * .15f, a.selten ? 1.3f : .7f, .3f, q, 1.6f); if (neu || a.selten) k.rays(p + kUp * .15f, a.selten == 2 ? 1.7f : 1.1f, 1.1f, q, 1); k.play(a.selten == 2 ? "ui.fund.gross" : "beute", p, .8f, a.selten ? .95f : 1.15f); }); }
	}
	void tick(StageCtx& c) override {
		FxKit& f = c.fx; const Game& g = c.g; const Angeln& A = g.mod.angeln; if (f.every(such, .5f, c.dt)) { orte.clear(); const V3 p = g.players[size_t(std::clamp(c.local, 0, int(g.players.size()) - 1))].m.p; for (int i = -2; i <= 2; ++i) for (int j = -2; j <= 2; ++j) { V3 o; const V3 q{(std::floor(p.x / 22) + float(i) + .5f) * 22, (std::floor(p.y / 22) + float(j) + .5f) * 22, p.z - 1}; if (springstelle(g, q, o, 11)) orte.push_back(o); } }
		if (!orte.empty() && f.every(spring, 1.1f, c.dt)) { const V3 o = orte[size_t(rng.next() % orte.size())]; const float q = rng.range(0, kTau), r = .9f * std::sqrt(rng.f()); const V3 p = o + yawDir(q) * r; ring(f, g, p, .55f, 1.3f, .7f); tropfen(f, g, p, norm(kUp + yawDir(q) * .4f), 7, 2.2f, .02f); f.play("platsch", p, .22f, 2.1f); } for (int i = 0; i < int(A.leinen.size()) && i < 16; ++i) { const Leine* L = A.leine(i); if (!L || dist(L->haken, c.eye) > 60) continue;
			if (L->z == Angelzug::Warten && f.every(ringT[i], .45f, c.dt)) ring(f, g, L->haken, .35f, 1.6f, .28f);
			if (L->z == Angelzug::Drill) { const float gross = clampf(L->cm * .01f, .2f, 2.f); if (f.every(ringT[i], L->flieht() ? 7.f : 2.2f, c.dt)) ring(f, g, L->haken, (L->flieht() ? .8f : .5f) * (.6f + gross * .6f), .9f, .5f); if (L->flieht() && f.every(spritz[i], 16, c.dt)) tropfen(f, g, L->haken, norm(kUp + yawDir(L->yaw + L->seite) * .5f), 3, 2.2f + gross, .022f + .01f * gross); if (f.every(surr[i], L->flieht() ? 9.f : L->zieht() ? 5.f : 0.f, c.dt)) f.play(L->flieht() ? "seilzug" : "kurbel", L->stand + kUp, L->flieht() ? .28f : .22f, L->flieht() ? 1.8f : 1.7f + .5f * L->spann); if (L->spann > .85f) { const float k = sat((L->spann - .85f) / .15f); f.hold(Form::Card, int(Paint::Glow), 0, L->haken + kUp * .05f, .5f, .5f, mitA(hex(0xffe0a0), .35f * k), 1.1f); } } }
		for (const Kochtopf& k : A.toepfe) { if (dist(k.p, c.eye) > 60) continue; const float t = float(std::fmod(g.time, 600.0)); f.lamp(k.p + kUp * .4f, hex(0xffa050), 5, .8f + .12f * std::sin(t * 13) * std::sin(t * 7.1f), 3); f.hold(Form::Card, int(Paint::Glow), 0, k.p + kUp * .15f, .9f, .5f, mitA(hex(0xff9040), .45f), 1.2f); if (f.every(glut, 26, c.dt)) { Burst b; b.look = Mote::Flame; b.c0 = hex(0xffc860); b.c1 = mitA(hex(0xff5a18), 0); b.glow = 1.8f; b.size = .13f; b.v0 = .4f; b.v1 = 1; b.cone = .3f; b.life = .5f; b.radius = .16f; b.grav = -1; f.burst(k.p + kUp * .06f, kUp, 1, b); } if (f.every(dampf, 5, c.dt)) f.smoke(k.p + kUp * .65f, 1, .12f, .7f, .35f, 1.5f, {.85f, .84f, .80f, .28f}); }
	}
};
}
std::unique_ptr<StageActor> angelActor() { return std::make_unique<AngelActor>(); }
} // namespace aether
