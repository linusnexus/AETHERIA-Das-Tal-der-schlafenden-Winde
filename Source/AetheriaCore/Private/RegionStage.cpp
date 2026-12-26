// Himmel, Wetter, Sturmwand und Rastlichter der Gebiete auf der Buehne. Regeln dazu: Region.cpp, RegionGate.cpp, RegionRest.cpp. Zeichnungen: Web/bild/fx/gebiete.glsl
#include "Aether/FxKit.h"
#include "Aether/Outer.h"
#include "Aether/Region.h"
#include "Aether/Show.h"

namespace aether {
namespace {
enum Bild { kSturm, kKranz, kRissBlende };
constexpr V3 kUp{0, 0, 1};
Col withA(Col c, float a) { c.a = a; return c; }
const Col kDunkel = hex(0x2b3442), kHell = hex(0x9fb0c2), kWarm = hex(0xffb45e), kFunke = hex(0xffd9a0), kGewitter = hex(0xcfe4ff);

struct RegionActor final : StageActor {
	static constexpr int kRays = 168; static constexpr float kFar = 950.f; float ray[kRays], fuss[kRays]; V3 at{1e9f, 0, 0}; uint32_t mask = 0; int turn = 0; float acc[10] = {}, blitz = 2; int satz = fxPack("gebiete");
	void reset() override { at = {1e9f, 0, 0}; mask = 0; }

