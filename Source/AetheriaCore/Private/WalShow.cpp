// Der Himmelswal auf der Buehne: Lage der Knochen, Augen, Atem, Gesang, Blas, Laterne und Wolkenfetzen. Alles aus der Spielzeit, damit im Koop alle dasselbe hoeren und sehen.
#include "Aether/FxKit.h"
#include "Aether/Game.h"
#include "Aether/Show.h"
#include "WalBau.h"
#include "WalGeo.h"

namespace aether {
namespace {
constexpr double kLiedTakt = 41; constexpr float kLiedLang = 9.f, kWalWeit = 1300.f; // Sekunden von Strophe zu Strophe, Dauer einer Strophe, Sichtweite
Col mitA(Col c, float a) { c.a = a; return c; }
struct WalActor final : StageActor {
	float zwinker[2] = {4, 7}, zu[2] = {}, offen = 1, laut = 0, acc[6] = {}; V3 blick[2]; int blas = 0; long long strophe = -1; bool frisch = true;
	void reset() override { frisch = true; strophe = -1; blas = 0; laut = 0; }
	static V3 maul(const Fahrt& F) { return F.aussen({26, 0, -7}); }

	void auge(StageCtx& c, const Fahrt& F, float dt) { // er sieht an, wer ihm nahe kommt, sonst voraus
		for (int s = 0; s < 2; ++s) { const V3 A = walAuge(s), n{.2f, s ? 1.f : -1.f, 0}; V3 ziel; float nah = 55; for (const Player& P : c.g.players) if (P.used) { const V3 d = F.innen(P.m.p + V3{0, 0, 1.3f}) - A; if (const float l = len(d); l < nah && dot(d, n) > .15f * l) { nah = l; ziel = norm(d); } } if (len2(ziel) < .1f) ziel = norm(V3{.35f, n.y, -.06f + .05f * std::sin(float(std::fmod(c.g.time, 600.)) * .21f)}); blick[s] = frisch ? ziel : damp(blick[s], ziel, 1.6f, dt);
			zwinker[s] -= dt; if (zwinker[s] < 0) { const float u = -zwinker[s] / 1.5f; zu[s] = std::sin(kPi * std::min(1.f, u)); if (u >= 1) { zwinker[s] = 6 + 9 * hash2(int(std::fmod(c.g.time, 9999.)), s, 5); zu[s] = 0; } } }
	}
	void lied(StageCtx& c, const Fahrt& F, float d) { // im tiefen Ton, in jeder zweiten bis dritten Strophe schweigt er
		const long long n = (long long)(std::floor(c.g.time / kLiedTakt)); const float t = float(c.g.time - double(n) * kLiedTakt), ab = 3 + 12 * hash2(int(n % 100000), 41), u = (t - ab) / kLiedLang; const bool singt = hash2(int(n % 100000), 42) < .72f; if (!singt || u < 0 || u > 1) return; laut = std::max(laut, smooth(0, .15f, u) * smooth(1, .6f, u));
		if (n != strophe) { if (u < .12f && d < 420) c.fx.play("wal.lied", maul(F), .75f, .94f + .12f * hash2(int(n % 100000), 43)); strophe = n; }
	}
	void atem(StageCtx& c, const Fahrt& F, float d) {
		const float k = walStoss(c.g.time); const V3 L = F.aussen({kWalBlasloch.x, 0, walOben(kWalBlasloch.x, 0) + .15f}), auf = F.jetzt.x.dir({-.10f, 0, 1}), mit = F.tempo(L); const int will = k > .05f ? 2 : k < 0 ? 1 : 0; Rng& r = c.fx.rng;
		if (will != blas && !frisch && d < 260) { if (will == 2) { c.fx.play("wal.blas", L, 1); c.fx.push(L, 7, .8f); } else if (will == 1) c.fx.play("wal.holt", L, .7f); } blas = will; if (d > 700) return; const float fern = d > 160 ? 2.2f : 1;
		const auto wolke = [&](Mote m, float v0, float v1, float weit, float size, float grow, float life, float a, float glow, float grav, uint8_t fl) { Spark q; const float w = r.range(0, kTau), s = std::sqrt(r.f()); V3 x, y; x = F.jetzt.x.dir({1, 0, 0}); y = F.jetzt.x.dir({0, 1, 0}); q.p = L + x * (std::cos(w) * s * 1.2f) + y * (std::sin(w) * s * .35f); q.v = mit + auf * r.range(v0, v1) + (x * std::cos(w) + y * std::sin(w)) * (weit * s); q.life = life * r.range(.7f, 1.2f); q.size = size * r.range(.7f, 1.3f); q.grow = grow; q.drag = 1.15f; q.grav = grav; q.glow = glow; q.spin = r.range(-.8f, .8f); q.wind = .25f; q.curl = .4f; q.c0 = rgba(mitA(hex(0xf4f8fa), a)); q.c1 = rgba(mitA(hex(0xc9d8e2), 0)); q.kind = uint32_t(m) | (r.next() & 255u) << 16 | uint32_t(fl) << 24; c.fx.spark(q); };
		if (k > .05f) { for (int i = 0; i < 6 && c.fx.every(acc[0], 62.f * k / fern, c.dt); ++i) wolke(Mote::Mist, 16, 27, 1.6f, .85f * fern, 4.2f, 3.4f, .34f, .02f, -.1f, kLit); if (d < 160) for (int i = 0; i < 8 && c.fx.every(acc[1], 130.f * k, c.dt); ++i) wolke(Mote::Spray, 14, 30, 2.4f, .055f, .6f, 1.7f, .8f, .25f, 7.f, 0); }
		else if (k < 0 && d < 90 && c.fx.every(acc[1], 16, c.dt)) { Burst b; b.look = Mote::Pollen; b.c0 = mitA(hex(0xe9f0d8), .8f); b.c1 = mitA(b.c0, 0); b.glow = .3f; b.size = .03f; c.fx.pull(L + mit * .6f, 2.4f, 1, .6f, b); } // zieht Halme und Staub hinein, bevor er blaest
	}
	void umher(StageCtx& c, const Fahrt& F, float d, float nacht) {
		Rng& r = c.fx.rng; const V3 mit = F.tempo(F.jetzt.x.p);
		for (int k = 0; d < 520 && k < 4 && c.fx.every(acc[2], 26, c.dt); ++k) { // Wolke bleibt an den Hinterkanten haengen und zieht als Schleier nach
			const bool fluke = r.f() < .3f; const float f = r.f() < .5f ? -1.f : 1.f, s = fluke ? r.range(.45f, 1.f) : std::pow(r.f(), .6f) * .85f + .15f; const V3 a = fluke ? walFluke(f * s, kPi) : walFlosse(int(f), s, kPi); Spark q; q.p = F.aussen(a + V3{r.range(-.2f, .5f), 0, r.range(-.15f, .15f)}); q.v = mit * r.range(.55f, .7f) + V3{r.range(-.15f, .15f), r.range(-.15f, .15f), r.range(-.12f, .06f)}; q.life = r.range(4.f, 7.f); q.size = r.range(1.1f, 2.2f) * (.6f + .7f * s); q.grow = 2.2f; q.drag = .10f; q.spin = r.range(-.12f, .12f); q.wind = .06f; q.curl = .12f; q.c0 = rgba(mitA(hex(0xeef4f8), .075f)); q.c1 = rgba(mitA(hex(0xdfe9f1), 0)); q.kind = uint32_t(Mote::Soft) | (r.next() & 255u) << 16 | uint32_t(kLit) << 24; c.fx.spark(q); }
		if (d > 60) return; const V3 e = F.innen(c.eye); if (e.z > 14 || e.z < -8) return;
		if (c.fx.every(acc[3], 9, c.dt)) { const float x = clampf(e.x + r.range(-11.f, 13.f), -24.f, 18.f), y = clampf(e.y + r.range(-6.f, 6.f), -5.5f, 5.5f); Spark q; q.p = F.aussen({x, y, walOben(x, y) + r.range(.2f, 2.2f)}); q.v = mit + V3{r.range(-.3f, .3f), r.range(-.3f, .3f), r.range(.0f, .25f)}; q.life = r.range(3.f, 6.f); q.curl = 1.1f; const bool gluh = nacht > .5f; q.size = gluh ? .035f : .022f; q.glow = gluh ? 2.4f : .15f; q.c0 = rgba(gluh ? hex(0xbfeaff) : hex(0xf2f0d8)); q.c1 = rgba(mitA(gluh ? hex(0x6fc6ff) : hex(0xf2f0d8), 0)); q.kind = uint32_t(Mote::Pollen) | (r.next() & 255u) << 16; c.fx.spark(q); }
	}
	void tick(StageCtx& c) override {
		const Fahrt& F = c.g.world.col.fahrt; const float d = F.on() ? dist(F.jetzt.x.p, c.eye) : 1e9f; if (d > kWalWeit || realmAt(c.eye) == Realm::Deep) { frisch = true; return; }
		const float dt = c.dt, nacht = 1 - c.g.sun(); laut = std::max(0.f, laut - dt * .5f); auge(c, F, dt); lied(c, F, d); const float ph = float(c.g.time / double(kWalStoss) - std::floor(c.g.time / double(kWalStoss))); // 0: er blaest
		WalRegung R; R.atem = ph < .2f ? mix(1.f, -1.f, smooth(0, .2f, ph)) : mix(-1.f, 1.f, smooth(.35f, .98f, ph)); R.gesang = laut; R.nacht = nacht; for (int s = 0; s < 2; ++s) { R.lid[s] = std::max(zu[s], .16f * nacht); R.blick[s] = blick[s]; }
		R.perle = c.local < 0 || c.local >= int(c.g.players.size()) || Wal::perle(c.g, c.local); offen = frisch ? (R.perle ? 1.f : .1f) : damp(offen, R.perle ? 1.f : .1f, 1.2f, dt); R.muschel = offen + .04f * std::sin(float(std::fmod(c.g.time, 600.)) * .7f); BodyCall leib, bau; walPose(F.jetzt, R, leib, bau); leib.f.wet = bau.f.wet = .7f * c.g.wetAt(F.jetzt.x.p); c.st.call(leib); c.st.call(bau);
		if (d < 420) { atem(c, F, d); umher(c, F, d, nacht); } else if (d < 700) atem(c, F, d);
		if (d < 240) { const float fl = 1 + .06f * std::sin(float(std::fmod(c.g.time, 600.)) * 7.3f); c.fx.lamp(F.aussen(kWalLampe + V3{0, -.1f, .30f}), hex(0xffb866), 8.5f, (.35f + 1.25f * nacht) * fl, 3); if (nacht > .3f && d < 120) for (float s : {-1.f, 1.f}) c.fx.lamp(F.aussen({2, s * 11.5f, -7}), hex(0x6fc6ff), 15, .55f * nacht * (.6f + .6f * laut), 1); if (R.perle) c.fx.lamp(F.aussen({kWalMuschel.x + .25f, kWalMuschel.y, walOben(kWalMuschel.x, kWalMuschel.y) + .3f}), hex(0xd8d0ff), 2.6f, .35f + .35f * nacht, 1); }
		frisch = false;
	}
	void event(StageCtx& c, const GameEvent& e) override {
		if (e.kind != EvKind::Effect || e.a.rfind("wal.", 0) != 0) return; const Fahrt& F = c.g.world.col.fahrt; if (!F.on()) return;
		if (e.a == "wal.ruf") { laut = 1; c.fx.play("wal.lied", maul(F), 1.f, .86f); }
		else if (e.a == "wal.perle") { c.fx.play("wal.perle", e.p, 1.f); Burst b; b.look = Mote::Star; b.c0 = hex(0xffffff); b.c1 = mitA(hex(0xb8b0ff), 0); b.glow = 2.4f; b.size = .05f; b.life = 1.6f; b.v0 = .5f; b.v1 = 2.6f; b.spin = 2; b.grav = -.3f; c.fx.burst(e.p, {0, 0, 1}, 34, b); c.fx.blink(e.p, hex(0xd8d0ff), 7, 1.6f, .7f); }
	}
};
} // namespace
std::unique_ptr<StageActor> walActor() { return std::make_unique<WalActor>(); }
} // namespace aether
