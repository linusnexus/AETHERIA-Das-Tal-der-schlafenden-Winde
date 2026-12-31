#include "Aether/Game.h"
#include "Aether/Schein.h"
#include "Aether/Layout.h"

namespace aether {
using namespace layout;

const PowerDef& powerDef(Power p) {
	static const PowerDef d[size_t(Power::Count)] = {
		{Power::Wind, "wind", "Windtritt", "In der Luft: Springen. Am Boden: Stoss in Blickrichtung.", "", 10, .05f, .12f, .25f, false, .05f, hex(0xbff3ea)},
		{Power::Water, "wasser", "Wasserlenkung", "Halten: Wasser aus der Nähe heben und lenken. Loslassen: fallen lassen.", "", 18, .28f, 0, .45f, true, .04f, hex(0x7fd0e6)},
		{Power::Root, "wurzel", "Wurzelruf", "Brücke über eine Schlucht oder Kletterpflanze an einer Wand.", "Nordkanzel", 26, .55f, .5f, .5f, false, .22f, hex(0xa9c46a)},
		{Power::Frost, "frost", "Frostpfad", "Halten und laufen: Wasser gefriert unter deinen Füssen.", "Gipfel des Gletscherhorns", 14, .12f, 0, .3f, true, .03f, hex(0xcfe9ff)},
		{Power::Thread, "faden", "Lichtfaden", "An einen Anker schiessen und schwingen, Springen löst. Schwebende Fracht kommt zu dir.", "Galerie nach dem ersten Läuten", 40, .1f, 0, .2f, false, .08f, hex(0xffd873)},
		{Power::Stone, "stein", "Steinhub", "Eine Felsplatte als Stufe heben. Erneut wirken: senken.", "Südkanzel", 14, .5f, 1.4f, .4f, false, .2f, hex(0xd9a24a)},
		{Power::Ember, "glut", "Glutfalter", "Lichtwesen rufen. Auf eine Laterne zielen: anzünden.", "Quellgrotte", 16, .5f, .2f, .4f, false, .08f, hex(0xff9a4d)},
		{Power::Echo, "echo", "Echoblick", "Ein Ton, der Verborgenes und den nächsten Schritt zeigt.", "Kammer der Glöcknerin", 60, .35f, .2f, .5f, false, .06f, hex(0xb79af0)},
	};
	return d[size_t(p) % size_t(Power::Count)];
}
bool Game::hasPower(int pl, Power p) const { return p == Power::Wind || p == Power::Water || (pl >= 0 && pl < int(players.size()) && f.has("p." + players[size_t(pl)].id + ".kraft." + powerDef(p).key)); }
void Game::learn(int pl, Power p) { if (hasPower(pl, p)) return; f.set("p." + players[size_t(pl)].id + ".kraft." + powerDef(p).key, 1); players[size_t(pl)].cast.sel = p; emit(EvKind::Step, pl, players[size_t(pl)].m.p, std::string("Neue Kraft: ") + powerDef(p).name, powerDef(p).hint); emit(EvKind::Effect, -1, players[size_t(pl)].m.center(), std::string("lernen.") + powerDef(p).key); }

// Naechste Wasserquelle: offenes Wasser, laufende Rinne oder Regenpfuetze. k = Ergiebigkeit
static bool findSource(const Game& g, V3 p, V3& out, float& k) {
	float bd = 9.f; bool ok = false; auto take = [&](V3 q, float yield) { const float d = dist(q, p); if (d < bd && !g.world.col.ray(p + V3{0, 0, 1.f}, q + V3{0, 0, .2f} - (p + V3{0, 0, 1.f}), std::max(0.f, d - .6f)).hit) { bd = d; out = q; k = yield; ok = true; } };
	for (float r : {.6f, 2.f, 3.5f, 5.f, 7.f}) for (int i = 0; i < 12; ++i) { const V3 q = p + yawDir(kTau * float(i) / 12) * r; for (float dz : {.1f, -1.2f, -2.6f}) { const WaterHit w = g.world.waterAt({q.x, q.y, q.z + dz}); if (w.z > -1e8f && w.z < p.z + 1.6f && (realmAt(p) != Realm::Valley || Terrain::inVolume(q.x, q.y) || w.z > g.world.terrain.height(q.x, q.y))) { take({q.x, q.y, w.z}, 1.f); break; } } }
	const auto& c = g.world.canal; for (size_t i = 0; i < c.size(); ++i) { const float l = g.water.lvl[std::min(g.water.lvl.size() - 1, size_t(g.water.s[i] / g.water.s.back() * float(g.water.lvl.size())))]; if (l > .2f) take(c[i].p, .6f * l); }
	if (!ok && g.rain > .3f && g.world.shelter(p) < .5f) { out = p + V3{.8f, .3f, 0}; k = .35f * g.rain; ok = true; } return ok;
}

void waterStream(CastState& c, const Mover& m, bool ok) {
	const V3 hand = m.p + V3{0, 0, 1.5f} + yawDir(m.yaw) * .55f; const float lift = 1.2f + dist(hand, c.target) * .16f; const V3 mid = (hand + c.target) * .5f + V3{0, 0, lift}; for (int i = 0; i < 14; ++i) { const float t = float(i) / 13.f; if (t < .42f) { const float u = t / .42f; const V3 a = ok ? c.source : hand; const V3 b = (a + hand) * .5f + V3{0, 0, .5f} - yawDir(m.yaw) * .2f; c.stream[i] = mix(mix(a, b, u), mix(b, hand, u), u); } else { const float u = (t - .42f) / .58f; c.stream[i] = mix(mix(hand, mid, u), mix(mid, c.target, u), u); } }
}
RayHit Game::aimRay(V3 o, V3 d, float maxT) const {
	float s = 0; for (int i = 0; i < 6; ++i) { RayHit h = world.col.ray(o + d * s, d, maxT - s); if (!h.hit) return h; h.t += s; if (h.flags != kTriThin) return h; s = h.t + .03f; if (s >= maxT) break; } return {};
}
static bool loose(const RayHit& h) { return (h.flags & kTriMoving) || (h.flags & (kTriThin | kTriNoClimb)) == (kTriThin | kTriNoClimb); } // Fahrzeug, Eis, Tuer, Fenster, Band: haelt keine Wurzel
// Ranke an einer Wand: rueckt so weit von der Wand ab, dass Dachvorspruenge und Balkone frei bleiben, und endet an der obersten Kante
static bool vine(const World& w, V3 at, V3 n, Root& r) {
	const V3 o = norm(flat(n)); auto up = [&](V3 p, float L) { const RayHit h = w.col.ray(p, {0, 0, 1}, L); return h.hit ? h.p.z : 1e9f; };
	for (int k = 0; k < 6; ++k) {
		const float u = k == 5 ? .16f : .16f + .34f * float(k); const V3 q = at + o * u; const RayHit g = w.col.ray(q + V3{0, 0, .05f}, {0, 0, -1}, 30); const float z0 = g.hit ? g.p.z : q.z - 6; float top = at.z, near = 1e9f; const V3 s = q + o * .6f;
		for (float z = std::max(at.z - .2f, z0 + .5f); z < z0 + 14.f; z += .2f) { const RayHit h = w.col.ray({s.x, s.y, z}, -o, .6f + u + .9f); if (!h.hit) break; if (h.t < near + .3f) top = z; near = std::min(near, h.t); }
		const float roof = std::min(up({s.x - o.x * .18f, s.y - o.y * .18f, z0 + .5f}, 18), k ? up({q.x, q.y, z0 + .5f}, 18) : 1e9f); if (roof < top + 1.9f) { if (k < 5) continue; top = roof - 1.95f; }
		if (top - z0 < 1.2f) { if (k < 5) continue; return false; } r.a = {q.x, q.y, z0}; r.b = {q.x, q.y, top + .25f}; r.n = o; return true;
	}
	return false;
}
// Anker an Gondel, Schlitten oder Band wandert mit; verschwindet er, loest sich der Faden
void Game::hookTick() {
	for (Player& p : players) if (p.used && p.cast.swinging && p.cast.hook >= 0) { CastState& c = p.cast; if (c.hook >= 3) { if (!bandCarries(c.hook - 3)) { p.m.release(); c.swinging = false; c.hook = -1; } continue; }
		const bool there = c.hook == 2 ? band.route >= 0 && bandCarries(band.route) : f.has(c.hook ? "a.gondel2" : "a.gondel"); if (!there) { p.m.release(); c.swinging = false; c.hook = -1; continue; } c.anchor = p.m.swingAnchor = (c.hook == 2 ? sledPose() : gondolaPose(c.hook)).at(c.hookAt); }
}
void Game::castInput(int pl, bool down, bool held, float dt) {
	Player& P = players[size_t(pl)]; if (P.m.mode == Move::Ride) down = held = false; /* beide Haende im Gefieder */ CastState& c = P.cast; Mover& m = P.m; const PowerDef& sel = powerDef(c.sel); c.t += dt; const MoveEnv ev = env(); (void)ev;
	RayHit hit; const float reach = powerDef(c.st == Cast::Idle ? c.sel : c.cur).range; const V3 chest = m.p + V3{0, 0, 1.35f};
	{ const V3 d = norm(P.aim); const float back = std::max(0.f, dot(chest - P.eye, d)); const RayHit h = aimRay(P.eye + d * back, d, reach + 6.f); hit = h; c.valid = h.hit && dist(h.p, chest) < reach + 1.f; c.target = h.hit ? h.p : P.eye + d * (back + reach); c.tn = h.hit ? h.n : V3{0, 0, 1}; if (!c.valid) c.target = chest + clampLen(c.target - chest, reach); }
	auto deny = [&](const char* w) { c.why = w; emit(EvKind::Toast, pl, c.target, w); c.st = Cast::Idle; }; auto to = [&](Cast s) { c.st = s; c.t = 0; }; auto fx = [&](const char* n, V3 p, V3 d = {}, float k = 1) { emit(EvKind::Effect, -1, p, n, P.id, k, d); };
	if (m.mode != Move::Swing) c.swinging = false; c.streamOn = false;
	if (down && c.st == Cast::Idle) {
		if (c.swinging) { m.release(); c.swinging = false; return; }
		if (parcel.who == pl) { parcelDrop(""); if (c.sel == Power::Thread) return; } // beide Haende sind am Faden
		if (!hasPower(pl, c.sel)) { deny((std::string("Noch nicht gelernt. Hinweis: ") + sel.learn).c_str()); return; }
		if (m.stamina < sel.stamina * .5f) { deny("Du musst kurz Atem holen."); return; }
		c.cur = c.sel; to(Cast::Windup); m.stamina = std::max(0.f, m.stamina - sel.stamina); c.water = 0; c.lastFrost = {1e9f, 0, 0}; emit(EvKind::Sound, -1, chest, std::string("kraft.") + sel.key + ".an");
	}
	if (c.st == Cast::Idle) return; const PowerDef& D = powerDef(c.cur);
	if (c.st == Cast::Recover) { if (c.t > D.recover) c.st = Cast::Idle; return; }
	if (c.st == Cast::Windup) {
		if (D.hold && !held && c.cur != Power::Water) { to(Cast::Recover); return; } if (c.t < D.windup) return; to(Cast::Active);
		switch (c.cur) { // einmalige Ausloesung
		case Power::Wind: { const V3 d = norm(flat(P.aim), yawDir(m.yaw)); fx("boe", chest, d); emit(EvKind::Sound, -1, chest, "kraft.wind"); craftWind(chest, d); mobWind(pl, chest, d); if (distXY(m.p, kStore) < 12 || (f.has("a.windrad") && dist(chest + d * 6.f, kStore + V3{0, 0, 8}) < 9)) windmillV += 4.f; if (dist(m.p + d * 3.f, kWheel) < 4) water.omega = std::min(1.2f, water.omega + .35f); wets.erase(std::remove_if(wets.begin(), wets.end(), [&](const Wet& w) { return dist(w.p, m.p + d * 3.f) < 4; }), wets.end()); for (Moths& q : moths) if (q.player < 0 && q.lamp.empty() && dist(q.home, m.p) < 8) q.home += d * 5.f; break; }
		case Power::Root: { if (!m.grounded()) { deny("Dafür brauchst du festen Boden."); return; } if (!c.valid) { deny("Zu weit entfernt. Ziele auf festen Grund."); return; } if (c.tn.z > .45f && craftRoot(c.target)) break;
			if (loose(hit)) { deny("Daran halten sich keine Wurzeln. Ziele auf Fels, Erde oder eine feste Wand."); return; } { const RayHit g = world.col.ray(m.p + V3{0, 0, .5f}, {0, 0, -1}, 1.2f); if (g.hit && loose(g)) { deny("Dafür brauchst du festen Boden."); return; } }
			const bool wall = c.tn.z < .45f; Root r; r.n = c.tn; if (wall) { if (!vine(world, c.target, c.tn, r)) { deny("Hier ist kein Platz für eine Ranke."); return; } }
			else { r.a = m.p + yawDir(yawOf(c.target - m.p)) * .45f; { const RayHit g = world.col.ray(r.a + V3{0, 0, .6f}, {0, 0, -1}, 1.8f); if (g.hit) r.a.z = g.p.z; } r.b = c.target; const float L = dist(r.a, r.b); if (L < 2.5f) { deny("Zu nah. Die Wurzeln brauchen Spannweite."); return; } if (std::fabs(r.b.z - r.a.z) > L * .62f) { deny("Zu steil für eine Brücke. Ziele auf eine Wand für eine Kletterpflanze."); return; } }
			while (roots.size() >= 6) roots.erase(roots.begin()); roots.push_back(r); boxesDirty = true; ++buildRev; fx("wurzel", r.a, r.b - r.a); emit(EvKind::Sound, -1, r.a, "kraft.wurzel"); break; }
		case Power::Thread: { if (parcelAim(pl)) { if (parcel.who >= 0) { deny("Da zieht schon jemand."); return; } parcel.who = pl; parcel.t = parcel.block = 0; parcel.loose = false; fx("faden", parcel.p, norm(chest - parcel.p)); emit(EvKind::Sound, -1, parcel.p, "kraft.faden"); emit(EvKind::Sound, -1, parcel.p, "paket.zug"); break; } // Leichtes kommt zu dir, an Festem schwingst du
			if (!c.valid || c.target.z < m.p.z + 2.2f) { deny(c.valid ? "Der Anker muss über dir liegen." : "Kein Anker in Reichweite."); return; } if (hit.flags & kTriFahrt) { deny("Am Himmelswal hält kein Faden."); return; } c.hook = -1; if (hit.flags & kTriMoving) { for (int i = 0; i < (f.has("a.gondel2") ? 2 : f.has("a.gondel") ? 1 : 0); ++i) { const V3 l = gondolaPose(i).toLocal(c.target); if (std::fabs(l.x) < 1.6f && std::fabs(l.y) < 1.1f && l.z > -.3f && l.z < 2) { c.hook = i; c.hookAt = l; } } if (c.hook < 0 && band.route >= 0) { const V3 l = sledPose().toLocal(c.target); if (std::fabs(l.x) < 1.4f && std::fabs(l.y) < .8f && l.z > -.2f && l.z < 1.4f) { c.hook = 2; c.hookAt = l; } } } else if (Mat(hit.mat) == Mat::Glow) for (int r : {bandRoute(), bandOld()}) if (c.hook < 0 && bandCarries(r) && bandPath(r).near(c.target).d < 3) c.hook = 3 + r;
			c.anchor = c.target; m.swing(c.anchor); c.swinging = true; fx("faden", c.anchor, c.tn); emit(EvKind::Sound, -1, c.anchor, "kraft.faden"); break; }
		case Power::Stone: { if (const int a = aditStone(chest, c.target, P.aim)) { if (a == 2) deny("Die Platte trägt. Lass sie oben."); break; }
			for (size_t i = 0; i < stones.size(); ++i) if (dist(stones[i].p + V3{0, 0, stones[i].h}, c.target) < 1.6f || distXY(stones[i].p, c.target) < .9f) { stones[i].top = stones[i].top > 0 ? 0.f : 2.2f; stones[i].t = 0; fx("stein", stones[i].p, {0, 0, 1}); emit(EvKind::Sound, -1, stones[i].p, "kraft.stein"); return; }
			if (!c.valid || c.tn.z < .75f) { deny("Der Stein braucht ebenen Boden."); return; } { const Mat q = Mat(hit.mat); const bool rock = !(hit.flags & kTriMoving) && (q == Mat::Terrain || q == Mat::Rock || (q == Mat::Stone && std::fabs(c.target.z - world.terrain.height(c.target.x, c.target.y)) < .45f)); if (!rock) { deny("Hier liegt kein Fels darunter. Ziele auf Wiese, Weg oder Fels."); return; } } if (world.col.ray(c.target + V3{0, 0, .1f}, {0, 0, 1}, 4.4f).hit) { deny("Darüber ist nicht genug Platz."); return; }
			auto near = [&](V3 q) { const float d = distXY(q, c.target); return std::fabs(q.z - c.target.z) < 2.5f && d > .55f && d < 1.45f; }; for (const Player& q : players) if (q.used && near(q.m.p)) { deny("Zu nah: Jemand würde eingeklemmt."); return; } for (const Npc& q : npcs) if (npcHere(q) && (near(q.m.p) || (distXY(q.m.p, c.target) < 1.45f && std::fabs(q.m.p.z - c.target.z) < 4))) { deny("Zu nah: Jemand würde eingeklemmt."); return; }
			while (stones.size() >= 6) stones.erase(stones.begin()); StoneUp s; s.p = c.target; s.yaw = m.yaw; stones.push_back(s); boxesDirty = true; fx("stein", s.p, {0, 0, 1}); emit(EvKind::Sound, -1, s.p, "kraft.stein"); break; }
		case Power::Ember: { int li = -1; float bd = 1e9f; { const V3 d = norm(P.aim), o = P.eye + d * std::max(0.f, dot(chest - P.eye, d)); { const V3 v = kKilnMouth - o; const float t = dot(v, d); if (t > .1f && t < reach + 1 && len(v - d * t) < .5f && (!kilnHot(f) || t < 4) && !world.col.ray(o, norm(v), std::max(0.f, len(v) - .7f), true).hit) { fx("glut", chest, kKilnMouth - chest); lightKiln(pl); break; } } for (size_t i = 0; i < world.lights.size(); ++i) { if (nurSchein(world.lights[i])) continue; const V3 v = world.lights[i].p - o; const float t = dot(v, d), off = len(v - d * t); if (t < .1f || t > reach + 1 || off > .4f + .06f * t || off / (1 + t) > bd) continue; const float L = len(v); if (world.col.ray(o, v * (1 / L), std::max(0.f, L - .6f), true).hit) continue; bd = off / (1 + t); li = int(i); } } /* Laterne nahe am Zielstrahl, nicht verdeckt */ Moths q; q.home = chest; q.player = pl; if (li >= 0) { bool off = false; for (size_t i = 0; i < moths.size(); ++i) if (!moths[i].lamp.empty() && dist(moths[i].home, world.lights[size_t(li)].p) < .3f) { moths.erase(moths.begin() + std::ptrdiff_t(i)); off = true; break; } if (off) { f.set("licht." + std::to_string(li), 0); fx("glut", world.lights[size_t(li)].p, chest - world.lights[size_t(li)].p); emit(EvKind::Toast, pl, chest, "Die Falter verlassen die Laterne."); break; }
				int n = 0; for (const Moths& o : moths) n += !o.lamp.empty(); if (n >= 32) for (size_t i = 0; i < moths.size(); ++i) if (!moths[i].lamp.empty()) { f.set("licht." + moths[i].lamp, 0); moths.erase(moths.begin() + std::ptrdiff_t(i)); break; }
				q.lamp = std::to_string(li); q.player = -1; f.set("licht." + q.lamp, 1); q.home = world.lights[size_t(li)].p; } else { for (const Moths& o : moths) if (o.player == pl) { li = -2; break; } if (li == -2) { moths.erase(std::remove_if(moths.begin(), moths.end(), [&](const Moths& o) { return o.player == pl; }), moths.end()); emit(EvKind::Toast, pl, chest, "Die Falter kehren zurück in deine Hände."); break; } } moths.push_back(q); fx("glut", chest, q.home - chest); emit(EvKind::Sound, -1, chest, "kraft.glut"); break; }
		case Power::Echo: { echoes.push_back({m.p, 0}); fx("echo", m.p); emit(EvKind::Sound, -1, chest, "kraft.echo"); if (aditEcho(pl, m.p) || storyEcho(pl, m.p)) break; const QuestStep q = questStep(f, m.p); const V3 d = q.target - m.p; static const char* dir[8] = {"Osten", "Nordosten", "Norden", "Nordwesten", "Westen", "Südwesten", "Süden", "Südosten"}; const int k = int(std::floor((yawOf(d) + kPi / 8 + kTau) / (kPi / 4))) % 8; const float dz = d.z; emit(EvKind::Toast, pl, q.target, std::string("Das Echo antwortet aus ") + dir[k] + ", " + std::to_string(int(len(d))) + " m" + (dz > 6 ? ", weiter oben." : dz < -6 ? ", weiter unten." : ".")); break; }
		default: break;
		}
		return;
	}
	// ---------------------------------------------------------------- gehaltene Wirkung
	if (c.cur == Power::Water) {
		float y = 0; V3 src; const bool ok = findSource(*this, m.p, src, y); if (ok) c.source = c.water <= 0 ? src : damp(c.source, src, 6, dt);
		if (!ok && c.water <= .02f) { deny("Kein Wasser in Reichweite. Bach, Rinne oder Regen genügen."); return; }
		if (!held) { if (c.water > .15f) { fx("platsch", c.target, c.tn, c.water); emit(EvKind::Sound, -1, c.target, "platsch"); wets.push_back({c.target, .8f + c.water, 1}); const V3 foot = m.p + yawDir(m.yaw) * .7f; for (int i = 0; i < 10; ++i) { const float u = float(i) / 9.f; V3 q = mix(foot, c.target, u); q.z += std::sin(u * kPi) * dist(foot, c.target) * .05f + .04f; c.arc[i] = q; } c.arcTime = time; } to(Cast::Recover); return; }
		c.water = sat(c.water + dt * (ok ? 1.15f * y : 0.f) - dt * (c.t > .5f ? .22f : 0.f)); c.streamOn = true; m.stamina = std::max(0.f, m.stamina - dt * .015f);
		waterStream(c, m, ok);
		if (c.t > .35f && c.water > .1f) { // Wirkung am Ziel
			const float q = dt * c.water; if (dist(c.target, kGateMid) < 2.1f) { const float o = f.get("schuetz"), n = sat(o + q * .55f); f.set("schuetz", n); f.set("schuetz.gedreht", 1); f.set("schuetz.magie", 1); if (n >= 1 && o < 1) emit(EvKind::Step, -1, kSluice, "Das Wasser drückt das Schütz auf", "Der rote Schwimmer zeigt dir, wohin es fliesst."); }
			if (dist(c.target, kWheel) < 3.2f) water.omega = std::min(1.3f, water.omega + q * .8f); if (distXY(c.target, kField) < 6) f.set("feld", sat(f.get("feld") + q * .09f)); craftWater(c.target, q); mobWater(pl, c.target, q);
			bool merged = false; for (Wet& w : wets) if (dist(w.p, c.target) < w.r + .4f) { w.k = 1; w.r = std::min(3.f, w.r + q * .5f); merged = true; break; } if (!merged && c.valid) wets.push_back({c.target, .7f, 1}); if (wets.size() > 24) wets.erase(wets.begin());
		}
	} else if (c.cur == Power::Frost) {
		if (!held || m.stamina <= .01f) { to(Cast::Recover); return; } m.stamina = std::max(0.f, m.stamina - dt * .05f);
		const V3 dir = norm(flat(m.v), yawDir(m.yaw)); auto put = [&](V3 p, Quat q, float r) { for (Ice& i : ice) if (dist(i.p, p) < r * .55f) { if (i.life < 3 && !i.cracked) i.life = 6; return; } if (ice.size() > 90) ice.erase(ice.begin()); Ice i; i.p = p; i.q = q; i.r = r; ice.push_back(i); boxesDirty = true; fx("frost", p, dir, r); if (dist(p, c.lastFrost) > 1.4f) { emit(EvKind::Sound, -1, p, "kraft.frost"); c.lastFrost = p; } };
		for (float a : {.2f, 1.1f, 2.f, 2.9f}) { const V3 q = m.p + dir * a; const WaterHit w = world.waterAt(q - V3{0, 0, .25f}); if (w.z > -1e8f && std::fabs(w.z - m.p.z) < (m.mode == Move::Swim ? 1.7f : .75f) && (realmAt(q) != Realm::Valley || Terrain::inVolume(q.x, q.y) || world.terrain.height(q.x, q.y) < w.z - .05f)) put({q.x, q.y, w.z + .03f}, qYaw(yawOf(dir)), 1.f); }
		if (dist(chest, kTrough) < 4) craftFrost(c.target); mobFrost(c.target); if (c.valid) aditFrost(chest, c.target, dt);
		// Kombination: nasse Flaechen gefrieren, ein eben gelenkter Wasserbogen wird zur Rampe
		for (Wet& w : wets) if (dist(w.p, c.target) < w.r + 1.f && w.k > .2f) { w.k = .19f; fx("frost", w.p, dir, w.r); }
		if (time - c.arcTime < 6) { const float L = dist(c.arc[0], c.arc[9]); const int n = std::max(3, int(L / 1.15f)); if (L > 2.f && std::fabs(c.arc[9].z - c.arc[0].z) < L * .75f) for (int i = 0; i <= n; ++i) { const float u = float(i) / float(n) * 8.99f; const int k = int(u); const V3 q = mix(c.arc[k], c.arc[k + 1], u - float(k)); const Quat o = lookQuat(c.arc[k + 1] - c.arc[k]); Ice x; x.p = q; x.q = o; x.r = 1.f; x.life = 16; if (ice.size() < 90) ice.push_back(x); fx("frost", q, c.arc[k + 1] - c.arc[k], 1.f); } boxesDirty = true; c.arcTime = -99; emit(EvKind::Sound, -1, c.arc[5], "kraft.frost"); }
	} else { if (c.cur == Power::Thread) { if (!c.swinging) to(Cast::Recover); else { c.rope = dist(c.anchor, m.hand()) / std::max(.1f, m.swingRope); if (down) { m.release(); c.swinging = false; to(Cast::Recover); } } } else if (c.t > D.active) to(Cast::Recover); }
}

void Game::tickPowers(float dt) {
	bool rm = false; for (Root& r : roots) { const float o = r.t; r.t += dt; if (o <= 2.2f && r.t > 2.2f) { boxesDirty = true; emit(EvKind::Sound, -1, r.b, "wurzel.fest"); } }
	for (Ice& i : ice) { i.age += dt; i.life -= dt * (1.f + .5f * sun()); if (i.life < 3 && !i.cracked) { i.cracked = true; emit(EvKind::Sound, -1, i.p, "eis.knack"); } if (i.life <= 0) rm = true; } if (rm) { ice.erase(std::remove_if(ice.begin(), ice.end(), [](const Ice& i) { return i.life <= 0; }), ice.end()); boxesDirty = true; }
	for (StoneUp& s : stones) { s.t += dt; const float o = s.h; s.h = s.h < s.top ? std::min(s.top, s.h + dt * 1.7f * smooth(.0f, .35f, s.t)) : std::max(s.top, s.h - dt * 1.4f); if (o != s.h) boxesDirty = true; } stones.erase(std::remove_if(stones.begin(), stones.end(), [](const StoneUp& s) { return s.top <= 0 && s.h <= 0; }), stones.end());
	for (Wet& w : wets) w.k -= dt * (.02f + .02f * sun()) * (rain > .3f ? 0.f : 1.f); wets.erase(std::remove_if(wets.begin(), wets.end(), [](const Wet& w) { return w.k <= 0; }), wets.end());
	for (Moths& q : moths) { q.t += dt; if (q.player >= 0 && q.player < int(players.size())) q.home = damp(q.home, players[size_t(q.player)].m.p + V3{0, 0, 2.f}, 2.2f, dt); }
	for (Echo& e : echoes) e.t += dt; echoes.erase(std::remove_if(echoes.begin(), echoes.end(), [](const Echo& e) { return e.t > 12; }), echoes.end());
}

} // namespace aether
