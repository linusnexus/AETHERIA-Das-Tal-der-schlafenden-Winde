// Bitten der Dorfleute in Bild und Klang: Schimmer ueber Fundstuecken, Funken beim Finden, Dank, kreisende Sterne, Windspiel und Harfe
#include "Aether/Errand.h"
#include "Aether/Folk.h"
#include "Aether/Layout.h"
#include "Aether/Show.h"
#include <algorithm>
#include <cmath>

namespace aether {
static const V3 kHoch{0, 0, 1};
static const Col kWarm_ = hex(0xffcf74), kHell_ = hex(0xfff0cc);
static Col al(Col c, float a) { c.a = a; return c; }
static Col sightCol(int s) { switch (Relic(s)) { case Relic::DryBed: return hex(0xbfe4f4); case Relic::Sand: return hex(0xffc2ba); case Relic::DeadLamp: return hex(0xa070ff); case Relic::Spores: return hex(0x4fe0e8); case Relic::Komma: return hex(0xb8a0d8); case Relic::Plant: return hex(0xc8dc90); case Relic::Page: return hex(0x9ad0ff); default: return kWarm_; } }

bool Vfx::errandEffect(const Game& g, const GameEvent& e) {
	(void)g; if (e.a == "bitte.fund") { const Relic s = Relic(int(e.k)); const Col c = sightCol(int(e.k)); const V3 p = e.p + kHoch * .35f; sparks(p, kHoch * 1.6f, 22, .9f, 1.3f, al(mix(c, kHell_, .3f), 1), .022f); lring(e.p + kHoch * .06f, kHoch, .2f, 1.3f, .05f, .7f, al(c, .8f));
		if (s == Relic::DryBed) for (int i = 0; i < int(46 * density) + 6; ++i) { Particle& q = add(Fx::Drop, e.p + V3{rng.range(-.6f, .6f), rng.range(-.45f, .45f), rng.range(1.f, 1.6f)}, {0, 0, -.4f}, rng.range(.4f, .8f), rng.range(.012f, .024f), hex(0xd4ecf4)); q.grav = 7; q.floor = e.p.z + .1f; }
		if (s == Relic::DeadLamp) { flare(e.p + kHoch * 1.8f, 1.6f, .7f, hex(0xc0a0ff), 0); glint(e.p + kHoch * 1.8f, hex(0xa070ff), 10, 2.4f, 1.2f); lring(e.p + kHoch * .08f, kHoch, .4f, 4.5f, .08f, 1.4f, al(hex(0xa070ff), .7f)); }
		if (s == Relic::Star) { flare(p, 1.1f, .5f, kHell_, 0); glint(p, kWarm_, 6, 1.6f, .7f); } if (s == Relic::Komma) for (int i = 0; i < 9; ++i) { Particle& q = add(Fx::Wing, e.p + kHoch * 1.1f, V3{rng.range(-1.4f, 1.4f), rng.range(-1.4f, 1.4f), rng.range(1.4f, 2.6f)}, rng.range(.9f, 1.6f), .10f, hex(0x5a4a74)); q.drag = .5f; } return true; }
	if (e.a == "bitte.dank") { const V3 p = e.p + kHoch * .8f; flare(p, 2.2f, .6f, kHell_, 0); glint(p, kWarm_, 14, 1.8f, 1.4f); for (int i = 0; i < 2; ++i) lring(e.p + kHoch * .08f, kHoch, .4f, 2.4f + 1.4f * float(i), .07f, 1.1f + .4f * float(i), al(i ? kHell_ : kWarm_, .8f)); sparks(p, kHoch * 2.2f, 46, 1.6f, 2.f, al(kWarm_, 1), .03f); return true; } return false;
}
void Vfx::errand(const Game& g, V3 cam, float dt) {
	const float D = density * (reduced ? .5f : 1.f), t = float(std::fmod(g.time, 3600.0)); const auto& E = errands();
	for (size_t e = 0; e < E.size(); ++e) { const int i = int(e), sta = errandState(g.f, i); const int who = g.npcIndex(E[e].who);
		// wer eine Bitte hat oder auf Antwort wartet: ein paar warme Funken ueber dem Kopf
		if (who >= 0 && sta <= int(E[e].steps.size()) + 1) { const Npc& n = g.npcs[size_t(who)]; const bool wait = sta == int(E[e].steps.size()) + 1, ask = errandOpen(g.f, i) && g.f.has(std::string("gesagt.folk.") + E[e].who); const float d = dist(n.m.p, cam); if ((wait || ask) && d < 26 && rng.f() < (wait ? 9.f : 5.f) * D * dt) { Particle& q = add(Fx::Halo, n.m.p + V3{rng.range(-.16f, .16f), rng.range(-.16f, .16f), 2.0f}, kHoch * rng.range(.12f, .3f), rng.range(1.1f, 2.f), rng.range(.014f, .026f), wait ? kHell_ : kWarm_); q.drag = .3f; q.spin = 2; } }
		if (!sta && who >= 0 && E[e].steps[0].look == Relic::Komma) if (const Npc& n = g.npcs[size_t(who)]; dist(n.m.p, cam) < 30) { const float a = t * 2.3f + .8f * std::sin(t * 1.1f); Particle& q = add(Fx::Wing, n.m.p + V3{std::cos(a) * .42f, std::sin(a) * .42f, 1.62f * n.height + .13f * std::sin(t * 3.7f)}, {}, .06f, .13f, hex(0x5a4a74)); q.drag = 1; } // Komma ist noch daheim
		if (!sta) continue; if (sta == kErrandDone) { if (E[e].gift != Relic::Orrery) continue; const V3 c = errandSpot(g.world, i, E[e].at) + V3{0, 0, 1.75f}; if (dist(c, cam) > 60) continue; const Quat y = qYaw(E[e].yaw); for (int k = 0; k < 4; ++k) { const float R = .32f + .16f * float(k), a = t * (1.1f - .2f * float(k)) + 1.7f * float(k); const Quat q = Quat::axis(norm(V3{std::cos(float(k) * 1.3f), std::sin(float(k) * 1.3f), 0}), .22f + .12f * float(k)); const V3 p = c + rot(y, rot(q, V3{std::cos(a) * R, std::sin(a) * R, 0})); { Particle& s = add(Fx::Halo, p, {}, .06f, .10f, kHell_); s.drag = 1; } if (rng.f() < 14 * D * dt) { Particle& z = add(Fx::Halo, p, {}, rng.range(.5f, 1.1f), rng.range(.012f, .022f), kWarm_); z.drag = 1; } } continue; }
		if (std::string(E[e].id) == "karte" && sta == 2 && g.night() && dist(cam, V3{132, 748, cam.z}) < 60) { // im Eistheater tanzt noch einmal, was von ihr blieb: eine Gestalt aus Schneeglanz
			const float w = t * .55f; const V3 c = errandSpot(g.world, i, V2{132, 748} + V2{std::sin(w) * 8.5f, std::sin(2 * w) * 4.2f}); const int n = std::max(3, int(260 * D * dt)); for (int q = 0; q < n; ++q) { const float h = rng.f() * 1.85f, a = rng.range(0, kTau) + t * 7, r = h < .5f ? .05f : h < 1.f ? mix(.52f, .12f, (h - .5f) * 2) : h < 1.45f ? .13f : .09f; Particle& z = add(Fx::Halo, c + V3{std::cos(a) * r, std::sin(a) * r, h}, {}, rng.range(.25f, .6f), rng.range(.016f, .032f), mix(hex(0xbfe2ff), kHell_, rng.f() * .5f)); z.drag = 1; z.wind = .05f; } for (float s : {-1.f, 1.f}) { const float a = t * 7; Particle& z = add(Fx::Halo, c + V3{std::cos(a) * s * .55f, std::sin(a) * s * .55f, 1.5f + .2f * std::sin(t * 1.3f)}, {}, .4f, .045f, kHell_); z.drag = 1; } }
		if (sta > int(E[e].steps.size())) continue; const ErrandStep& s = E[e].steps[size_t(sta - 1)]; if (s.kind != Ask::Find) continue; const int m = int(g.f.get(std::string("bitte.") + E[e].id + ".m")); for (size_t k = 0; k < s.at.size(); ++k) if (!(m >> k & 1)) { const V3 p = errandSpot(g.world, i, s.at[k]); const float d = dist(p, cam); if (d > 45) continue; if (rng.f() < 11 * D * dt) { const float a = rng.range(0, kTau), r = rng.range(.15f, .6f); Particle& q = add(Fx::Halo, p + V3{std::cos(a) * r, std::sin(a) * r, rng.range(.1f, .5f)}, kHoch * rng.range(.2f, .6f), rng.range(1.2f, 2.6f), rng.range(.012f, .03f) * (1 + d * .02f), mix(sightCol(int(s.look)), kHell_, .35f)); q.drag = .2f; q.wind = .1f; q.spin = 3; } } }
}
void Show::errand(const Game& g, float dt) { // Glasspiel, Gloeckchen, Harfe und Muehle sind zu hoeren, wo sie stehen
	if ((errandT -= dt) > 0) return; const int n = ++errandN; errandT = 1.6f + 1.9f * hash2(n, 71); const auto& E = errands(); for (size_t e = 0; e < E.size(); ++e) if (errandState(g.f, int(e)) == kErrandDone) { const Relic s = E[e].gift; const char* id = s == Relic::Harp ? "windharfe" : s == Relic::Bells || s == Relic::Mobile ? "windspiel" : s == Relic::Perch ? "fledermaus" : s == Relic::Mill ? "handmuehle" : nullptr; if (!id) continue; const V3 p = errandSpot(g.world, int(e), E[e].at) + V3{0, 0, 1.8f}; if (dist(p, cam.out.p) > 32) continue; if (s == Relic::Harp && n % 2) continue; if (s == Relic::Mill && (g.hour < 8 || g.hour > 18 || n % 2)) continue; cue(id, p, .7f + .3f * hash2(n, 72), .97f + .06f * hash2(n, 73) + (s == Relic::Bells ? .12f : 0.f)); }
}
} // namespace aether
