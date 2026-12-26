// Spuren der Tiere: Staub unter schnellen Laeufen, der Lichtschweif des Nordlichtfuchses, der Dunst des Wolkenschleichers.
#include "Aether/Layout.h"
#include "Aether/Show.h"

namespace aether {
static Col al(Col c, float a) { c.a = a; return c; }
static const Col kMinze = hex(0x59e6cf), kFlieder = hex(0xa47bff), kDunst = hex(0xdfe8f4), kErde = hex(0xb79f7c), kSilber = hex(0xcfdcd8);
static const V3 kUp{0, 0, 1};

void Vfx::fauna(const Game& g, V3 cam, float dt) {
	bf.erase(std::remove_if(bf.begin(), bf.end(), [&](const BeastFx& q) { for (const Beast& b : g.fauna) if (b.id == q.id) return false; return true; }), bf.end());
	for (const Beast& b : g.fauna) {
		const float far = dist(b.p, cam); if (b.hidden() || far > 75) continue; BeastFx* q = nullptr; for (BeastFx& k : bf) if (k.id == b.id) q = &k; if (!q) { bf.push_back({}); q = &bf.back(); q->id = b.id; q->mood = b.mood; }
		const V3 fw = yawDir(b.yaw); const bool hop = b.hop >= 0, landed = q->hop && !hop, left = !q->hop && hop, high = kinDef(b.kin).realm == Realm::Sky; const Col soil = high ? kSilber : kErde; const float z = b.scale * kinDef(b.kin).h; q->hop = hop; if (b.airborne() || b.mood == Mood::Perch) continue;
		if (landed && b.speed > 1) puffs(b.p, fw * .8f, 3 + int(5 * z), .10f + .22f * z, .10f + .14f * z, .55f, al(soil, .42f)); if (left) puffs(b.p, fw * -.7f, 3, .1f, .08f + .12f * z, .45f, al(soil, .36f));
		if (!hop && b.speed > 4.f) { q->step += b.speed * dt; if (q->step > .7f + z) { q->step = 0; puffs(b.p - fw * (.5f * z), fw * (-.12f * b.speed) + kUp * .3f, 2, .10f, .08f + .10f * z, .5f, al(soil, .34f)); } }
		if (b.kin == Kin::Marmot && b.mood == Mood::Hide && q->mood != Mood::Hide) puffs(b.p + kUp * .05f, kUp * .5f, 6, .16f, .12f, .6f, al(kErde, .5f));
		if (b.kin == Kin::Aurora) { // der Schweif zieht ein Band aus Nordlicht nach, jeder Tritt laesst einen Ring aufgehen
			const float t = float(std::fmod(g.time, 1000.0)), sit = b.speed < .3f ? 1.f : 0.f; const V3 tail = b.p - fw * mix(.95f, .62f, sit) + kUp * mix(.72f, .16f, sit); const Col c = mix(kMinze, kFlieder, .5f + .5f * std::sin(t * 1.1f)); lights.push_back({tail + kUp * .15f, c, 5.f, .42f + .06f * std::sin(t * 2.3f), false});
			if (q->trail.empty() || dist(q->trail.back(), tail) > .22f) { q->trail.push_back(tail); if (q->trail.size() > 9) q->trail.erase(q->trail.begin()); if (q->trail.size() > 8 && b.speed > 1) { /* ein Band je 1.1 m: mehr liegen uebereinander und ueberstrahlen */ const V3 r{-fw.y, fw.x, 0}; for (int i = 0; i < 2; ++i) { std::vector<V3> p; for (const V3& a : q->trail) p.push_back(a + kUp * (i ? .16f : -.04f) + r * (i ? .06f : -.05f)); Stroke& s = stroke(std::move(p), r, i ? .10f : .17f, .85f, al(i ? kFlieder : c, .42f), .04f); s.k = Fx::Thread; s.hot = true; s.face = true; s.drift = kUp * .28f; s.grow = .10f; } q->trail.erase(q->trail.begin(), q->trail.end() - 4); } }
			if (rng.f() < dt * 16 * density) { Particle& p = add(Fx::Halo, tail + V3{rng.range(-.22f, .22f), rng.range(-.22f, .22f), rng.range(-.10f, .20f)}, V3{rng.range(-.15f, .15f), rng.range(-.15f, .15f), rng.range(.15f, .5f)}, rng.range(1.f, 2.2f), rng.range(.010f, .024f), rng.f() < .5f ? kMinze : kFlieder); p.grav = -.2f; p.drag = 1; p.spin = 3; p.wind = .3f; }
			q->paw += b.speed * dt; if (!hop && b.speed > .8f && q->paw > .85f) { q->paw = 0; lring(b.p + kUp * .05f, kUp, .06f, .42f, .045f, .9f, al(c, .55f)); } }
		if (b.kin == Kin::Stalker) { const bool wild = b.mood == Mood::Threat || b.mood == Mood::Pounce || b.mood == Mood::Recoil; if (rng.f() < dt * (wild ? 22 : b.speed > 1 ? 10 : 4) * density) { Particle& p = add(Fx::Puff, b.p + V3{rng.range(-.6f, .6f), rng.range(-.5f, .5f), rng.range(.02f, wild ? .5f : .15f)}, fw * (-.15f * b.speed) + V3{rng.range(-.2f, .2f), rng.range(-.2f, .2f), rng.range(.02f, .22f)}, rng.range(1.1f, 2.1f), rng.range(.20f, .38f), al(kDunst, wild ? .34f : .22f)); p.grow = .28f; p.drag = 1.4f; p.wind = .25f; }
			if (b.mood == Mood::Pounce && q->mood != Mood::Pounce) { lring(b.p + kUp * .1f, kUp, .3f, 1.7f, .16f, .45f, al(kDunst, .6f)); puffs(b.p, fw * -1.6f, 9, .5f, .30f, .9f, al(kDunst, .5f)); } }
		if (b.kin == Kin::Fox && landed && b.hopH > .9f) { puffs(b.p + fw * .3f, kUp * .7f, 7, .2f, .12f, .6f, al(kErde, .5f)); for (int i = 0; i < 6; ++i) { Particle& p = add(Fx::Leaf, b.p + fw * .35f + kUp * .1f, V3{rng.range(-1, 1), rng.range(-1, 1), rng.range(1.2f, 2.4f)}, 1.1f, .035f, al(hex(0x8fa34a), 1)); p.grav = 5; p.spin = 6; p.drag = 1; } }
		q->mood = b.mood; }
}
bool Vfx::faunaEffect(const Game&, const GameEvent& e) {
	if (e.a != "tier.nebel") return false; const V3 P = e.p; puffs(P, kUp * .5f, 22, .75f, .42f, 1.7f, al(kDunst, .62f), .5f); puffs(P - kUp * .6f, {}, 10, 1.3f, .34f, 1.3f, al(kDunst, .45f)); lring(P - kUp * .5f, kUp, .3f, 2.6f, .22f, .9f, al(kDunst, .6f)); for (int i = 0; i < 18; ++i) { const V3 o = norm(V3{rng.range(-1, 1), rng.range(-1, 1), rng.range(-.3f, 1)}); Particle& q = add(Fx::Halo, P + o * .3f, o * rng.range(.6f, 2.2f) + kUp * .8f, rng.range(1.f, 2.4f), rng.range(.014f, .030f), i % 3 ? kDunst : hex(0xbfe0ff)); q.drag = 2; q.grav = -.5f; q.spin = 3; } return true;
}
} // namespace aether