	// Die Wand ist der Rand des Felds stormAt, vom Auge aus gesehen: je Richtung die erste Stelle, an der es dichter als .3 wird
	void strahl(int i, V3 e) { const float a = kTau * float(i) / kRays; const V2 d{std::cos(a), std::sin(a)}; float r = 0, s = 7; for (; r < kFar; r += s, s = std::max(7.f, r * .045f)) if (stormAt(mask, e.x + d.x * r, e.y + d.y * r) > .30f) break; if (r >= kFar) { ray[i] = -1; return; } float lo = std::max(0.f, r - s), hi = r; for (int k = 0; k < 5; ++k) { const float m = (lo + hi) * .5f; (stormAt(mask, e.x + d.x * m, e.y + d.y * m) > .30f ? hi : lo) = m; } ray[i] = hi; const V2 q{e.x + d.x * hi, e.y + d.y * hi}; fuss[i] = outerAt(q.x, q.y) ? landGround(q.x, q.y) : c0->g.world.terrain.height(q.x, q.y); }
	const StageCtx* c0 = nullptr;
	void sturm(StageCtx& c) {
		const uint32_t now = shutLands(c.g.f); const V3 e = c.eye; if (!now || realmAt(e) != Realm::Valley || e.z > 260) return; c0 = &c; if (now != mask || distXY(at, e) > 26) { mask = now; at = e; for (int i = 0; i < kRays; ++i) strahl(i, e); } else for (int k = 0; k < 10; ++k) { turn = (turn + 1) % kRays; strahl(turn, e); } at = distXY(at, e) > 5 ? e : at;
		std::vector<StripV> v; for (int lage = 1; lage >= 0; --lage) { // hintere Lage hoeher und dunkler: die Wand hat Tiefe
			auto flush = [&] { if (v.size() > 2) { StripDraw d; d.first = uint32_t(c.st.stripV.size()); d.count = uint32_t(v.size()); d.kind = uint32_t(kSturm) << 8 | uint32_t(satz) << 16 | uint32_t(lage * 90) << 24; d.glow = 1; d.arg[0] = -float(lage); /* ueber 0 hiesse: Breite, zum Auge gedreht */ d.arg[1] = blitz < 0 ? sat(-blitz * 6) : 0; c.st.stripV.insert(c.st.stripV.end(), v.begin(), v.end()); c.st.strips.push_back(d); } v.clear(); };
			float war = -1, u = 0; V3 q0; for (int i = 0; i <= kRays; ++i) { const int k = i % kRays; const float r = ray[k]; if (r < 0 || (war > 0 && std::fabs(r - war) > 24.f + .22f * std::min(r, war))) flush(); war = r; if (r < 0) continue; const float a = kTau * float(k) / kRays, R = r + (lage ? 26.f : 3.f); V3 q{e.x + std::cos(a) * R, e.y + std::sin(a) * R, fuss[k] - 5.f}; if (!v.empty()) u += distXY(q, q0); q0 = q; const float H = lage ? 118.f : 84.f; v.push_back({q, u, q + kUp * H, rgba(withA(lage ? kDunkel * .7f : kDunkel, 1.f))}); } flush(); }
		blitz -= c.dt; if (blitz < -.35f) blitz = c.fx.rng.range(2.5f, 7.5f); if (blitz < 0 && blitz + c.dt >= 0) { const int i = int(c.fx.rng.f() * kRays) % kRays; if (ray[i] > 0 && ray[i] < 420) { const float a = kTau * float(i) / kRays; const V3 b{e.x + std::cos(a) * (ray[i] + 8), e.y + std::sin(a) * (ray[i] + 8), fuss[i]}; c.fx.bolt(b + kUp * 70.f + V3{c.fx.rng.range(-14, 14), c.fx.rng.range(-14, 14), 0}, b + kUp * c.fx.rng.range(6, 24), .55f, .34f, kGewitter, 4, .22f); c.fx.blink(b + kUp * 30.f, kGewitter, 90, 5, .3f); c.fx.play("hueter.grollt", b, std::max(.15f, 1 - ray[i] / 420), c.fx.rng.range(.5f, .7f)); } }
		for (const GateDef& g : gates()) if (mask >> g.region & 1 && dist(g.p, e) < 130) { // am Tor reisst der Wind Laub, Staub und Tropfen aus der Wand
			const V3 f = yawDir(g.yaw), s{-f.y, f.x, 0}; for (int k = 0; k < 3 && c.fx.every(acc[0], 46, c.dt); ++k) { Burst b; b.look = c.fx.rng.f() < .4f ? Mote::Leaf : c.fx.rng.f() < .5f ? Mote::Dust : Mote::Spray; b.c0 = b.look == Mote::Leaf ? hex(0x7d6a3a) : kHell; b.c1 = withA(b.c0, 0); b.glow = b.look == Mote::Spray ? .5f : 0; b.size = b.look == Mote::Dust ? .5f : .09f; b.grow = b.look == Mote::Dust ? 2.4f : 1; b.life = 1.5f; b.v0 = 6; b.v1 = 13; b.cone = .5f; c.fx.burst(g.p + f * 9.f + s * c.fx.rng.range(-11, 11) + kUp * c.fx.rng.range(.3f, 7.f), -f + s * .35f + kUp * .1f, 1, b); }
			if (c.fx.every(acc[1], 2.2f, c.dt)) c.fx.push(g.p + f * 6.f, 16, .7f); }
		const size_t me = size_t(std::max(0, c.local)); if (me >= c.g.players.size()) return; const Mover& m = c.g.players[me].m; if (realmAt(m.p) != Realm::Valley) return; V2 in{1, 0}; const float p = smooth(kStormEdge, kStormHold, stormAt(mask, m.p.x, m.p.y, &in)); if (p > .02f) { const V3 d{-in.x, -in.y, 0}; for (int k = 0; k < 4 && c.fx.every(acc[2], 90 * p, c.dt); ++k) { Burst b; b.look = Mote::Streak; b.c0 = withA(kHell, .7f); b.c1 = withA(kHell, 0); b.glow = .5f; b.size = .03f; b.life = .45f; b.v0 = 16; b.v1 = 26; b.cone = .08f; b.stretch = .09f; c.fx.burst(m.p - d * 7.f + V3{c.fx.rng.range(-5, 5), c.fx.rng.range(-5, 5), c.fx.rng.range(.1f, 3.f)}, d, 1, b); } c.fx.kick(.05f * p); }
	}
	void licht(StageCtx& c) { // Rastlichter: brennend mit Flamme, Faltern und einem Kranz im Stein, kalt nur ein Glimmen, wenn jemand nahe ist
		for (size_t i = 0; i < rests().size(); ++i) { const RestDef& r = rests()[i]; const float d = dist(r.p, c.eye); if (d > 190) continue; const V3 p = restFlame(int(i)); const float t = float(std::fmod(c.g.time, 512.0)) + float(i) * 3.1f, fl = .88f + .08f * std::sin(t * 9.1f) + .04f * std::sin(t * 23.7f); if (!restLit(c.g.f, int(i))) { if (d < 24) c.fx.hold(Form::Card, int(Paint::Glow), 0, p, .22f + .03f * std::sin(t * 2), .5f, withA(kGewitter, .5f), .8f); continue; }
			c.fx.hold(Form::Card, int(Paint::Flame), 0, p + kUp * .06f, .30f * fl, .4f, kWarm, 2.6f); c.fx.hold(Form::Card, int(Paint::Glow), 0, p, 1.5f * fl, .5f, withA(kWarm, .55f), 1.1f); c.fx.lamp(p, kWarm, 13, 2.2f * fl, 3); if (d > 60) continue; { Shape& k = c.fx.hold(Form::Decal, kKranz, satz, r.p + kUp * .04f, 2.2f, .5f, kWarm, 1.2f); k.arg[0] = r.yaw; }
			if (c.fx.every(acc[3], 5, c.dt)) { Burst b; b.look = Mote::Ember; b.c0 = kFunke; b.c1 = withA(kWarm, 0); b.glow = 2.5f; b.size = .018f; b.life = 1.8f; b.v0 = .2f; b.v1 = .7f; b.cone = .5f; b.curl = .5f; c.fx.burst(p + kUp * .2f, kUp, 1, b); } if (c.g.night() > .3f && c.fx.every(acc[4], 1.4f, c.dt)) { Burst b; b.look = Mote::Moth; b.c0 = hex(0xf2e6c8); b.c1 = withA(b.c0, 0); b.glow = .3f; b.size = .05f; b.life = 3.2f; b.v0 = .3f; b.v1 = .8f; b.curl = 1.2f; c.fx.burst(p + V3{c.fx.rng.range(-.8f, .8f), c.fx.rng.range(-.8f, .8f), .2f}, kUp, 1, b); } }
	}
	void wetter(StageCtx& c) { // was in der Luft ist: Schnee, Asche, Sand, Samen. Regen zeichnet der Zeichner selbst
		const V3 e = c.eye; if (sqr(e.x) + sqr(e.y) < sqr(230.f) || realmAt(e) != Realm::Valley) return; const Weather2 w = weatherAt(c.g, e); const float frei = 1 - c.g.world.shelter(e); if (frei < .2f) return; const float a = float(c.g.time) * .05f; const V3 wind{std::cos(a), std::sin(a), 0};
		auto fall = [&](int n, float k, float rate, float R, float H, const Burst& b, V3 dir) { if (k < .02f) return; for (int i = 0; i < 9 && c.fx.every(acc[n], rate * k * frei, c.dt); ++i) { const float q = kTau * c.fx.rng.f(), r = R * std::sqrt(c.fx.rng.f()); c.fx.burst(e + V3{std::cos(q) * r, std::sin(q) * r, c.fx.rng.range(-2.f, H)}, dir, 1, b); } };
		{ Burst b; b.look = Mote::Snow; b.c0 = hex(0xf2f7ff); b.c1 = b.c0; b.glow = .15f; b.size = .035f; b.grow = 1; b.life = 4; b.v0 = 1.1f; b.v1 = 2.2f + 5 * w.gust; b.cone = .25f; b.curl = .5f; b.wind = 1 + w.gust; fall(5, w.snow, 190, 17, 9, b, norm(wind * (.4f + 1.4f * w.gust) - kUp)); }
		{ Burst b; b.look = Mote::Ash; b.c0 = hex(0x8d857f); b.c1 = withA(hex(0x5a524e), .2f); b.glow = 0; b.size = .04f; b.grow = 1; b.life = 5; b.v0 = .4f; b.v1 = 1.1f; b.cone = .5f; b.curl = .8f; b.wind = 1; fall(6, w.ash, 90, 16, 8, b, norm(wind * .5f - kUp)); b.look = Mote::Ember; b.c0 = hex(0xff8a3c); b.c1 = withA(hex(0xb02a08), 0); b.glow = 3; b.size = .02f; fall(7, w.ash, 12, 16, 5, b, norm(wind + kUp * .6f)); }
		{ /* nur Koerner: die Schleier zeichnet der Zeichner selbst, grosse Ballen stehen als Klumpen in der Luft */ Burst b; b.look = Mote::Sand; b.c0 = withA(hex(0xd9b27a), .8f); b.c1 = withA(hex(0xd9b27a), 0); b.glow = 0; b.size = .04f; b.grow = 1; b.life = 1.4f; b.v0 = 8; b.v1 = 17; b.cone = .12f; b.flags = kLit; fall(8, w.sand, 60, 18, 3, b, norm(wind + kUp * .05f)); }
		{ Burst b; b.look = Mote::Pollen; b.c0 = hex(0xfff0c0); b.c1 = withA(hex(0xfff0c0), 0); b.glow = .8f; b.size = .022f; b.life = 6; b.v0 = .1f; b.v1 = .5f; b.curl = 1.1f; b.wind = .6f; fall(9, w.spores, 26, 13, 4, b, wind); }
	}
	void tick(StageCtx& c) override { c.st.air = skyTone(c.g, c.eye); c.fx.pack = satz; sturm(c); licht(c); wetter(c); }
	void event(StageCtx& c, const GameEvent& e) override {
		if (e.kind != EvKind::Effect) return; if (e.a == "tor.auf") { // der Sturm reisst auf: Blitz, Riss in der Wand, die Wolken fliehen nach beiden Seiten
			const V3 f = yawDir(e.k), s{-f.y, f.x, 0}, m = e.p + f * 8.f; c.fx.pack = satz; c.fx.flash(kGewitter, .55f); c.fx.kick(.8f, f, -4); c.fx.bolt(m + kUp * 64.f, m, 1.3f, .55f, kGewitter, 7, .24f); { Shape& r = c.fx.own(Form::Plane, kRissBlende, m + kUp * 15.f, 9, 34, 2.6f, kGewitter, kHell, 3.2f); r.d = -f; r.u = s; } c.fx.ring(m + kUp * .3f, kUp, 2, 46, 2.4f, 1.4f, kHell, 1.2f, Paint::Shockwave); c.fx.warp(m + kUp * 8.f, 4, 38, 1.2f, 1.4f); c.fx.push(m, 60, 2); c.fx.play("hueter.einschlag", m, 1.4f, .6f); c.fx.play("hueter.grollt", m, 1.4f, .5f);
			for (int seite = -1; seite <= 1; seite += 2) for (int k = 0; k < 5; ++k) { const V3 q = m + kUp * (3.f + 7.f * float(k)), d = s * float(seite); c.fx.after(.05f * float(k), [q, d](FxKit& x) { Burst b; b.look = Mote::Smoke; b.c0 = withA(hex(0x6d7a8a), .8f); b.c1 = withA(hex(0x9fb0c2), 0); b.glow = 0; b.size = 5; b.grow = 2.6f; b.life = 3.4f; b.v0 = 8; b.v1 = 26; b.cone = .5f; b.drag = .8f; x.burst(q, d, 12, b, true); }); }
			c.fx.after(.5f, [m](FxKit& x) { x.rays(m + kUp * 14.f, 30, 2.4f, hex(0xffe9b8), 1.8f); }); }
		else if (e.a == "rast.an") { const V3 p = e.p + kUp * 1.36f; c.fx.pull(p, 3.2f, 34, .55f, funken()); const V3 o = e.p; const int k = satz; c.fx.after(.5f, [p, o, k](FxKit& x) { x.flare(p, 3.4f, .7f, kWarm, 4); x.ring(o + kUp * .1f, kUp, .4f, 6.5f, .5f, .9f, kWarm, 2); x.column(o, 11, .5f, 1.1f, kWarm, 1.8f); x.burst(p, kUp, 46, funken(), true); x.rays(p, 5, 1.2f, kFunke); x.push(o, 9, 1.2f); x.play("kraft.glut", p, 1, 1); (void)k; }); }
		else if (e.a == "rast") { c.fx.ring(e.p + kUp * .1f, kUp, .3f, 9, .4f, 1.6f, kWarm, 1.2f, Paint::RingSoft); c.fx.burst(e.p + kUp * 1.3f, kUp, 20, funken()); }
		else if (e.a == "rast.reise") for (const V3 q : {e.p, e.d}) { c.fx.column(q, 14, .9f, 1.2f, kFunke, 2.4f); c.fx.flare(q + kUp, 3, .6f, kFunke, 3); c.fx.ring(q + kUp * .1f, kUp, .3f, 5, .4f, .8f, kFunke, 2); c.fx.burst(q + kUp * .4f, kUp, 40, funken(), true); c.fx.push(q, 8, 1); }
		else if (e.a == "sturm.ablage") { c.fx.dust(e.p, 3, 16); c.fx.push(e.p, 9, 1.4f); }
	}
	static Burst funken() { Burst b; b.look = Mote::Ember; b.c0 = kFunke; b.c1 = withA(kWarm, 0); b.glow = 3.4f; b.size = .03f; b.life = 1.2f; b.v0 = 1; b.v1 = 4.5f; b.cone = 1.1f; b.drag = 1.4f; b.curl = .6f; return b; }
};
} // namespace
std::unique_ptr<StageActor> regionActor() { return std::make_unique<RegionActor>(); }
} // namespace aether
