// Himmel, Wetter, Sturmwand und Rastlichter der Gebiete auf der Buehne. Regeln dazu: Region.cpp, RegionGate.cpp, RegionRest.cpp. Zeichnungen: Web/bild/fx/gebiete.glsl
#include "Aether/FxKit.h"
#include "Aether/Outer.h"
#include "Aether/Region.h"
#include "Aether/Show.h"
#include "Aether/Outland.h"
#include "Land/Land.h"
#include <algorithm>

namespace aether {
namespace {
enum Bild { kSturm, kKranz, kRissBlende, kRauch };
constexpr V3 kUp{0, 0, 1};
Col withA(Col c, float a) { c.a = a; return c; }
const Col kDunkel = hex(0x2b3442), kHell = hex(0x9fb0c2), kWarm = hex(0xffb45e), kFunke = hex(0xffd9a0), kGewitter = hex(0xcfe4ff), kGlut = hex(0xff8a2a);

// Rauchsaeulen je Gebiet: wer ein weiteres Land rauchen lassen will, haengt hier Zeilen an
struct Rauch { V3 p; float breit, hoch; Col russ, glut; float weit; };
const std::vector<Rauch>& saeulen() {
	static const std::vector<Rauch> v = [] {
		const V2 k = landDef(Land::Asche).mid; std::vector<Rauch> o{{{1085, 148, 218}, 62, 470, hex(0x211c1b), hex(0xff8a2a), 1500}}; // der Berg, zu sehen aus dem ganzen Gebiet
		for (int j = -3; j <= 3; ++j) for (int i = -3; i <= 3; ++i) { if (hash2(i + 9, j + 9, 811) > .5f) continue; V3 best; float w = .6f; for (int n = 0; n < 160; ++n) { const float x = k.x + (float(i) + hash2(n, i + 9, 812 + uint32_t(j + 9))) * 105.f, y = k.y + (float(j) + hash2(n, i + 9, 840 + uint32_t(j + 9))) * 105.f, g = glutAt(x, y); if (g > w) { w = g; best = {x, y, landHeight(x, y)}; } } if (w > .6f) o.push_back({best, 4.5f + 4.f * hash2(i + 9, j + 9, 813), 46.f + 40.f * hash2(i + 9, j + 9, 814), hex(0x37302d), hex(0xff8a2a), 520}); } // Schlote in den heissesten Spalten
		return o; }();
	return v;
}
struct RegionActor final : StageActor {
	std::vector<V3> schlote; V3 schlotAt{1e9f, 0, 0};
	static constexpr int kRays = 168; static constexpr float kFar = 950.f; float ray[kRays], fuss[kRays]; V3 at{1e9f, 0, 0}; uint32_t mask = 0; int turn = 0; float acc[15] = {}, blitz = 2, flug = -1; V3 auge; std::vector<V3> heiss; V3 heissAt{1e9f, 0, 0}; int satz = fxPack("gebiete");
	void reset() override { at = {1e9f, 0, 0}; mask = 0; flug = -1; }

