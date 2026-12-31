// Buehne fuer die Orte hinter den Portalen: Licht in den Rahmen und das Wetter, das nur es dort gibt. Sturmreich: ein Gewitter steht in der Mitte des Rings, Baenke treiben um es herum, Blitze gehen in die Fangstangen. Zeichnungen: Web/bild/fx/gebiete.glsl
#include "Aether/FxKit.h"
#include "Aether/Fernland.h"
#include "Aether/Region.h"
#include "Aether/Show.h"
#include "Aether/Sturm.h"
#include <algorithm>

namespace aether {
Col rahmenLicht(int region);
namespace {
constexpr V3 kUp{0, 0, 1}; enum { kGewitterBild = 4 };
Col mitA(Col c, float a) { c.a = a; return c; }
const Col kBlitz = hex(0xcfe4ff), kWolke = hex(0x49566a), kTief = hex(0x2b3442);
struct FernActor final : StageActor {
	int satz = fxPack("gebiete"); float acc[8] = {}, zuck[14] = {}, bald = 1;

	void portale(StageCtx& c) { // zwei gegenlaeufige Schleier im Rahmen, Funken, die hineinziehen, Licht auf den Stufen
		for (size_t i = 0; i < portals().size(); ++i) if (portalBuilt(int(i))) for (int e = 0; e < 2; ++e) { const PortalDef& p = portals()[i]; const V3 o = e ? p.back : p.p; const float d = dist(o, c.eye); if (d > 170) continue; const Col l = rahmenLicht(p.region); const V3 m = o + kUp * 2.5f; const float frei = smooth(1.8f, 4.2f, dist(m, c.eye)); /* wer eben ankommt, hat den Rahmen im Ruecken und das Auge darin: dann keine Schleier davor */ const V3 f = yawDir(e ? p.backYaw : p.yaw); const float t = float(std::fmod(c.g.time, 512.0));
			for (int k = 0; k < 2; ++k) { Shape& s = c.fx.hold(Form::Plane, int(Paint::Portal), 0, m + f * (.04f * float(k)), 1.95f - .12f * float(k), .45f + .05f * std::sin(t * .9f + float(k)), mitA(k ? hex(0xffffff) : l, (k ? .35f : .85f) * frei), k ? .9f : 1.5f); s.d = f; s.u = kUp; s.w = (k ? -.25f : .16f) * t; } c.fx.hold(Form::Card, int(Paint::Glow), 0, m, 3.4f, .5f, mitA(l, .30f * frei), .9f); c.fx.lamp(m - f * .8f, l, 12, .72f + .12f * std::sin(t * 2.1f), 3); /* der Rahmen selbst steht nah am Licht und ist hell: mehr waescht ihn gelb aus */ if (d > 60 || frei < .5f) continue;
			if (c.fx.every(acc[0], 14, c.dt)) { Burst b; b.look = Mote::Star; b.c0 = hex(0xffffff); b.c1 = mitA(l, 0); b.glow = 2.2f; b.size = .035f; b.life = 1.4f; b.spin = 2; c.fx.pull(m, 2.6f, 1, 1.3f, b); } }
	}
	void bank(StageCtx& c, V3 fuss, float hoch, float breit0, float breit1, float amboss, Col farbe, float a, uint32_t saat, float blitz, bool treibt) { // stehende Wolke als Band zum Auge
		constexpr int n = 13; StripDraw q; q.first = uint32_t(c.st.stripV.size()); q.count = n; q.kind = uint32_t(kGewitterBild) << 8 | uint32_t(satz) << 16 | (saat & 255u) << 24; q.glow = 1; q.arg[0] = -1; q.arg[1] = std::min(blitz, .999f) + (treibt ? 2.f : 0.f); const V3 s = norm(cross(flat(fuss - c.eye), kUp), {1, 0, 0});
		for (int i = 0; i < n; ++i) { const float t = float(i) / float(n - 1), w = mix(breit0, breit1, smooth(0, .55f, t)) + amboss * smooth(.62f, .98f, t); const V3 m = fuss + kUp * (hoch * t); c.st.stripV.push_back({m - s * w, t * hoch, m + s * w, rgba(mitA(farbe, a * smooth(treibt ? 0 : .10f, treibt ? .25f : .44f, t)))}); } c.st.strips.push_back(q);
	}
	void sturm(StageCtx& c) {
		const V3 e = c.eye; const double T = c.g.time; for (float& z : zuck) z = std::max(0.f, z - c.dt * 3.2f); if ((bald -= c.dt) < 0) { bald = c.fx.rng.range(.35f, 1.5f); zuck[c.fx.rng.next() % 14] = 1; }
		struct B { float d; V3 p; float hoch, b0, b1, am; Col f; float a; uint32_t s; bool t; }; std::vector<B> v; // hinten zuerst
		for (int i = 0; i < 4; ++i) { const float a = kTau * float(i) / 4 + float(std::fmod(T * .03, double(kTau))); const V3 p = yawDir(a) * 17.f + kUp * (786.f + 9.f * float(i)); v.push_back({distXY(p, e), p, 250.f - 14.f * float(i), 58, 40, 120, mix(kWolke, kTief, .25f * float(i)), 1, uint32_t(i * 37), false}); }
		for (int i = 0; i < 10; ++i) { const float r = 74.f + 9.f * float(i % 4), a = kTau * float(i) / 10 + float(std::fmod(T * double(.022f - .001f * float(i % 4)), double(kTau))); const V3 p = yawDir(a) * r + kUp * (838.f + 13.f * float((i * 3) % 7)); v.push_back({distXY(p, e), p, 38.f + 9.f * float(i % 3), 26, 30, 0, mix(kWolke, hex(0x7f8ea2), .3f + .1f * float(i % 4)), .92f, uint32_t(90 + i * 11), true}); }
		std::vector<size_t> o(v.size()); for (size_t i = 0; i < o.size(); ++i) o[i] = i; std::sort(o.begin(), o.end(), [&](size_t a, size_t b) { return v[a].d > v[b].d; }); for (size_t i : o) { const B& b = v[i]; if (b.d < 8) continue; bank(c, b.p, b.hoch, b.b0, b.b1, b.am, b.f, b.a * smooth(8.f, 40.f, b.d), b.s, zuck[i], b.t); }
		if (c.fx.every(acc[1], .85f, c.dt)) { // aus der Saeule in eine Fangstange oder ins Wolkenmeer
			const auto& s = sturmStangen(); const V3 von = yawDir(c.fx.rng.f() * kTau) * 34.f + kUp * c.fx.rng.range(880.f, 1000.f); V3 z = yawDir(c.fx.rng.f() * kTau) * c.fx.rng.range(60.f, 150.f) + kUp * kSturmMeer; const bool st = !s.empty() && c.fx.rng.f() < .55f; if (st) z = s[c.fx.rng.next() % s.size()]; c.fx.bolt(von, z, 1.1f, .34f, kBlitz, 6, .10f); c.fx.blink(mix(von, z, .6f), kBlitz, 60, 3, .25f); if (st) { c.fx.flare(z, 3.5f, .22f, hex(0xffffff), 4); c.fx.blink(z, kBlitz, 26, 5, .4f); Burst b; b.look = Mote::Streak; b.c0 = hex(0xffffff); b.c1 = mitA(hex(0x6fb0ff), 0); b.glow = 5; b.size = .05f; b.life = .9f; b.v0 = 3; b.v1 = 11; b.cone = 1.2f; b.grav = 8; b.stretch = .05f; c.fx.burst(z, kUp, 26, b); } }
		if (c.fx.every(acc[2], 3.2f, c.dt)) { const V3 a = yawDir(c.fx.rng.f() * kTau) * c.fx.rng.range(20.f, 40.f) + kUp * c.fx.rng.range(850.f, 1010.f); c.fx.bolt(a, a + V3{c.fx.rng.range(-40, 40), c.fx.rng.range(-40, 40), c.fx.rng.range(-30, 30)}, .7f, .22f, kBlitz, 4, .14f); }
		if (c.g.world.shelter(e) > .8f) return; const V3 w = norm(V3{-e.y, e.x, 0}); // Wind laeuft im Kreis um das Gewitter
		for (int k = 0; k < 5 && c.fx.every(acc[3], 46, c.dt); ++k) { Burst b; b.look = Mote::Streak; b.c0 = mitA(hex(0xb8c8d8), .5f); b.c1 = mitA(b.c0, 0); b.glow = .3f; b.size = .025f; b.life = .7f; b.v0 = 11; b.v1 = 21; b.cone = .07f; b.stretch = .07f; c.fx.burst(e - w * 9.f + V3{c.fx.rng.range(-12, 12), c.fx.rng.range(-12, 12), c.fx.rng.range(-2, 6)}, w - kUp * .12f, 1, b); }
		if (c.fx.every(acc[4], 5, c.dt)) { Burst b; b.look = Mote::Leaf; b.c0 = c.fx.rng.f() < .6f ? hex(0xc07a44) : hex(0x6fa494); b.c1 = b.c0; b.glow = 0; b.size = .10f; b.life = 3; b.v0 = 5; b.v1 = 10; b.cone = .3f; b.curl = 1.4f; b.spin = 6; b.flags = kLit; c.fx.burst(e - w * 10.f + V3{c.fx.rng.range(-9, 9), c.fx.rng.range(-9, 9), c.fx.rng.range(-1, 4)}, w, 1, b); }
		if (c.fx.every(acc[5], 1.3f, c.dt)) c.fx.push(e + w * 5.f, 14, .8f);
	}
	void tick(StageCtx& c) override { portale(c); if (fernAt(c.eye) == Fern::Sturm) sturm(c); fernBuehne(c); }
};
}
std::unique_ptr<StageActor> fernActor() { return std::make_unique<FernActor>(); }
} // namespace aether
