// Sonnengreif im Bild: Haltung und Gestalt, Lichtstaub an den Fluegelspitzen, Staub am Boden, Stimme und Schwingen. Regeln stehen in Greif.cpp.
#include "Aether/Show.h"

namespace aether {
static Col al(Col c, float a) { c.a = a; return c; }
static const Col kSonne = hex(0xffc766), kHellGold = hex(0xfff0c4), kStaub = hex(0xc9b48c);
static const V3 kUp{0, 0, 1};

// ------------------------------------------------------------------ Haltung: vor den Figuren, denn der Reiter richtet sich nach dem Sattel
void Show::greifen(const Game& g, float dt) {
	const Greif& G = g.mod.greif; const V3 eye = cam.out.p; const bool war = greifDa; greifDa = false; if (!G.sichtbar(g)) { greifS.fresh = true; return; } Greif::Lage l = G.lage(g); if (dist(l.p, eye) > 420.f) { greifS.fresh = true; return; } if (!war || dist(greifS.l.p, l.p) > 12.f + len(l.v) * dt * 3) greifS.fresh = true; greifDa = true;
	const RayHit h = g.world.col.ray(l.p + kUp * 1.f, {0, 0, -1}, 40.f); float hoehe = h.hit ? std::max(0.f, h.t - 1.f) : 40.f; const V3 fw = yawDir(l.yaw); // Boden unter Vorder- und Hinterhand
	auto boden = [&](V3 p) { const RayHit q = g.world.col.ray(p + kUp * 1.6f, {0, 0, -1}, 4.f); return q.hit && q.n.z > .3f ? q.p.z : -1e9f; }; if (!l.luft) { const float a = boden(l.p + fw * .85f), b = boden(l.p - fw * .85f); if (a > -1e8f && b > -1e8f) l.pitch = clampf(std::atan2(a - b, 1.7f), -.5f, .5f); }
	greifS.band = Greif::zahm(g); if (l.reiter < 0 && G.starr > 0) greifS.w.alert = 1; if (l.wild >= 0) greifS.w.bristle = std::max(greifS.w.bristle, .7f * std::fabs(wildWurf(l.wild))); greifS.step(l, hoehe, l.reiter < 0 && G.starr <= 0, dt);
	V3 look = l.p + fw * 20.f + kUp * 2.6f; if (l.reiter < 0) { float bd = 24; for (const Player& p : g.players) if (p.used && dist(p.m.p, l.p) < bd) { bd = dist(p.m.p, l.p); look = p.m.p + kUp * 1.4f; } if (bd > 23.9f) greifS.w.look = 0; } else look += flat(l.v) * .4f;
	const float t = float(std::fmod(g.time, 3600.0)); const GroundFn floor = [&](float x, float y, float z) { const RayHit q = g.world.col.ray({x, y, z}, {0, 0, -1}, 3.f); return q.hit && q.n.z > .2f ? q.p.z : -1e9f; };
	greifB = {}; greifShape(greifS, t, look, floor, dist(l.p, eye), nullptr, staged ? &greifB : nullptr, greifK); greifBlick = look; if (staged) { greifB.f.wet = .8f * g.wetAt(l.p); }
	// Schwingen und Pranken klingen im Takt der Bewegung
	const float takt = greifS.luft > .4f ? std::floor((greifS.schlag - .9f) / kTau) : std::floor(greifS.w.beat * 2); if (takt != greifTakt && war) { if (greifS.luft > .4f) { if (greifS.kraft > .25f) { cue("greif.schwinge", l.p + kUp * 2.f, .35f + .55f * greifS.kraft, .92f + .14f * hash2(turn, 21)); if (hoehe < 9.f) { fx.push = l.p; fx.pushT = 0; } } } else if (greifS.w.speed > .6f) cue("greif.schritt", l.p, .30f + .5f * greifS.w.run, .92f + .16f * hash2(turn, 22)); } greifTakt = takt;
	if (greifRuhe -= dt; greifRuhe < 0) { greifRuhe = 7.f + 9.f * hash2(turn, 23); if (l.wild < 0 && (G.stufe(g) >= 2 || l.reiter >= 0) && dist(l.p, eye) < 25) { cue("greif.gurren", greifK.kopf, l.reiter < 0 ? .7f : .35f, .95f + .1f * hash2(turn, 24)); if (l.reiter < 0) greifS.w.call = .25f; } }
}
void Show::greifZeigen(const Game& g) {
	const V3 eye = cam.out.p; const float t = float(std::fmod(g.time, 3600.0)); const float feder = g.f.has("greif.feder") ? float(g.f.get("greif.feder")) : 0.f;
	auto zeig = [&](V3 p, float heb, float l) { Kit k(night, {}, 31); federGeoAt(k, {p, (qYaw(t * .25f) * qPitch(heb)).normalized()}, l, 7); };
	if (feder < .5f) { const V3 p = federP(); if (dist(p, eye) < 90) { zeig(p + kUp * (.55f + .06f * std::sin(t * 1.3f)), 1.05f, 1.15f); fx.lights.push_back({p + kUp * 2.6f, kHellGold, 6.f, .60f + .12f * std::sin(t * 1.7f), false}); } } else if (feder > 1.5f && dist(horstP(), eye) < 90) { Kit k(night, {}, 31); federGeoAt(k, {horstP() + V3{1.5f, -1.1f, .16f}, (qYaw(2.2f) * qPitch(.12f)).normalized()}, 1.15f, 7); }
	if (!greifDa) return; const GroundFn floor = [&](float x, float y, float z) { const RayHit q = g.world.col.ray({x, y, z}, {0, 0, -1}, 3.f); return q.hit && q.n.z > .2f ? q.p.z : -1e9f; }; if (staged) { if (!greifB.mesh) { greifShape(greifS, t, greifBlick, floor, 0, nullptr, &greifB, greifK); greifB.f.wet = .8f * g.wetAt(greifS.l.p); } handed.body.push_back(greifB); return; }
	greifShape(greifS, t, greifBlick, floor, dist(greifS.l.p, eye), &night, nullptr, greifK);
}
void Show::greifKlang(const Game&, const GameEvent& e) {
	const std::string& a = e.a; if (a == "greif.schrei" || a == "greif.scheu" || a == "greif.zahm") { cue("greif.schrei", e.p + kUp * 2.6f, a == "greif.scheu" ? .7f : 1.f, a == "greif.scheu" ? 1.10f : 1.f); greifS.w.call = 1; } else if (a == "greif.lauscht") { greifS.w.bristle = 1; greifS.w.alert = 1; cue("greif.gurren", e.p, .5f, 1.35f); } else if (a == "greif.landet") cue("greif.landet", e.p, .5f + .5f * e.k); else if (a == "greif.trau") { cue("greif.gurren", e.p + kUp * 2.f, 1.f); greifS.w.call = .4f; }
}

// ------------------------------------------------------------------ Lichtstaub und Bodenstaub
void Vfx::greif(const Game& g, const GreifSicht& s, const GreifKoerper& k, V3 cam, float dt) {
	const V3 P = s.l.p; const float far = dist(P, cam), tempo = len(s.l.v); if (far > 240) return; const bool luft = s.l.luft;
	if (luft != greifLuft) { greifLuft = luft; if (s.hoch < 3.f) { const V3 f = flat(s.l.v) * .15f; puffs(P + kUp * .1f, f, luft ? 16 : 22, 1.3f, .30f, 1.1f, al(kStaub, .42f), .4f); lring(P + kUp * .08f, kUp, .8f, 3.6f, .40f, .55f, al(kStaub, .14f)); push = P; pushT = 0; for (int i = 0; i < 8; ++i) { Particle& q = add(Fx::Leaf, P + V3{rng.range(-1.6f, 1.6f), rng.range(-1.6f, 1.6f), .2f}, V3{rng.range(-2.2f, 2.2f), rng.range(-2.2f, 2.2f), rng.range(1.2f, 3.f)}, 1.5f, .035f, kSonne); q.grav = 2.4f; q.spin = 5; q.drag = 1.4f; } } }
	if (luft && s.glanz > .2f && far < 160) for (int i = 0; i < 2; ++i) { // an den Spitzen loest sich Licht wie Bluetenstaub
		float& t = greifT[i]; t += dt * (9.f + 26.f * s.glanz) * density * (reduced ? .5f : 1.f); while (t > 1) { t -= 1; Particle& q = add(Fx::Halo, k.spitze[i] - s.l.v * (dt * rng.f()) + V3{rng.range(-.12f, .12f), rng.range(-.12f, .12f), rng.range(-.08f, .08f)}, s.l.v * .10f + V3{rng.range(-.25f, .25f), rng.range(-.25f, .25f), rng.range(-.2f, .25f)}, rng.range(.9f, 2.3f), rng.range(.012f, .034f), rng.f() < .4f ? kHellGold : kSonne); q.drag = 1.5f; q.grav = .12f; q.spin = 3; q.wind = .4f; } }
	if (luft && tempo > 21.f && !reduced) { greifT[2] += dt; if (greifT[2] > .10f) { greifT[2] = 0; for (const V3& a : k.spitze) { std::vector<V3> p; for (int i = 0; i < 5; ++i) p.push_back(a - s.l.v * (.026f * float(i))); Stroke& q = stroke(std::move(p), kUp, .022f, .32f, al(kSonne, .20f), .02f); q.k = Fx::Thread; q.hot = true; q.face = true; } } }
	const float nacht = 1 - g.sun(); lights.push_back({P + kUp * (luft ? -1.6f : 4.4f) + yawDir(s.l.yaw) * 1.5f, kSonne, 9.f, (.10f + .40f * nacht) * (.35f + .65f * s.glanz), false}); // nachts leuchtet er sich selbst den Weg
}
bool Vfx::greifEffect(const Game&, const GameEvent& e) {
	if (e.a.rfind("greif.", 0) != 0) return false; const V3 P = e.p;
	auto licht = [&](int n, float weit, float hoch) { for (int i = 0; i < n; ++i) { const float a = rng.range(0, kTau), r = rng.range(.3f, weit); Particle& q = add(Fx::Halo, P + V3{std::cos(a) * r, std::sin(a) * r, rng.range(.2f, 2.6f)}, V3{std::cos(a) * .5f, std::sin(a) * .5f, rng.range(.2f, hoch)}, rng.range(1.2f, 3.f), rng.range(.014f, .040f), i % 3 ? kSonne : kHellGold); q.drag = 1.1f; q.grav = -.25f; q.spin = 2; q.wind = .3f; } };
	if (e.a == "greif.zahm") { licht(90, 3.4f, 2.6f); for (int i = 0; i < 3; ++i) lring(P + kUp * (.12f + .5f * float(i)), kUp, .6f, 5.5f + 1.5f * float(i), .16f, 1.3f + .3f * float(i), al(kSonne, .55f)); } else if (e.a == "greif.trau") { licht(34, 1.6f, 1.1f); lring(P + kUp * .1f, kUp, .3f, 2.6f, .08f, 1.2f, al(kSonne, .45f)); }
	else if (e.a == "greif.scheu") { puffs(P, kUp * .6f, 14, 1.2f, .28f, 1.f, al(kStaub, .40f)); push = P; pushT = 0; for (int i = 0; i < 5; ++i) { Particle& q = add(Fx::Leaf, P + V3{rng.range(-1, 1), rng.range(-1, 1), 2.f}, V3{rng.range(-1, 1), rng.range(-1, 1), rng.range(.5f, 1.5f)}, 3.2f, .07f, kSonne); q.grav = .9f; q.spin = 2; q.drag = 1.6f; q.wind = .5f; } }
	else if (e.a == "greif.landet") { puffs(P, {}, int(10 + 14 * e.k), 1.2f, .30f, 1.f, al(kStaub, .36f)); push = P; pushT = 0; }
	return true;
}
} // namespace aether