	// Die Wand ist der Rand des Felds stormAt, vom Auge aus gesehen: je Richtung die erste Stelle, an der es dichter als .3 wird
	void strahl(int i, V3 e) { const float a = kTau * float(i) / kRays; const V2 d{std::cos(a), std::sin(a)}; float r = 0, s = 7; for (; r < kFar; r += s, s = std::max(7.f, r * .045f)) if (stormAt(mask, e.x + d.x * r, e.y + d.y * r) > .30f) break; if (r >= kFar) { ray[i] = -1; return; } float lo = std::max(0.f, r - s), hi = r; for (int k = 0; k < 5; ++k) { const float m = (lo + hi) * .5f; (stormAt(mask, e.x + d.x * m, e.y + d.y * m) > .30f ? hi : lo) = m; } ray[i] = hi; const V2 q{e.x + d.x * hi, e.y + d.y * hi}; fuss[i] = outerAt(q.x, q.y) ? landGround(q.x, q.y) : c0->g.world.terrain.height(q.x, q.y); }
	const StageCtx* c0 = nullptr;
	void sturm(StageCtx& c) {
		const uint32_t now = shutLands(c.g.f); const V3 e = c.eye; if (!now || realmAt(e) != Realm::Valley || e.z > 260) return; c0 = &c; if (now != mask || distXY(at, e) > 26) { mask = now; at = e; for (int i = 0; i < kRays; ++i) strahl(i, e); } else for (int k = 0; k < 10; ++k) { turn = (turn + 1) % kRays; strahl(turn, e); } at = distXY(at, e) > 5 ? e : at;
		{ // Ueber der Schlucht steht der Fuss tief im Wolkenmeer, vom Greif aus klaffte dort ein Loch in der Wand. Wer hoch ueber dem Boden ist, sieht sie dort geschlossen, vom Boden aus bleibt sie, wie sie war
			const float boden = outerAt(e.x, e.y) ? landGround(e.x, e.y) : c.g.world.terrain.height(e.x, e.y), ziel = smooth(14.f, 40.f, e.z - boden) * smooth(layout::kCloudSea, layout::kCloudSea + 25.f, e.z); flug = flug < 0 || dist(auge, e) > 40 ? ziel : flug + clampf(ziel - flug, -c.dt * .5f, c.dt * .5f); auge = e; }
		std::vector<StripV> v; for (int lage = 1; lage >= 0; --lage) { // hintere Lage hoeher und dunkler: die Wand hat Tiefe
			auto flush = [&] { if (v.size() > 2) { StripDraw d; d.first = uint32_t(c.st.stripV.size()); d.count = uint32_t(v.size()); d.kind = uint32_t(kSturm) << 8 | uint32_t(satz) << 16 | uint32_t(lage * 90) << 24; d.glow = 1; d.arg[0] = -float(lage); /* ueber 0 hiesse: Breite, zum Auge gedreht */ d.arg[1] = blitz < 0 ? sat(-blitz * 6) : 0; c.st.stripV.insert(c.st.stripV.end(), v.begin(), v.end()); c.st.strips.push_back(d); } v.clear(); };
			float war = -1, u = 0; V3 q0; for (int i = 0; i <= kRays; ++i) { const int k = i % kRays; const float r = ray[k]; if (r < 0 || (war > 0 && std::fabs(r - war) > 24.f + .22f * std::min(r, war))) flush(); war = r; if (r < 0) continue; const float a = kTau * float(k) / kRays, R = r + (lage ? 26.f : 3.f); V3 q{e.x + std::cos(a) * R, e.y + std::sin(a) * R, fuss[k] - 5.f}; const float hub = flug * std::max(0.f, layout::kCloudSea - 6.f - fuss[k]), senke = flug * std::max(0.f, -5.f - (q.z + hub)); q.z += hub; if (!v.empty()) u += distXY(q, q0); q0 = q; const float H = lage ? 118.f : 84.f; v.push_back({q, u, q + kUp * (H + senke), rgba(withA(lage ? kDunkel * .7f : kDunkel, 1.f))}); } flush(); }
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
		{ Burst b; b.look = Mote::Ash; b.c0 = hex(0x8d857f); b.c1 = withA(hex(0x5a524e), .2f); b.glow = 0; b.size = .04f; b.grow = 1; b.life = 5; b.v0 = .4f; b.v1 = 1.1f; b.cone = .5f; b.curl = .8f; b.wind = 1; fall(6, w.ash, 90, 16, 8, b, norm(wind * .5f - kUp)); b.look = Mote::Ember; b.c0 = hex(0xffa040); b.c1 = withA(hex(0xc85208), 0); b.glow = 3; b.size = .02f; fall(7, w.ash, 22, 16, 5, b, norm(wind + kUp * .6f)); }
		{ /* nur Koerner: die Schleier zeichnet der Zeichner selbst, grosse Ballen stehen als Klumpen in der Luft */ Burst b; b.look = Mote::Sand; b.c0 = withA(hex(0xd9b27a), .8f); b.c1 = withA(hex(0xd9b27a), 0); b.glow = 0; b.size = .04f; b.grow = 1; b.life = 1.4f; b.v0 = 8; b.v1 = 17; b.cone = .12f; b.flags = kLit; fall(8, w.sand, 60, 18, 3, b, norm(wind + kUp * .05f)); }
		{ Burst b; b.look = Mote::Pollen; b.c0 = hex(0xfff0c0); b.c1 = withA(hex(0xfff0c0), 0); b.glow = .8f; b.size = .022f; b.life = 6; b.v0 = .1f; b.v1 = .5f; b.curl = 1.1f; b.wind = .6f; fall(9, w.spores, 26, 13, 4, b, wind); }
	}
	void rauch(StageCtx& c) { // stehende Saeulen, vom Hoehenwind gebogen; Zeichnung gbRauch
		const V3 e = c.eye; if (realmAt(e) != Realm::Valley || e.z > 420) return; const float a = float(std::fmod(c.g.time, 7200.0)) * .004f + .6f; const V3 wind{std::cos(a), std::sin(a), 0}; std::vector<std::pair<float, const Rauch*>> l; for (const Rauch& r : saeulen()) if (const float d = distXY(r.p, e); d < r.weit && d > 9) l.push_back({d, &r}); std::sort(l.begin(), l.end(), [](const auto& x, const auto& y) { return x.first > y.first; });
		for (const auto& [d, r] : l) { constexpr int n = 11; StripDraw q; q.first = uint32_t(c.st.stripV.size()); q.count = n; q.kind = uint32_t(kRauch) << 8 | uint32_t(satz) << 16 | (uint32_t(r->p.x * 7 + r->p.y * 3) & 255u) << 24; q.glow = 1; q.arg[0] = -1; q.arg[1] = r->breit; const V3 s = norm(cross(flat(r->p - e), kUp), {1, 0, 0}); const float nah = smooth(9.f, 34.f, d) * smooth(r->weit, r->weit * .72f, d);
			for (int i = 0; i < n; ++i) { const float t = float(i) / float(n - 1), w = r->breit * (.34f + 1.05f * std::pow(t, .75f)); const V3 m = r->p + kUp * (r->hoch * t - r->breit * .12f) + wind * (r->hoch * .46f * t * t); c.st.stripV.push_back({m - s * w, t * r->hoch, m + s * w, rgba(withA(r->russ, nah))}); } c.st.strips.push_back(q); }
		if (const float d = len(V3{1085, 148, 214} - e); d > 130 && d < 1300) c.fx.hold(Form::Card, int(Paint::Glow), 0, {1085, 148, 224}, 105, .5f, withA(kGlut, .55f), .55f + .9f * c.g.night()); // Schein ueber dem Kessel
	}
	void loecher(StageCtx& c) { // Rauchloecher in den Aschefeldern: duenne Faeden, die der Wind mitnimmt
		const V3 e = c.eye; if (e.x < 250 || realmAt(e) != Realm::Valley || landAt(e.x, e.y) != Land::Asche) { schlote.clear(); schlotAt = {1e9f, 0, 0}; return; }
		if (distXY(schlotAt, e) > 6) { schlotAt = e; schlote.clear(); for (int j = -8; j <= 8; ++j) for (int i = -8; i <= 8; ++i) { V2 p; if (!land::rauchloch(e.x + 4.5f * float(i), e.y + 4.5f * float(j), p)) continue; if (std::any_of(schlote.begin(), schlote.end(), [&](V3 q) { return sqr(q.x - p.x) + sqr(q.y - p.y) < 1; })) continue; schlote.push_back({p.x, p.y, landHeight(p.x, p.y)}); } }
		if (schlote.empty() || !c.fx.every(acc[14], std::min(9.f, 1.1f * float(schlote.size())), c.dt)) return; const V3 p = schlote[size_t(c.fx.rng.f() * float(schlote.size())) % schlote.size()];
		Burst b; b.look = Mote::Smoke; b.c0 = withA(hex(0x5a514b), .34f); b.c1 = withA(hex(0x6d655f), 0); b.glow = 0; b.size = .26f; b.grow = 3.4f; b.life = 4.2f; b.v0 = .7f; b.v1 = 1.3f; b.cone = .10f; b.drag = .12f; b.curl = .35f; b.wind = .8f; c.fx.burst(p + kUp * .05f, kUp, 1, b);
	}
	void glut(StageCtx& c) { // was aus den Spalten kommt: Funken, Flammen, Qualm, flimmernde Luft, Licht
		const V3 e = c.eye; if (e.x < 250 || realmAt(e) != Realm::Valley) { heiss.clear(); heissAt = {1e9f, 0, 0}; return; }
		if (distXY(heissAt, e) > 7) { heissAt = e; heiss.clear(); for (int j = -10; j <= 10; ++j) for (int i = -10; i <= 10; ++i) { const float x = std::floor(e.x / 4.f + float(i)) * 4.f + 3.f * hash2(i, j, 71), y = std::floor(e.y / 4.f + float(j)) * 4.f + 3.f * hash2(i, j, 72); if (glutAt(x, y) > .7f) heiss.push_back({x, y, landHeight(x, y)}); } std::sort(heiss.begin(), heiss.end(), [&](V3 p, V3 q) { return dist(p, e) < dist(q, e); }); }
		if (heiss.empty()) return; const float t = float(std::fmod(c.g.time, 512.0)), voll = std::min(1.f, float(heiss.size()) / 14.f); int an = 0; V3 war{1e9f, 0, 0}; for (const V3& p : heiss) { if (an >= 6) break; if (dist(p, war) < 5) continue; war = p; c.fx.lamp(p + kUp * .55f, kGlut, 10.5f, 1.5f + .35f * std::sin(t * 1.7f + p.x), 2); ++an; }
		auto wo = [&] { return heiss[size_t(c.fx.rng.f() * float(heiss.size())) % heiss.size()]; };
		for (int k = 0; k < 5 && c.fx.every(acc[10], 34 * voll, c.dt); ++k) { Burst b; b.look = Mote::Ember; b.c0 = kFunke; b.c1 = withA(hex(0xff7a18), 0); b.glow = 3.6f; b.size = .026f; b.life = 3.4f; b.v0 = .7f; b.v1 = 2.6f; b.cone = .5f; b.drag = .25f; b.curl = .9f; b.wind = .8f; b.radius = .6f; c.fx.burst(wo() + kUp * .1f, kUp, 1, b); }
		if (c.fx.every(acc[11], 5 * voll, c.dt)) { Burst b; b.look = Mote::Smoke; b.c0 = withA(hex(0x2c2624), .42f); b.c1 = withA(hex(0x4a423d), 0); b.glow = 0; b.size = .7f; b.grow = 4.2f; b.life = 5; b.v0 = .8f; b.v1 = 1.6f; b.cone = .3f; b.drag = .15f; b.curl = .6f; b.wind = .9f; c.fx.burst(wo() + kUp * .2f, kUp, 1, b); }
		if (c.fx.every(acc[12], 3 * voll, c.dt)) { Burst b; b.look = Mote::Flame; b.c0 = hex(0xffc262); b.c1 = withA(hex(0xff7a18), 0); b.glow = 2.2f; b.size = .34f; b.grow = .5f; b.life = .8f; b.v0 = .5f; b.v1 = 1.1f; b.cone = .2f; c.fx.burst(wo() + kUp * .15f, kUp, 1, b); }
		if (c.fx.every(acc[13], 1.6f, c.dt)) c.fx.warp(heiss[size_t(c.fx.rng.f() * float(std::min<size_t>(heiss.size(), 8)))] + kUp * 1.1f, .9f, 2.2f, 1.9f, .22f);
	}
	void tick(StageCtx& c) override { c.st.air = skyTone(c.g, c.eye); c.fx.pack = satz; sturm(c); rauch(c); licht(c); wetter(c); glut(c); loecher(c); }
	void event(StageCtx& c, const GameEvent& e) override {
		if (e.kind != EvKind::Effect) return; if (e.a == "tor.auf") { // der Sturm reisst auf: Blitz, Riss in der Wand, die Wolken fliehen nach beiden Seiten
			const V3 f = yawDir(e.k), s{-f.y, f.x, 0}, m = e.p + f * 8.f; c.fx.pack = satz; c.fx.flash(kGewitter, .55f); c.fx.kick(.8f, f, -4); c.fx.bolt(m + kUp * 64.f, m, 1.3f, .55f, kGewitter, 7, .24f); { Shape& r = c.fx.own(Form::Plane, kRissBlende, m + kUp * 15.f, 9, 34, 2.6f, kGewitter, kHell, 3.2f); r.d = -f; r.u = s; } c.fx.ring(m + kUp * .3f, kUp, 2, 46, 2.4f, 1.4f, kHell, 1.2f, Paint::Shockwave); c.fx.warp(m + kUp * 8.f, 4, 38, 1.2f, 1.4f); c.fx.push(m, 60, 2); c.fx.play("hueter.einschlag", m, 1.4f, .6f); c.fx.play("hueter.grollt", m, 1.4f, .5f);
			for (int seite = -1; seite <= 1; seite += 2) for (int k = 0; k < 5; ++k) { const V3 q = m + kUp * (3.f + 7.f * float(k)), d = s * float(seite); c.fx.after(.05f * float(k), [q, d](FxKit& x) { Burst b; b.look = Mote::Smoke; b.c0 = withA(hex(0x6d7a8a), .8f); b.c1 = withA(hex(0x9fb0c2), 0); b.glow = 0; b.size = 5; b.grow = 2.6f; b.life = 3.4f; b.v0 = 8; b.v1 = 26; b.cone = .5f; b.drag = .8f; x.burst(q, d, 12, b, true); }); }
			c.fx.after(.5f, [m](FxKit& x) { x.rays(m + kUp * 14.f, 30, 2.4f, hex(0xffe9b8), 1.8f); }); }
		else if (e.a == "rast.an") { const V3 p = e.p + kUp * 1.36f; c.fx.pull(p, 3.2f, 34, .55f, funken()); const V3 o = e.p; const int k = satz; c.fx.after(.5f, [p, o, k](FxKit& x) { x.flare(p, 3.4f, .7f, kWarm, 4); x.ring(o + kUp * .1f, kUp, .4f, 6.5f, .5f, .9f, kWarm, 2); x.column(o, 11, .5f, 1.1f, kWarm, 1.8f); x.burst(p, kUp, 46, funken(), true); x.rays(p, 5, 1.2f, kFunke); x.push(o, 9, 1.2f); x.play("kraft.glut", p, 1, 1); (void)k; }); }
		else if (e.a == "rast") { c.fx.ring(e.p + kUp * .1f, kUp, .3f, 9, .4f, 1.6f, kWarm, 1.2f, Paint::RingSoft); c.fx.burst(e.p + kUp * 1.3f, kUp, 20, funken()); }
		else if (e.a == "rast.reise") for (const V3 q : {e.p, e.d}) { c.fx.column(q, 14, .9f, 1.2f, kFunke, 2.4f); c.fx.flare(q + kUp, 3, .6f, kFunke, 3); c.fx.ring(q + kUp * .1f, kUp, .3f, 5, .4f, .8f, kFunke, 2); c.fx.burst(q + kUp * .4f, kUp, 40, funken(), true); c.fx.push(q, 8, 1); }
		else if (e.a == "spalte.bricht") { Burst b = pulver(); c.fx.burst(e.p + kUp * .2f, kUp, 40, b, true); c.fx.smoke(e.p + kUp * .3f, 7, .5f, 1.4f, .8f, 1.6f, withA(hex(0xe6eef6), .75f)); c.fx.blink(e.p + kUp * .3f, hex(0x7fc4e8), 5, 2, .3f); c.fx.play("schritt.schnee", e.p, 1, .6f); c.fx.play("krug.bruch", e.p, .5f, .55f); }
		else if (e.a == "dorn.sticht") { Burst b = pulver(); b.look = Mote::Leaf; b.c0 = hex(0x5a2a22); b.c1 = withA(hex(0x2a1512), 0); b.size = .05f; c.fx.burst(e.p + kUp * .3f, kUp, 26, b, true); c.fx.play("schritt.holz", e.p, 1, 1.5f); c.fx.play("kraft.wurzel", e.p, .4f, 1.3f); }
		else if (e.a == "glas.schneidet") { Burst b = pulver(); b.look = Mote::Shard; b.c0 = hex(0xe4fbf6); b.c1 = withA(hex(0x6fc0bc), 0); b.glow = .8f; b.size = .04f; c.fx.burst(e.p + kUp * .3f, kUp, 34, b, true); c.fx.blink(e.p + kUp * .4f, hex(0xaef0ea), 4, 2, .2f); c.fx.play("krug.bruch", e.p, 1, 1.35f); }
		else if (e.a == "glut.brennt") { Burst b = funken(); b.c0 = hex(0xffd070); b.c1 = withA(hex(0xff7a18), 0); c.fx.burst(e.p + kUp * .3f, kUp, 34, b, true); c.fx.flare(e.p + kUp * .3f, 1.6f, .3f, kGlut, 3); c.fx.smoke(e.p + kUp * .4f, 5, .4f, 1.2f, .7f, 1.4f, withA(hex(0x2c2624), .7f)); c.fx.blink(e.p + kUp * .5f, kGlut, 7, 3, .35f); }
		else if (e.a == "sturm.ablage") { c.fx.dust(e.p, 3, 16); c.fx.push(e.p, 9, 1.4f); }
	}
	static Burst pulver() { Burst b; b.look = Mote::Snow; b.c0 = hex(0xf2f6fa); b.c1 = withA(hex(0xbfd4e8), 0); b.glow = 0; b.size = .06f; b.life = 1.1f; b.v0 = 1.5f; b.v1 = 5; b.cone = .8f; b.drag = 1.2f; return b; }
	static Burst funken() { Burst b; b.look = Mote::Ember; b.c0 = kFunke; b.c1 = withA(kWarm, 0); b.glow = 3.4f; b.size = .03f; b.life = 1.2f; b.v0 = 1; b.v1 = 4.5f; b.cone = 1.1f; b.drag = 1.4f; b.curl = .6f; return b; }
};
} // namespace
std::unique_ptr<StageActor> regionActor() { return std::make_unique<RegionActor>(); }
} // namespace aether
