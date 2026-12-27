// Testkaempfer fuer Hueter: sieht nur, was auch ein Mensch sieht (Bodenzeichen, Geschosse, Abstand), und antwortet mit etwas Verzug.
#pragma once
#include "spiel.h"

namespace kampf {
inline bool nur(int i) { const char* h = std::getenv("HUETER"); return !h || !*h || std::string(h) == wardenDefs()[size_t(i)].id; } // HUETER=<id>: nur diesen einen pruefen
const V3 kFeld{-196.f, 44.f, 0}; // ebene Wiese am Westrand, genug Platz fuer eine Arena
struct Bot { float react = .18f /* so lange braucht er, um ein Zeichen zu sehen */, skill = 1 /* Anteil richtig beantworteter Zeichen */; bool fight = true; Rng rng{99}; std::map<int, bool> sees; int dashes = 0, jumps = 0; };
inline Game& arena(int who, int level, Arm a = Arm::Sword, int rank = 1, int plus = 3, float R = 0) {
	Game& g = fresh(); g.mod.rpg.grant(g, 0, level); g.f.set("p.a.klinge", 1); Pack& p = g.mod.tasche.grant(g, 0); Gear q; q.def = std::string("arm.") + armKey(a); q.level = level; q.plus = plus; q.rar = Rarity::Fine; p.on[0] = g.mod.tasche.put(g, 0, q); p.hand = 0;
	V3 c = kFeld; c.z = g.world.ground(c + V3{0, 0, 60}); V3 s = c + V3{9, 0, 0}; s.z = g.world.ground(s + V3{0, 0, 60}); tp(g, s, kPi); g.players[0].fight.light = g.maxLight(); g.mod.hueter.fights.clear(); g.mod.hueter.start(g, who, rank, c, R > 0 ? R : wardenKit(who)->arena); return g;
}
inline float bitten(const Game& g, const WKit& k, const WardenFight& w, V3 q, float ahead) { // wie viel Schaden droht an der Stelle q in den naechsten ahead Sekunden
	float n = 0; for (const WardenZone& z : w.zones) { const WHit& h = k.moves[z.mv].hits[z.hit]; if (h.form != WArea::Shot) q.z = z.p.z; /* Boden */ if (z.back || h.bite <= 0) { if (h.form == WArea::Strip && z.t < h.dur && zoneHits(k, z, q, .5f)) n += 1; continue; } if (z.mask & 1u) continue;
		if (h.form == WArea::Shot) { const V3 v = z.v; for (float s = 0; s < ahead; s += .06f) if (dist(z.p + v * (z.t < 0 ? std::max(0.f, s + z.t) : s), q + V3{0, 0, 1}) < h.r1 + .75f) { n += h.bite; break; } continue; }
		if (h.form == WArea::Wave || h.form == WArea::Ring) continue; if (z.t < -ahead) continue; if (zoneHits(k, z, q, .45f)) n += h.bite; if (h.flags & kWPull) { const float l = distXY(q, z.p); if (l < h.r1 + 1.5f) n += .3f; } } (void)g; return n;
}
inline void act(Bot& b, Game& g, int pl, WardenFight& w, float dt) {
	Player& P = g.players[size_t(pl)]; Mover& m = P.m; MoveInput in; const WKit& k = w.kit(); FightKeys keys; const V3 me = m.p; bool busy = false; for (const WardenZone& z : w.zones) if (!b.sees.count(z.id)) b.sees[z.id] = b.rng.f() < b.skill; if (w.zones.empty()) b.sees.clear();
	WardenFight seen = w; seen.zones.erase(std::remove_if(seen.zones.begin(), seen.zones.end(), [&](const WardenZone& z) { const WHit& h = k.moves[z.mv].hits[z.hit]; return !b.sees[z.id] || z.t + h.warn < b.react; }), seen.zones.end()); // zu frisch oder uebersehen
	for (const WardenZone& z : seen.zones) { const WHit& h = k.moves[z.mv].hits[z.hit]; if ((h.form == WArea::Wave || h.form == WArea::Ring) && !(z.mask & 1u)) { const float l = distXY(me, z.p), front = h.r0 + h.speed * std::max(z.t, 0.f), eta = h.form == WArea::Ring ? -z.t : (l - front) / h.speed + std::max(0.f, -z.t); if (l < h.r1 + 1 && eta > -.05f && eta < .24f && m.grounded()) { in.jump = true; in.jumpHeld = true; ++b.jumps; } if (eta < .5f) busy = true; } } if (!m.grounded()) in.jumpHeld = true;
	const float now = bitten(g, k, seen, me, .55f), soon = bitten(g, k, seen, me, 1.6f); if (soon > 0) { busy = true; float best = 1e9f; V3 dir; const bool late = now > 0; const bool hasDash = m.dashT >= .19f + .42f && m.stamina > .3f; const float reach = late && hasDash ? 5.f : 3.2f;
		for (int i = 0; i < 24; ++i) for (float s : {.6f, 1.f, 1.7f}) { const V3 d = yawDir(float(i) * kPi / 12), q = me + d * (reach * s); float c = bitten(g, k, seen, q, 1.6f) * 10 + s * .4f; if (distXY(q, w.home) > w.R) c += 6; if (distXY(q, w.p) < k.r + .6f) c += 4; for (float u : {.35f, .7f}) c += .4f * bitten(g, k, seen, me + d * (reach * s * u), .3f); if (c < best) { best = c; dir = d; } }
		in.wish = dir; in.sprint = true; float t = 1e9f; for (const WardenZone& z : seen.zones) if (k.moves[z.mv].hits[z.hit].bite > 0) { const WHit& h = k.moves[z.mv].hits[z.hit]; t = std::min(t, h.form == WArea::Shot && z.t > 0 ? dist(z.p, me) / h.speed : std::fabs(z.t)); } if (late && hasDash && t < .22f) { in.dash = true; ++b.dashes; } }
	const WSeal art = w.art(); if (w.warded() && art == WSeal::Parry) { const bool zu = P.fight.down <= 0 && std::any_of(seen.zones.begin(), seen.zones.end(), [&](const WardenZone& z) { const WHit& h = k.moves[z.mv].hits[z.hit]; return !z.by && !z.mask && h.bite > 0 && !(h.flags & (kWNoBlock | kWNoParry)) && z.t > -.12f && z.t < .1f && zoneHits(k, z, {me.x, me.y, h.form == WArea::Shot ? me.z : z.p.z}, .5f); }); if (zu) { keys.block = true; in.dash = in.jump = false; in.wish = {}; m.yaw = yawOf(flat(w.p - me)); busy = true; } }
	if (V3 hin; !busy && b.fight && w.warded() && art == WSeal::Own && k.weg && k.weg(g, w, hin)) { const V3 q = flat(hin - me); if (len(q) > .4f) { in.wish = norm(q); in.sprint = len(q) > 5; } } // eigene Regel: der Hueter sagt, wohin
	else if (!busy && b.fight && w.warded() && (art == WSeal::Stand || art == WSeal::Lure)) { const WAide* z = nullptr; for (const WAide& d : w.aides) if (d.st != WSt::Down && (!z || dist(d.p, me) < dist(z->p, me))) z = &d; if (z) { const V3 platz = art == WSeal::Stand ? z->p : z->p + norm(flat(me - z->p), {1, 0, 0}) * (k.aides[z->kind].r + .9f), q = flat(platz - me); if (len(q) > .4f) { in.wish = norm(q); in.sprint = len(q) > 5; } } }
	else if (!busy && b.fight) { V3 q = flat(w.p - me); float l = len(q) - k.r; const bool erst = w.guards() > 0; /* erst die Diener, der naechste zuerst */ if (w.warded() && art == WSeal::Back && dot(norm(q), yawDir(w.yaw)) < .3f) { const V3 r = norm(q * -1.f), hinten = yawDir(w.yaw) * -1.f; const float um = r.x * hinten.y - r.y * hinten.x; in.wish = norm(rot(qYaw(um > 0 ? .8f : -.8f), r) * (k.r + 1.6f) - r * (l + k.r)); in.sprint = true; q = {}; l = 99; } if (erst) { l = 1e9f; for (const WAide& d : w.aides) if (d.st != WSt::Down && (art != WSeal::Order || w.open(d))) if (const V3 e = flat(d.p - me); len(e) - k.aides[d.kind].r < l) { l = len(e) - k.aides[d.kind].r; q = e; } } if (erst || w.hittable()) { if (l > 90) {} else if (l > 1.9f) { in.wish = norm(q); in.sprint = l > 5; } else { P.aim = norm(q); m.yaw = yawOf(q); keys.light = !P.fight.busy(); } } else if (l < 4) in.wish = -norm(q); }
	in.look = P.aim = norm(w.p + V3{0, 0, 1.4f} - me - V3{0, 0, 1.4f}); P.eye = me + V3{0, 0, 1.6f}; P.in = in; g.fightKeys(pl, keys, dt); (void)keys;
}
inline void loese(Game& g, int who) { // hebt den Schutz so auf, wie es die Art verlangt, ohne Kampf
	Wardens& H = g.mod.hueter; for (int c = 0; c < 4000 && H.find(who) && H.find(who)->warded(); ++c) { WardenFight& w = *H.find(who); const WKit& k = w.kit(); w.rest = 99; if (w.st == WSt::Idle) w.t = 0; g.players[0].fight.light = g.maxLight(); g.players[0].fight.safe = 1e9f; WAide* a = nullptr; for (WAide& o : w.aides) if (!a && o.st != WSt::Down && !(o.st == WSt::Wake && o.t < kAideWake) && (w.art() == WSeal::Lure || w.art() == WSeal::Stand || w.open(o))) a = &o; const V3 v{1, 0, 0};
		switch (w.art()) {
		case WSeal::Stand: if (a) tp(g, a->p + V3{0, 0, .1f}, 0); break;
		case WSeal::Lure: if (a) { for (size_t m = 0; m < k.moves.size(); ++m) for (size_t h = 0; h < k.moves[m].hits.size(); ++h) if (const WHit& x = k.moves[m].hits[h]; !(k.moves[m].tags & kWAide) && x.form == WArea::Disc && x.bite > 0 && w.zones.empty() && w.ruhe > 1.2f) { WardenZone z; z.mv = uint8_t(m); z.hit = uint8_t(h); z.p = a->p; z.t = .001f; z.own = false; w.zones.push_back(z); } } break;
		case WSeal::Parry: if (w.st == WSt::Idle && w.ruhe > .4f) H.crack(g, w, 0, w.p, v); break;
		case WSeal::Back: H.hurt(g, w, 0, 1, 1, w.p - yawDir(w.yaw) * k.r, yawDir(w.yaw)); break;
		case WSeal::Gap: if (w.st == WSt::Idle) { int mv = 0; for (size_t m = 0; m < k.moves.size(); ++m) if (k.moves[m].tags & kWGap) mv = int(m); H.act(g, w, mv, k.moves[size_t(mv)].windup + k.moves[size_t(mv)].active + .01f); } H.hurt(g, w, 0, 1, 1, w.p, v); break;
		case WSeal::Own: H.crack(g, w, 0, w.p, v); break;
		default: if (a) H.hurtAide(g, w, *a, 0, 999, 2, a->p, v); break; }
		if (H.find(who)->warded()) g.tick(1 / 30.f); }
}
struct Verlauf { bool won = false, lost = false; float t = 0; float light = 0; int bites = 0; std::map<std::string, int> moves; };
inline Verlauf spiele(Game& g, Bot b, int who, float lim, int pl = 0) { // ein ganzer Kampf
	Verlauf v; WardenFight last; const float dt = 1 / 60.f; for (; v.t < lim; v.t += dt) { WardenFight* w = g.mod.hueter.find(who); if (!w) { printf("    weg nach %.1f s: Spieler %.1f m von der Mitte (Arena %.0f), Hoehe %.1f, Boss %.1f m\n", double(v.t), double(distXY(g.players[size_t(pl)].m.p, last.home)), double(last.R), double(g.players[size_t(pl)].m.p.z - last.home.z), double(distXY(last.p, last.home))); break; } last = *w; if (w->st == WSt::Down) { v.won = true; break; } if (g.players[size_t(pl)].fight.down > 0) { v.lost = true; break; } act(b, g, pl, *w, dt); g.players[size_t(pl)].m.events.clear(); g.events.clear(); g.tick(dt); for (const GameEvent& e : g.events) { if (e.a == "hueter.zug") ++v.moves[e.b]; if (e.a == "getroffen") ++v.bites; } }
	if (const WardenFight* w = g.mod.hueter.find(who)) v.light = w->share(); return v;
}
} // namespace kampf
