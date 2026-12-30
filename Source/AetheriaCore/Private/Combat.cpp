#include "Aether/Fern.h"
#include "Aether/Game.h"
#include "Aether/Items.h"
#include "Aether/Layout.h"
#include "Aether/Nightfolk.h"
#include "Aether/Outer.h"
#include "Aether/Outland.h"
#include "Aether/Quest.h"
#include "Aether/Region.h"

namespace aether {
using namespace layout;

// Eine Klinge aus der Zimmerei, dazu Fertigkeiten, die alle auf denselben zwei Dingen beruhen: Schwung und Licht.
const StrikeDef& strikeDef(Strike s) {
	if (int(s) >= kBlowBase) return blowDef(s); static const StrikeDef d[] = {
		{"", "", 0, 0, 0, 0, 0, 0, 0, 0},
		{"hieb1", "Erster Hieb", .09f, .11f, .24f, 2.3f, 1.35f, 1, 3.5f, 1.5f, Reach::Sweep, 1, 0, .045f},
		{"hieb2", "Rückhand", .08f, .11f, .24f, 2.3f, 1.35f, 1, 3.5f, 1.5f, Reach::Sweep, 1, 0, .045f},
		{"hieb3", "Bergschlag", .17f, .13f, .36f, 2.7f, 1.6f, 2, 7.f, 1.9f, Reach::Sweep, 1, 0, .07f, 1, .085f},
		{"stich", "Lichtstich", .03f, .15f, .27f, 3.1f, .6f, 2, 5.f, 3.8f, Reach::Rush, 1, 0, .05f},
		{"wirbel", "Sonnenwirbel", .10f, .46f, .30f, 3.1f, kPi, 1.5f, 5.f, 0, Reach::Sweep, 2, 0, .12f, 1, .03f},
		{"sturz", "Sturzklinge", .15f, .30f, .44f, 3.6f, kPi, 3, 8.f, 0, Reach::Drop, 1, 0, .10f, 1, .085f},
		{"welle", "Lichtwelle", .24f, .10f, .38f, 2.6f, 1.3f, 2, 6.f, 0}};
	return d[size_t(s)];
}
const MobDef& mobDef(MobKind k) {
	static const MobDef d[] = {
		{"russling", "Russling", 3, .34f, .72f, 4.6f, 17, 3.4f, .46f, .55f, .95f, 1, MobWay::Hop},
		{"falter", "Dunkelfalter", 4, .5f, .8f, 5.2f, 21, 9.f, .58f, .75f, 1.25f, 1, MobWay::Fly},
		{"mahr", "Steinmahr", 16, .78f, 2.5f, 1.9f, 19, 2.9f, .95f, .22f, 1.5f, 2, MobWay::Heavy},
		{"schatten", "Schattenbild", 3, .36f, 1.75f, 5.4f, 60, 2.7f, .50f, .24f, .9f, 1, MobWay::Dash}, // Nyxars Abbild einer Figur
		// Nachtwesen der Gebiete, Reihenfolge wie MobKind. Leben in Hieben und Biss in Lichtern bei gleicher Stufe; beides waechst mit der Stufe (mobFull, mobBite)
		{"greifer", "Nebelgreifer", 4, .50f, 1.5f, 4.4f, 18, 2.8f, .55f, .26f, 1.0f, 1, MobWay::Dash},
		{"irrschein", "Irrschein", 3, .42f, .90f, 4.8f, 20, 8.5f, .62f, .75f, 1.3f, 1, MobWay::Fly},
		{"schlurfer", "Tangschlurfer", 13, .70f, 2.3f, 2.0f, 18, 2.9f, 1.0f, .22f, 1.5f, 2, MobWay::Heavy},
		{"gischt", "Gischtspeier", 5, .50f, 1.5f, 1.6f, 22, 11.f, .80f, .90f, 1.3f, 1.2f, MobWay::Spit},
		{"halm", "Halmspringer", 3.5f, .38f, 1.2f, 5.0f, 18, 3.6f, .44f, .55f, .9f, 1, MobWay::Hop},
		{"sichel", "Windsichel", 4, .50f, .80f, 5.8f, 22, 9.5f, .52f, .75f, 1.15f, 1.2f, MobWay::Fly},
		{"dorn", "Hagezecke", 5, .55f, .85f, 4.2f, 18, 2.8f, .52f, .26f, 1.0f, 1.2f, MobWay::Dash},
		{"ranke", "Rosenstelzer", 6, .50f, 1.7f, 1.4f, 22, 11.f, .78f, .90f, 1.3f, 1.3f, MobWay::Spit},
		{"scherbe", "Scherbenläufer", 5, .42f, 1.8f, 5.2f, 20, 2.8f, .48f, .24f, .9f, 1.2f, MobWay::Dash},
		{"splitter", "Splitterlicht", 4, .50f, .90f, 5.4f, 22, 9.f, .55f, .75f, 1.2f, 1.2f, MobWay::Fly},
		{"huene", "Eishüne", 15, .80f, 2.6f, 1.8f, 19, 2.9f, 1.0f, .22f, 1.6f, 2.2f, MobWay::Heavy},
		{"reif", "Reifspringer", 4, .40f, .85f, 4.8f, 18, 3.5f, .46f, .55f, .95f, 1.1f, MobWay::Hop},
		{"schlacke", "Schlackenkriecher", 6, .60f, .90f, 4.0f, 18, 2.8f, .55f, .26f, 1.0f, 1.3f, MobWay::Dash},
		{"glut", "Glutspeier", 6, .50f, 1.7f, 1.5f, 22, 11.f, .75f, .90f, 1.25f, 1.4f, MobWay::Spit},
		{"zeiger", "Zeigerschreiter", 14, .70f, 2.6f, 2.1f, 20, 2.9f, .90f, .22f, 1.4f, 2.2f, MobWay::Heavy},
		{"unruh", "Unruhspringer", 4, .40f, 1.4f, 5.2f, 18, 3.6f, .42f, .55f, .85f, 1.2f, MobWay::Hop},
		{"zehrer", "Wolkenzehrer", 4, .50f, .90f, 5.2f, 21, 9.f, .58f, .75f, 1.25f, 1.1f, MobWay::Fly},
		{"raeuber", "Glanzräuber", 5, .40f, 1.7f, 5.0f, 20, 2.8f, .50f, .24f, .9f, 1.1f, MobWay::Dash},
		{"spore", "Sporenhocker", 5, .55f, 1.6f, 4.0f, 18, 2.8f, .55f, .26f, 1.0f, 1.1f, MobWay::Dash},
		{"schlund", "Schlundwurm", 6, .50f, 1.7f, 1.4f, 22, 11.f, .80f, .90f, 1.3f, 1.2f, MobWay::Spit}};
	static_assert(sizeof(d) / sizeof(d[0]) == size_t(MobKind::Count), "eine Zeile je Art");
	return d[std::min(size_t(k), size_t(MobKind::Count) - 1)];
}
MobDef mobForm(const Mob& b) { MobDef d = mobDef(b.kind); if (b.gross()) { d.r *= kMalMass; d.h *= kMalMass; d.reach *= d.way == MobWay::Fly || d.way == MobWay::Spit ? 1.15f : 1.55f; d.speed *= 1.08f; } if (b.mal & kMalFlink) { d.speed *= 1.35f; d.windup *= .78f; d.recover *= .7f; } if (b.mal & kMalTurm) d.sight = b.mal & kMalZehrt ? 7.5f : 60.f; return d; }
const char* lootItem(int k) { static const char* n[] = {"lichtsplitter", "schattenseide", "nachteisen"}; return n[size_t(std::clamp(k, 0, kLootKinds - 1))]; }

float Game::refuge(V3 p) const {
	float k = std::fabs(p.z - kSquare.z) < 7 ? 1 - smooth(13.f, 16.f, distXY(p, kSquare)) : 0.f; for (size_t i = 0; i < villages().size(); ++i) if (const V3 c = villageMid(i); std::fabs(p.z - c.z) < 7) { const float R = villages()[i].far ? 40.f : 17.f; k = std::max(k, 1 - smooth(R, R + 3, distXY(p, c))); } if (world.shelter(p + V3{0, 0, .4f}) > .6f) return 1; if (const int r = restNear(p, 11.f); restLit(f, r)) k = std::max(k, 1 - smooth(8.f, 11.f, dist(p, rests()[size_t(r)].p)));
	for (const auto* L : {&world.lights, &fern.licht[size_t(fernAt(p))]}) for (const Light& l : *L) if (l.power > .25f) { const float r = l.radius * .85f, d = dist(p + V3{0, 0, .8f}, l.p); if (d < r) k = std::max(k, 1 - smooth(r * .8f, r, d)); } for (const Pool& q : pools) if (std::fabs(p.z - q.p.z) < 2.5f) k = std::max(k, (1 - smooth(kPoolR * .85f, kPoolR, distXY(p, q.p))) * (q.t < kPoolTime - .6f ? 1.f : 0.f)); return k;
}

Xf bladeRack(int i) { return {kCarp + V3{4.665f, -2.38f, 1.16f + .27f * float(std::clamp(i, 0, 3))}, lookQuat({0, 1, 0}, {0, 0, 1})}; }

// ------------------------------------------------------------------ Figur
bool Game::armed(int pl) const { if (hasBlade(pl)) return true; const Gear* w = pl >= 0 && pl < int(players.size()) ? mod.tasche.held(*this, pl) : nullptr; return w && w->id != 1; } // Stueck 1 ist die Klinge, die noch in der Zimmerei haengt
void Game::fightKeys(int pl, const FightKeys& k, float dt) {
	Player& P = players[size_t(pl)]; FightState& F = P.fight; Mover& m = P.m; F.missT -= dt; F.wait -= dt; const bool any = k.light || k.lightHeld || k.heavy || k.heavyHeld || k.block || k.skill; if (!any && F.next == Strike::None && F.charge <= 0 && F.guard < 0) return;
	if (!armed(pl)) { F.guard = -1; if ((k.light || k.heavy) && F.missT <= 0) { F.missT = 4; emit(EvKind::Toast, pl, m.p, "Dir fehlt eine Klinge. In der Zimmerei hängt eine an der Wand."); } return; }
	const bool stand = m.grounded(), air = m.mode == Move::Air; if ((!stand && !air) || F.down > 0 || parcel.who == pl) { F.charge = 0; F.guard = -1; F.next = Strike::None; return; }
	const Arm A = mod.waffen.arm(*this, pl); const bool sheet = mod.rpg.stats(*this, pl) != nullptr; auto blow = [&](Blow b) { return blowOf(A, b); };
	auto pick = [&]() -> Strike { // Lage entscheidet: aus dem Sprung ein Sturz, aus dem Windsprung ein Stich, sonst die Folge
		if (m.dashT < .45f) return blow(Blow::Roll); if (air) { bool near = false; for (const Mob& b : mobs) near |= b.st != MobSt::Fade && dist(b.mid(), m.p + V3{0, 0, 1}) < 3.6f && b.mid().z > m.p.z - .4f; const RayHit h = world.col.ray(m.p + V3{0, 0, .3f}, {0, 0, -1}, 60); const float up = h.hit ? m.p.z - h.p.z : 60.f; if (!near && up > 1.5f && up < 40 && !world.waterAt(h.p).in) return blow(Blow::Leap); }
		if (A == Arm::Shield && F.riposte > 0) return blow(Blow::L5); /* Gegenschlag */ if (sheet && stand && P.in.sprint && len(flat(m.v)) > 5.f) return blow(Blow::Sprint); if (F.chain > 0 || F.cur != Strike::None) for (int i = 0; i < 4; ++i) if (F.last == blow(Blow(i))) if (const Strike n = blow(Blow(i + 1)); n != Strike::None) return n; return blow(Blow::L1); };
	const StrikeDef& d = strikeDef(F.cur); const bool open = F.cur == Strike::None || F.t > d.windup + d.active + d.recover * .25f;
	auto go = [&](Strike s) { const StrikeDef& n = strikeDef(s); F.next = Strike::None; F.charge = 0; F.guard = -1; if (s == Strike::None) return; if (sheet) { if (m.stamina < .04f) { if (F.missT <= 0) { F.missT = 2.5f; emit(EvKind::Toast, pl, m.p, "Ausser Atem. Ein kurzer Schritt zurück gibt dir Luft."); } return; } m.stamina = std::max(0.f, m.stamina - n.stam); }
		const V3 w = flat(P.in.wish); V3 q = len(w) > .25f && !P.lock.on() ? norm(w) : norm(flat(P.aim), yawDir(m.yaw)); if (n.kind == Reach::Shot) q = norm(flat(P.aim), yawDir(m.yaw)); if (s == blow(Blow::Roll)) q = dot(m.dashDir, norm(flat(P.aim), m.dashDir)) > -.2f ? m.dashDir : norm(flat(P.aim), m.dashDir); /* wer weggesprungen ist, sticht zurueck zum Gegner */ beginStrike(pl, s, q, true); };
	if (k.skill) { const Strike s = blow(Blow(int(Blow::F1) + std::clamp(k.skill, 1, 3) - 1)); const char* why = mod.waffen.why(*this, pl, s); if (why) { if (F.missT <= 0) { F.missT = 2.5f; emit(EvKind::Toast, pl, m.p, why); } } else if (open || F.t < d.windup) { go(s); return; } else { F.next = s; F.wait = .4f; } }
	if (k.heavy) { if (open) { F.strong = true; F.charge = std::max(F.charge, 1e-3f); } else { F.next = blow(Blow::Heavy); F.wait = .38f; } }
	if (k.light) { if (A == Arm::Crossbow && F.cur != Strike::None && blowKind(F.cur) < Blow::Heavy) { const float r = (F.t - d.windup - d.active) / d.recover; if (r >= kTaktVon && r <= kTaktBis && !F.early && m.dashT >= .45f && !air) { go(blow(Blow::L5)); return; } if (r < kTaktVon) F.early = true; } /* im Takt gespannt */ if (open) { go(pick()); return; } F.next = blow(Blow::L1); F.wait = .38f; }
	if (F.next != Strike::None && F.wait <= 0) F.next = Strike::None; if (F.next != Strike::None && open) { const Blow b = blowKind(F.next); go(b >= Blow::F1 || b == Blow::Heavy ? F.next : pick()); return; }
	const bool held = F.strong ? k.heavyHeld : k.lightHeld; const float full = chargeTime(A);
	if (held && open && stand) { F.charge += dt; F.guard = -1; } else if (!held && F.charge > 0) { const bool strong = F.strong; if (F.charge >= full && open) go(blow(Blow::Charged)); else if (strong && open) go(blow(Blow::Heavy)); F.charge = 0; F.strong = false; } else if (held && !stand) F.charge = 0; if (!held && F.charge <= 0) F.strong = false;
	if (k.block && open && stand && F.charge <= 0 && F.cur == Strike::None && m.stamina > .02f) { if (F.guard < 0) { F.guard = 0; F.dir = norm(flat(P.aim), yawDir(m.yaw)); } F.idle = 0; P.in.sprint = false; P.in.walk = true; m.yaw = wrapPi(m.yaw + wrapPi(yawOf(P.aim) - m.yaw) * (1 - std::exp(-14 * dt))); } else F.guard = -1;
}
bool Game::beginStrike(int pl, Strike s, V3 dir, bool moves) {
	Player& P = players[size_t(pl)]; FightState& F = P.fight; Mover& m = P.m; if (s == Strike::None || !strikeValid(int(s)) || F.down > 0 || m.mode == Move::Ride || (authority && F.glow < glowCost(s) - .01f)) return false; const StrikeDef& d = strikeDef(s); const bool rush = d.kind == Reach::Rush, shot = s == Strike::Wave || d.kind == Reach::Shot, drop = d.kind == Reach::Drop, aimed = d.arc < 3 || (d.kind == Reach::Slam && d.off > 0); const float R = d.reach + d.off; dir = norm(flat(dir), yawDir(m.yaw));
	float lunge = moves && len(flat(P.in.wish)) > .25f ? d.lunge * .55f : 0; if (rush) lunge = d.lunge; // sanfte Zielhilfe: das naechste Wesen in Schlagrichtung
	if (aimed && !shot && P.guide) { const Mob* best = nullptr; float bk = 1e9f; for (const Mob& b : mobs) if (b.st != MobSt::Fade) { const V3 q = flat(b.p - m.p); const float l = len(q), a = std::acos(clampf(dot(norm(q, dir), dir), -1, 1)); if (l > R + d.lunge + .4f || a > (rush ? .7f : 1.5f) || std::fabs(b.mid().z - m.p.z - 1) > 2.4f) continue; if (const float k = l + a * 1.8f; k < bk) { bk = k; best = &b; } } if (best) { dir = norm(flat(best->p - m.p), dir); lunge = rush ? d.lunge : clampf(len(flat(best->p - m.p)) - best->r() - .95f, 0, d.lunge); }
		else if (nyx.hittable()) { const V3 q = flat(nyx.p - m.p); const float l = len(q) - kNyxR; if (l < R + d.lunge + .4f && std::fabs(nyx.p.z - m.p.z) < 3 && dot(norm(q, dir), dir) > .05f) { dir = norm(q, dir); lunge = rush ? d.lunge : clampf(l - .9f, 0, d.lunge); } }
		else if (V3 w; aur.hittable()) { const float l = aurReach(m.p, &w); const V3 q = flat(w - m.p); if (l < R + d.lunge + .4f && dot(norm(q, dir), dir) > .05f) { dir = norm(q, dir); lunge = rush ? d.lunge : clampf(l - .9f, 0, d.lunge); } } }
	if ((aimed || shot) && P.guide) mod.waffen.assist(*this, pl, shot, d, dir, lunge, rush); // Hueter, Lager und Puppen
	if (s == Strike::Wave && P.guide) { const Mob* best = nullptr; float bk = .3f; for (const Mob& b : mobs) if (const V3 q = b.mid() - m.p; len(q) < 20 && b.st != MobSt::Fade) if (const float a = std::acos(clampf(dot(norm(flat(q), dir), dir), -1, 1)); a < bk) { bk = a; best = &b; } if (best) dir = norm(flat(best->p - m.p), dir); }
	F.cur = F.last = s; F.t = 0; F.hits = 0; F.landed = false; F.guard = -1; F.strong = F.early = false; F.riposte = 0; F.dir = dir; F.idle = 0; F.charge = 0; F.chain = 0; ++F.count; P.cast.st = Cast::Idle; P.cast.streamOn = false; F.glow = std::max(0.f, F.glow - glowCost(s));
	if (moves) { const float T = d.windup * .6f + d.active; if (lunge > .02f && !drop) { m.drive = dir * (lunge / T); m.drive.z = m.mode == Move::Air ? .4f : 0; m.driveT = T; } else if (m.mode == Move::Air && !drop) { m.drive = {m.v.x, m.v.y, .8f}; m.driveT = .16f; } } return true;
}
// Boden, der wehtut: Glutspalten der Aschelande, Gletscherspalten der Frostgipfel, Dornicht, stehende Scherben. Je Zeile, wo es ist, was dabei zu sehen ist und was man einmal gesagt bekommt
struct Bodengefahr { float (*at)(float, float); const char *effekt, *merker, *wort; };
static const Bodengefahr kGefahr[] = {{glutAt, "glut.brennt", "glut", "Die Glut frisst dein Licht. Bleib auf der dunklen Kruste."}, {spaltAt, "spalte.bricht", "spalte", "Der Schnee über der Spalte trägt nicht. Geh um das Blaue herum."},
	{dornAt, "dorn.sticht", "dorn", "Das Dornicht hält fest und sticht. Spring darüber oder such die Lücke."}, {scherbAt, "glas.schneidet", "scherben", "Stehende Scherben schneiden durch jede Sohle. Spring darüber oder geh aussen herum."}};
static const Bodengefahr* gefahrUnter(V3 p, V3& aus) { // nullptr, wo es sicher ist, sonst dazu die Richtung zum naechsten Rand der Spalte
	if ((p.x < 200 && p.y < 300 && p.y > -250) || realmAt(p) != Realm::Valley) return nullptr; const Bodengefahr* g = nullptr; for (const Bodengefahr& q : kGefahr) if (q.at(p.x, p.y) >= .5f) g = &q; if (!g || p.z > landHeight(p.x, p.y) + .35f) return nullptr;
	float best = 9; aus = {1, 0, 0}; for (float r = .4f; r < 5 && best > 1; r += .4f) for (int i = 0; i < 12; ++i) { const V3 d = yawDir(kTau * float(i) / 12); if (r < best && g->at(p.x + d.x * r, p.y + d.y * r) < .05f) { best = r; aus = d; } } return g;
}
void Game::tickFighter(int pl, float dt) {
<<<<<<< HEAD
	Player& P = players[size_t(pl)]; FightState& F = P.fight; Mover& m = P.m; const bool mine = P.ready; F.calm += dt; F.hurt += dt; F.idle += dt; F.safe = std::max(0.f, F.safe - dt); F.chain = std::max(0.f, F.chain - dt); if (F.guard >= 0) F.guard += dt; if (m.dashT > Mover::kDashSafe) F.dodged = false;
	if (authority) { const float top = maxLight(); if (F.light < top && F.calm > 4 && F.down <= 0) F.light = std::min(top, F.light + dt * (fernAt(m.p) == Fern::Turm ? mod.turm.atem() : (nyx.fighting() && inThrone(m.p)) || (aur.fighting() && inCrown(m.p)) ? .06f : mobHour() ? (refuge(m.p) > .5f ? .8f : .12f) * (warmth(pl) > 0 ? 2.5f : 1.f) : 1.5f)); F.light = std::min(F.light, top);
		if (F.down > 0) { F.down -= dt; if (F.down < 1.1f && !F.home && fernAt(m.p) == Fern::Turm) { F.light = top; F.safe = 3; F.down = 0; mod.turm.sturz(*this, pl); } else if (F.down < 1.1f && !F.home) { F.home = true; F.light = top; F.safe = 3; const bool sky = inCrown(m.p), hall = sky || inThrone(m.p); const int licht = hall ? -1 : restHome(*this, pl); const V3 to = licht >= 0 ? restStand(licht).p : sky ? kCrownFore + V3{-1.8f, -1.6f + 1.1f * float(pl), 0} : hall ? kThroneFore + V3{-1.6f + 1.1f * float(pl), -1.5f, 0} : kSquare + V3{-1.6f + 1.1f * float(pl), -5.4f, 0}; const RayHit h = world.col.ray(to + V3{0, 0, 4}, {0, 0, -1}, 9); const V3 at = h.hit ? h.p + V3{0, 0, .05f} : to; if (mine) m.teleport(at, licht >= 0 ? yawOf(rot(restStand(licht).q, V3{1, 0, 0})) : sky ? 0.f : kPi * .5f); emit(EvKind::Effect, -1, at, "heim", std::to_string(pl)); if (hall) emit(EvKind::Toast, pl, at, sky ? "Der Wind setzt dich auf dem Vorplatz ab. Was du ihm genommen hast, bleibt ihm genommen." : "Dein Licht trägt dich vor die Halle zurück. Was du ihm genommen hast, bleibt ihm genommen."); else if (licht >= 0) emit(EvKind::Step, pl, at, "Zurück am Rastlicht", rests()[size_t(licht)].name + " hat dich gehalten. Verloren ist nur der Weg."); else emit(EvKind::Step, pl, at, "Der Wind trägt dich heim", "Die Nacht hat dir das Licht genommen, sonst nichts. Am Dorfplatz findet es zu dir zurück."); } if (F.down <= 0) { F.down = 0; F.home = false; } } }
=======
	Player& P = players[size_t(pl)]; FightState& F = P.fight; Mover& m = P.m; const bool mine = P.ready; F.calm += dt; F.hurt += dt; F.idle += dt; F.safe = std::max(0.f, F.safe - dt); F.chain = std::max(0.f, F.chain - dt); F.riposte = std::max(0.f, F.riposte - dt); if (F.guard >= 0) F.guard += dt; if (m.dashT > Mover::kDashSafe) F.dodged = false;
	if (authority) { const float top = maxLight(); if (F.light < top && F.calm > 4 && F.down <= 0) F.light = std::min(top, F.light + dt * ((nyx.fighting() && inThrone(m.p)) || (aur.fighting() && inCrown(m.p)) ? .06f : mobHour() ? (refuge(m.p) > .5f ? .8f : .12f) * (warmth(pl) > 0 ? 2.5f : 1.f) : 1.5f)); F.light = std::min(F.light, top);
		if (F.down > 0) { F.down -= dt; if (F.down < 1.1f && !F.home) { F.home = true; F.light = top; F.safe = 3; const bool sky = inCrown(m.p), hall = sky || inThrone(m.p); const int licht = hall ? -1 : restHome(*this, pl); const V3 to = licht >= 0 ? restStand(licht).p : sky ? kCrownFore + V3{-1.8f, -1.6f + 1.1f * float(pl), 0} : hall ? kThroneFore + V3{-1.6f + 1.1f * float(pl), -1.5f, 0} : kSquare + V3{-1.6f + 1.1f * float(pl), -5.4f, 0}; const RayHit h = world.col.ray(to + V3{0, 0, 4}, {0, 0, -1}, 9); const V3 at = h.hit ? h.p + V3{0, 0, .05f} : to; if (mine) m.teleport(at, licht >= 0 ? yawOf(rot(restStand(licht).q, V3{1, 0, 0})) : sky ? 0.f : kPi * .5f); emit(EvKind::Effect, -1, at, "heim", std::to_string(pl)); if (hall) emit(EvKind::Toast, pl, at, sky ? "Der Wind setzt dich auf dem Vorplatz ab. Was du ihm genommen hast, bleibt ihm genommen." : "Dein Licht trägt dich vor die Halle zurück. Was du ihm genommen hast, bleibt ihm genommen."); else if (licht >= 0) emit(EvKind::Step, pl, at, "Zurück am Rastlicht", rests()[size_t(licht)].name + " hat dich gehalten. Verloren ist nur der Weg."); else emit(EvKind::Step, pl, at, "Der Wind trägt dich heim", "Die Nacht hat dir das Licht genommen, sonst nichts. Am Dorfplatz findet es zu dir zurück."); } if (F.down <= 0) { F.down = 0; F.home = false; } } }
>>>>>>> w/waffen5
	if (authority && F.down <= 0 && F.safe <= 0) { V3 aus; if (const Bodengefahr* g = gefahrUnter(m.p, aus)) { wound(pl, .5f, aus, 5.5f, false); emit(EvKind::Effect, -1, m.p, g->effekt, std::to_string(pl)); if (const std::string k = "p." + P.id + "." + g->merker; F.light > 0 && !f.has(k)) { f.set(k, 1); emit(EvKind::Toast, pl, m.p, g->wort); } } } // wer in der gluehenden Spalte steht, verliert je Sekunde ein halbes Licht und wird hinausgeworfen
	if (F.freeze > 0) { F.freeze -= dt; return; } if (F.cur == Strike::None) return; const StrikeDef& d = strikeDef(F.cur); const float t0 = F.t, a0 = d.windup, a1 = d.windup + d.active; F.t += dt; F.idle = 0;
	if (mine) { if (m.dashT < .04f && t0 > .06f) { F.cur = Strike::None; return; } if (!m.grounded() && m.mode != Move::Air) { F.cur = Strike::None; return; } if (F.t < a1) m.yaw = wrapPi(m.yaw + wrapPi(yawOf(F.dir) - m.yaw) * (1 - std::exp(-24 * dt))); }
	if (d.kind == Reach::Drop) { if (mine && !F.landed) { m.driveT = 0; m.v = F.t < a0 ? V3{m.v.x * .8f, m.v.y * .8f, 1.6f} : V3{F.dir.x * 2.5f, F.dir.y * 2.5f, -25}; m.kickUsed = true; } if (!F.landed && F.t >= a0 * .5f && m.grounded()) { F.landed = true; F.t = a1; F.hits = 0; if (authority) strikeHits(pl, d.reach, m.p); mod.waffen.release(*this, pl, 0); if (F.cur == Strike::Plunge && bladeLevel() > 1) for (int i = 0; i < 3; ++i) { const V3 k = F.dir; F.dir = rot(qYaw(float(i) * kTau / 3), k); addCrescent(pl, 1.7f, 7, 1); F.dir = k; } } if (!F.landed) { F.t = std::min(F.t, a0 + d.active * .8f); if (mine) m.landImpact = 0; } }
	else { const int s0 = d.step(t0), s1 = d.step(std::min(F.t, a1)); if (s1 > s0) F.hits = 0; if (F.t >= a0 && t0 <= a1 && authority && d.kind != Reach::Shot && !(F.cur == blowOf(Arm::Claws, Blow::F3) && mod.waffen.relic(*this, pl) == Relik::Katzengold) /* dort schlagen die neun Schatten zu */) strikeHits(pl, d.reach, m.p + F.dir * d.off); for (int i = s0 + 1; i <= s1; ++i) mod.waffen.release(*this, pl, i);
		if (t0 < a0 && F.t >= a0) { const int l = bladeLevel(); if (F.cur == Strike::Wave) { if (mod.waffen.relic(*this, pl) == Relik::None) addCrescent(pl, 2.8f + .7f * float(l), 20, 3); /* Boss-Schwerter: statt der Lichtwelle ihre Signatur, Relics.cpp */ } else if (l > 1 && F.cur == Strike::Cut3) addCrescent(pl, 1.9f, 9, 1); } }
	if (F.t >= a1 + d.recover) { F.cur = Strike::None; F.chain = .5f; }
}
void Game::addCrescent(int pl, float w, float reach, float dmg) { const Player& P = players[size_t(pl)]; Crescent c; c.d = P.fight.dir; c.p = P.m.p + V3{0, 0, 1.05f} + c.d * .9f; c.w = w; c.reach = reach; c.dmg = dmg; c.pl = pl; if (crescents.size() < 12) crescents.push_back(c); }
void Game::strikeHits(int pl, float radius, V3 at) {
	Player& P = players[size_t(pl)]; FightState& F = P.fight; const StrikeDef& d = strikeDef(F.cur); const float mul = 1 + .5f * float(bladeLevel()), glow0 = F.glow; bool any = false;
<<<<<<< HEAD
	for (Mob& b : mobs) { if (b.st == MobSt::Fade || (b.st == MobSt::Rise && b.t < .3f)) continue; const V3 q = b.mid() - at; const float l = len(flat(q)) - b.r(); if (l > radius || q.z < -1.4f - b.h() * .5f || q.z > 2.9f + b.h() * .5f) continue; if (d.arc < 3 && l > .5f && dot(norm(flat(q), F.dir), F.dir) < std::cos(d.arc)) continue; if (F.seen(b.id)) continue;
		any = true; const V3 dir = d.arc < 3 ? norm(F.dir + norm(flat(q), F.dir) * .6f) : norm(flat(q), F.dir); strikeMob(b, pl, d.dmg * mul, dir, d.push); }
=======
	for (Mob& b : mobs) { const MobDef& D = mobDef(b.kind); if (b.st == MobSt::Fade || (b.st == MobSt::Rise && b.t < .3f)) continue; const V3 q = b.mid() - at; const float l = len(flat(q)) - D.r; if (l > radius || q.z < -1.4f - D.h * .5f || q.z > 2.9f + D.h * .5f) continue; if (d.arc < 3 && l > .5f && dot(norm(flat(q), F.dir), F.dir) < std::cos(d.arc)) continue; if (F.seen(b.id)) continue;
		any = true; const V3 dir = d.arc < 3 ? norm(F.dir + norm(flat(q), F.dir) * .6f) : norm(flat(q), F.dir); float hard = 1; const float more = authority ? mod.waffen.scar(*this, pl, uint32_t(FoeKind::Mob) << 16 | b.id, armOf(F.cur), blowKind(F.cur), b.mid() - dir * D.r, hard) : 0.f; strikeMob(b, pl, (d.dmg + more) * mul, dir, d.push); if (hard > 1.8f && b.st != MobSt::Fade) { b.st = MobSt::Stagger; b.t = 0; } /* voll gekerbt faellt auch ein Schwerer aus dem Tritt */ }
>>>>>>> w/waffen5
	if (authority && nyx.on()) any |= nyxStrike(pl, radius, at, d.dmg * mul); if (authority && aur.on()) any |= aurStrike(pl, radius, at, d.dmg * mul);
	if (authority) for (Beast& b : fauna) if (b.kin == Kin::Stalker && !b.hidden()) { const V3 q = b.eye() - at; const float l = len(flat(q)) - kinDef(b.kin).r; if (l > radius || q.z < -1.5f || q.z > 3.2f || (d.arc < 3 && l > .5f && dot(norm(flat(q), F.dir), F.dir) < std::cos(d.arc)) || b.hurt < .22f) continue; any = true; strikeBeast(b, pl, d.dmg * mul, d.arc < 3 ? F.dir : norm(flat(q), F.dir)); }
	any |= mod.waffen.reach(*this, pl, radius, at, d, mul); if (any && int(F.cur) >= kBlowBase) F.glow = blowKind(F.cur) >= Blow::F1 ? glow0 : std::min(1.f, glow0 + .06f * d.dmg); /* schnelle Waffen laden nicht schneller, Fertigkeiten laden nichts */ if (any) { F.freeze = d.stop; mod.waffen.landed(*this, pl, d.dmg); }
}
void Game::tickCrescents(float dt) {
	for (Crescent& c : crescents) { c.t += dt; const float s = kWaveSpeed * dt; const RayHit h = world.col.ray(c.p, c.d, s + .3f); c.p += c.d * s; const float gz = inThrone(c.p) ? nyx.floorAt(c.p, time) : inCrown(c.p) ? std::max(aur.floorAt(c.p, time), c.p.z - 1.05f) : world.ground(c.p); if (c.p.z < gz + .9f || c.p.z > gz + 1.2f) { if (c.p.z - gz < 3) c.p.z = damp(c.p.z, gz + 1.05f, 9, dt); } if ((h.hit && h.n.z < .5f) || c.t * kWaveSpeed > c.reach) c.done = true;
		if (authority) for (Mob& b : mobs) { if (b.st == MobSt::Fade) continue; const V3 q = b.mid() - c.p; const float al = dot(q, c.d), sd = len(flat(q) - c.d * dot(flat(q), c.d)); if (std::fabs(al) > .7f + b.r() + s || sd > c.w * .5f + b.r() || std::fabs(q.z) > 2.2f + b.h() * .4f) continue; bool was = false; for (int i = 0; i < c.hits; ++i) was |= c.hit[i] == b.id; if (was) continue; if (c.hits < 16) c.hit[c.hits++] = b.id; strikeMob(b, c.pl, c.dmg * (1 + .5f * float(bladeLevel())), c.d, 7); }
		if (authority && nyx.hittable()) { const V3 q = nyx.p + V3{0, 0, 1} - c.p; const float al = dot(flat(q), c.d), sd = len(flat(q) - c.d * al); bool was = false; for (int i = 0; i < c.hits; ++i) was |= c.hit[i] == 250; if (!was && std::fabs(al) < .7f + kNyxR + s && sd < c.w * .5f + kNyxR && std::fabs(q.z) < 3.5f) { if (c.hits < 16) c.hit[c.hits++] = 250; const float k = c.dmg * (1 + .5f * float(bladeLevel())); hitNyx(c.pl, k, k, c.p + c.d * .5f, c.d); } } }
	if (authority) { std::vector<Foe> list; for (Crescent& c : crescents) if (!c.done) { if (list.empty()) foes(list); for (const Foe& t : list) { if (t.kind < FoeKind::Warden || t.gap(c.p + V3{0, 0, clampf(t.mid().z - c.p.z, -1.f, 1.6f)}) > c.w * .5f) continue; bool was = false; for (int i = 0; i < c.hits; ++i) was |= c.hit[i] == t.key(); if (was) continue; if (c.hits < 16) c.hit[c.hits++] = t.key(); Hit h; h.pl = c.pl; h.raw = h.stagger = c.dmg * (1 + .5f * float(bladeLevel())); h.push = 7; h.far = true; h.blow = Blow::F3; h.at = t.near(c.p); h.dir = c.d; strike(t, h); } } }
	if (authority && aur.hittable()) for (Crescent& c : crescents) { if (c.done) continue; V3 w; const float s = kWaveSpeed * dt; bool was = false; for (int i = 0; i < c.hits; ++i) was |= c.hit[i] == 251; if (was || aurReach(c.p - V3{0, 0, 1.05f}, &w) > .7f + c.w * .5f + s || dot(norm(flat(w - c.p), c.d), c.d) < -.2f) continue; if (c.hits < 16) c.hit[c.hits++] = 251; const float k = c.dmg * (1 + .5f * float(bladeLevel())); hitAur(c.pl, k, k, w, c.d); }
	crescents.erase(std::remove_if(crescents.begin(), crescents.end(), [](const Crescent& c) { return c.done; }), crescents.end());
}
Took Game::wound(int pl, float n, V3 dir, float push, bool dodge) {
	Player& P = players[size_t(pl)]; FightState& F = P.fight; if (F.down > 0 || !P.used) return Took::None; const std::string who = std::to_string(pl);
	if (dodge && P.m.dashT < Mover::kDashSafe) { if (!F.dodged) { F.dodged = true; F.glow = std::min(1.f, F.glow + .22f); F.safe = std::max(F.safe, .4f); emit(EvKind::Effect, -1, P.m.p + V3{0, 0, 1}, "ausgewichen", who, 1, P.m.dashDir); } return Took::Dodged; } if (F.safe > (dodge ? 0.f : .4f)) return Took::None; // der kurze Schutz nach knappem Ausweichen hilft nicht gegen Unausweichliches
	F.light -= n; F.calm = F.hurt = 0; F.safe = 1.f; if (!dropping(F.cur)) { F.cur = Strike::None; F.charge = 0; F.guard = -1; } P.cast.st = Cast::Idle; const V3 k = dir * push + V3{0, 0, push * .45f}; if (P.ready) { P.m.drive = k; P.m.driveT = .16f; } emit(EvKind::Effect, -1, P.m.p + V3{0, 0, 1.1f}, "getroffen", who, n, k);
	if (F.light <= .05f) { F.light = 0; F.down = 2.3f; F.home = false; F.cur = Strike::None; emit(EvKind::Effect, -1, P.m.p + V3{0, 0, 1}, "zerstreut", who); return Took::Down; } return Took::Hurt;
}
void Game::feel(const GameEvent& e, int local) {
	mod.each([&](auto& m) { m.feel(*this, e, local); });
	if (e.kind == EvKind::Effect) { storyFeel(e); taleFeel(e); }
	if (e.kind == EvKind::Effect && e.a == "krug.licht") { addPool(e.p, e.d, e.b); size_t b = pots.size(); float bd = 4; for (size_t i = 0; i < pots.size(); ++i) if (dist(pots[i].p, e.p) < bd) { bd = dist(pots[i].p, e.p); b = i; } if (b < pots.size()) pots.erase(pots.begin() + ptrdiff_t(b)); return; }
	if (e.kind == EvKind::Effect && e.a == "krug.wurf") { const int w = std::atoi(e.b.c_str()); if (w != local && w >= 0 && w < int(players.size())) { TossState& T = players[size_t(w)].toss; T.t = 0; T.out = true; T.target = e.p + e.d * 12.f; } return; }
	if (e.kind == EvKind::Effect && e.a == "klinge.treffer" && local >= 0 && local < int(players.size())) { Player& P = players[size_t(local)]; if (P.fight.swinging() && dist(e.p, P.m.p) < strikeDef(P.fight.cur).reach + 2) P.fight.freeze = std::max(P.fight.freeze, .04f); }
	if (e.kind != EvKind::Effect || local < 0 || local >= int(players.size()) || e.b != std::to_string(local)) return; Player& P = players[size_t(local)]; FightState& F = P.fight;
	if (e.a == "getroffen") { P.m.drive = clampLen(e.d, 12); P.m.driveT = .16f; F.hurt = F.calm = 0; if (!dropping(F.cur)) F.cur = Strike::None; F.charge = 0; F.guard = -1; } else if (e.a == "heim") P.m.teleport(e.p, kPi * .5f); else if (e.a == "faden.reise") P.m.teleport(e.p, 0); else if (e.a == "rast.reise" && !authority) P.m.teleport(e.p, e.k); /* Rastlichter, Portale und der Turm: der Gastgeber schickt uns, stellen muss sich jeder selbst */ else if (e.a == "zerstreut") F.cur = Strike::None;
}

// Kraefte gegen Nachtwesen: Wind wirft sie zurueck, Wasser loescht Russ, Frost bremst
void Game::mobWind(int pl, V3 at, V3 d) { for (Pot& q : pots) if (const V3 l = q.p - at; len(l) < 9 && dot(norm(l), d) > .4f) q.v += d * 9.f + V3{0, 0, 2}; // ein Windstoss traegt fliegende Kruege weiter
	for (Mob& b : mobs) { const V3 q = b.mid() - at; const float l = len(q); if (b.st == MobSt::Fade || l > 9 || dot(norm(q), d) < .55f) continue; const bool heavy = b.heavy() || b.mark; b.v += d * ((heavy ? 2.f : 13.f) * (1 - l / 12)) + V3{0, 0, heavy ? 0.f : 4.f}; if (!heavy) { b.ground = false; b.st = MobSt::Stagger; b.t = -.3f; b.target = pl; } } }
void Game::mobWater(int pl, V3 at, float q) { for (Mob& b : mobs) if (b.st != MobSt::Fade && !b.flies() && dist(b.mid(), at) < 1.3f + b.r()) { const float o = b.hp; if (b.kind == MobKind::Soot) { b.hp -= q * 4; b.slow = 1; if (int(o * 1.5f) != int(b.hp * 1.5f) || b.hp <= 0) strikeMob(b, pl, 0, norm(b.p - at), 2); } else b.slow = 1.5f; } }
void Game::mobFrost(V3 at) { for (Mob& b : mobs) if (dist(b.p, at) < 3.f) b.slow = std::max(b.slow, 3.f); }

// ------------------------------------------------------------------ Nachtwesen
Mob* Game::spawnMob(MobKind k, V3 p) {
	if (mobs.size() >= 14) return nullptr; Mob b; b.id = ++mobId; b.kind = k; b.p = b.home = b.np = p; b.lvl = uint8_t(nightLevel(k, p)); b.hp = b.full(); b.phase = mobRng.range(0, kTau); b.yaw = b.nyaw = mobRng.range(-kPi, kPi); b.cool = mobRng.range(.4f, 1.6f); if (b.flies()) b.p.z += 1.2f; mobs.push_back(b); return &mobs.back();
}
void Game::dropLoot(const Mob& b) {
	auto drop = [&](int kind) { if (loot.size() >= 40) return; Loot l; l.id = ++lootId; l.kind = uint8_t(kind); l.p = b.mid(); const float a = mobRng.range(0, kTau); l.v = V3{std::cos(a), std::sin(a), 0} * mobRng.range(1.2f, 2.6f) + V3{0, 0, mobRng.range(3.4f, 4.8f)}; loot.push_back(l); }; const int more = b.lured ? 1 : 0;
	switch (b.way()) { // Splitter, Seide, Eisen: nach der Art, wie es kaempft
	case MobWay::Hop: drop(0); if (mobRng.f() < .3f || more) drop(0); break; case MobWay::Fly: drop(1); drop(0); if (more) drop(1); break; case MobWay::Heavy: for (int i = 0; i < 3; ++i) drop(0); drop(2); if (mobRng.f() < .5f || more) drop(2); break;
	case MobWay::Dash: drop(0); if (mobRng.f() < .4f || more) drop(1); break; default: drop(0); if (mobRng.f() < .4f || more) drop(2); break; }
}
float Game::strikeMob(Mob& b, int pl, float dmg, V3 dir, float push) {
	const MobDef D = mobForm(b); if (b.st == MobSt::Fade) return 0; const bool heavy = b.heavy() || b.mark; const float soft = b.soft() * (b.mark && mod.kopfgeld.geschuetzt(*this, b) ? .1f : 1.f); /* der Panzer aus Nacht, solange Diener leben */ const float k = pl >= 0 ? land(pl, dmg, foeLevel(b), b.mid() - dir * (b.r() * .6f), dir, false, soft) : dmg; b.hp -= k * soft; b.flash = 0; b.stuck = 0; b.v += dir * (push * (heavy ? .16f : b.flies() ? .9f : 1.f)) + V3{0, 0, heavy ? 0.f : push * .3f}; if (b.way() == MobWay::Hop) b.ground = false; if (!heavy || (!b.mark && dmg >= 2 && b.st == MobSt::Windup)) { b.st = MobSt::Stagger; b.t = 0; }
	if (pl >= 0) { Player& P = players[size_t(pl)]; P.fight.glow = std::min(1.f, P.fight.glow + .055f + .01f * dmg); b.target = pl; } emit(EvKind::Effect, -1, b.mid() - dir * (b.r() * .6f), "klinge.treffer", D.key, k, dir); if (b.mark && b.hp > 0) mod.kopfgeld.getroffen(*this, b, k * soft); // wer zaeh ist, wankt erst nach vielen Treffern
	if (b.hp <= 0 && b.kind == MobKind::Shade) { b.st = MobSt::Fade; b.t = 0; emit(EvKind::Effect, -1, b.mid(), "wesen.frei", D.key, 1, dir); return k; }
	if (b.hp <= 0) { b.st = MobSt::Fade; b.t = 0; b.zug = 0; if (b.mal & kMalTurm) { mod.turm.gefallen(*this, b); emit(EvKind::Effect, -1, b.mid(), "wesen.frei", D.key, b.gross() ? 2.f : 1.f, dir); return k; } dropLoot(b); const int fl = foeLevel(b); mod.rpg.felled(*this, b.p, fl, (b.mark ? (b.mark == kAnfuehrer ? 4.f : 5.f) : heavy ? 2.5f : 1.f) * (b.job && !b.mark ? .5f : 1.f)); /* wer zu einem Auftrag gehoert, traegt weniger bei sich: den Lohn gibt es am Brett */ if (b.job) mod.kopfgeld.gefallen(*this, b, pl); mod.tasche.spoils(*this, {heavy && !b.job ? Source::Marked : Source::Foe, D.key, std::max(1, fl), 1, b.p, -1}); mobT = std::max(mobT, 6.f); f.add("nacht.frei", 1); errandHunt(D.key, b.p); emit(EvKind::Effect, -1, b.mid(), "wesen.frei", D.key, 1, dir); if (f.get("nacht.frei") == 1) emit(EvKind::Step, -1, b.p, "Ein Licht kommt frei", "Im Russ steckte gestohlenes Laternenlicht. Heb die Splitter auf: Aurel kann daraus etwas machen."); }
	return k;
}
void Game::moveMob(Mob& b, float dt) {
	const bool air = b.flies(); const float dead = std::exp(-(air ? 2.2f : b.ground ? 9.f : .4f) * dt); b.v.x *= dead; b.v.y *= dead; if (air) { b.v.z *= dead; } else b.v.z -= 15 * dt; const V3 from = b.p; b.p += b.v * dt;
	if (air) { mobCs.clear(); world.col.capsule(b.p, b.p + V3{0, 0, .1f}, b.r(), mobCs); for (const Contact& c : mobCs) if (c.depth > 0) { b.p += c.n * c.depth; const float vn = dot(b.v, c.n); if (vn < 0) b.v -= c.n * vn; break; } const float gz = world.ground(b.p); if (b.p.z < gz + .55f) { b.p.z = gz + .55f; b.v.z = std::max(b.v.z, 0.f); } return; }
	for (int i = 0; i < 2; ++i) { mobCs.clear(); world.col.capsule(b.p + V3{0, 0, .42f + b.r()}, b.p + V3{0, 0, std::max(.43f + b.r(), b.h() - b.r())}, b.r(), mobCs); const Contact* w = nullptr; for (const Contact& c : mobCs) if (c.depth > 1e-3f && std::fabs(c.n.z) < .7f && (!w || c.depth > w->depth)) w = &c; if (!w) break; const V3 n = norm(flat(w->n)); b.p += n * w->depth; const float vn = dot(b.v, n); if (vn < 0) { b.v -= n * vn; b.stuck += dt * 2; } }
	const RayHit h = world.col.ray(b.p + V3{0, 0, .9f}, {0, 0, -1}, b.v.z < 0 && !b.ground ? 1.f - b.v.z * dt : 1.5f); if (h.hit && h.n.z > .5f) { if (b.p.z <= h.p.z + .02f || (b.ground && b.v.z <= 0 && b.p.z - h.p.z < .6f)) { b.p.z = h.p.z; b.v.z = 0; b.ground = true; } } else { b.ground = false; if (h.hit) { b.p.x = from.x; b.p.y = from.y; b.stuck += dt * 2; } }
	if (const WaterHit wh = world.waterAt(b.p + V3{0, 0, .1f}); wh.z > b.p.z + .45f) { b.p.x = from.x; b.p.y = from.y; b.v.x *= -.5f; b.v.y *= -.5f; b.stuck += dt * 3; if (wh.z > b.p.z + 1.f) { if (b.job) { b.p = b.home; b.v = {}; } else { b.st = MobSt::Fade; b.t = 0; } } }
	for (Mob& o : mobs) if (o.id != b.id && !o.flies()) { const V3 q = flat(b.p - o.p); const float l = len(q), r = b.r() + o.r(); if (l < r && l > .01f && std::fabs(b.p.z - o.p.z) < 1.5f) b.p += q * ((r - l) / l * (b.heavy() || b.mark ? .05f : .5f)); }
}
void Game::tickMob(Mob& b, float dt) {
	const MobDef D = mobForm(b); b.t += dt; b.flash += dt; b.cool -= dt; b.slow = std::max(0.f, b.slow - dt); const float pace = b.slow > 0 ? .4f : 1.f; auto to = [&](MobSt s) { b.st = s; b.t = 0; b.bit = false; };
	if (b.st == MobSt::Fade) { b.v = b.v * std::exp(-5 * dt); return; } const bool turm = b.mal & kMalTurm, shade = b.kind == MobKind::Shade, frei = shade || turm; /* frei: Licht haelt es nicht ab */ const MobWay way = D.way; if (shade ? !nyx.fighting() || !inThrone(b.p) : b.mal & kMalTurm ? !mod.turm.kaempft() || fernAt(b.p) != Fern::Turm : !mobHour() || peaceful || b.stuck > 7 || (b.lvl && nightBarred(b.p))) { if (!b.job) { to(MobSt::Fade); return; } if (b.stuck > 7) { b.p = b.home; b.v = {}; b.stuck = 0; b.zug = 0; to(MobSt::Rise); } } /* wer zu einem Auftrag gehoert, bleibt: dort entscheidet Kopfgeld.cpp */ if (b.mark) b.zorn -= dt * (b.hp < b.full() * .4f ? 1.6f : 1.f);
	// Ziel: die naechste Figur im Dunkeln. Wer im Laternenschein steht, wird nur umkreist.
	int best = -1; float bd = b.job ? 38.f : D.sight; float any = 1e9f; for (size_t i = 0; i < players.size(); ++i) { const Player& P = players[i]; if (!P.used) continue; const float l = dist(P.m.p, b.p); any = std::min(any, l); if (P.fight.down > 0 || P.fight.home || (b.job && distXY(P.m.p, b.home) > 48)) continue; const float k = l - (int(i) == b.target ? 3.f : 0.f); if (k < bd && (frei || refuge(P.m.p) < .5f)) { bd = k; best = int(i); } } if (any > 52 && !turm && !b.job) { to(MobSt::Fade); return; } if (b.st != MobSt::Windup && b.st != MobSt::Strike) b.target = best;
	const Player* T = b.target >= 0 ? &players[size_t(b.target)] : nullptr; const V3 q = T ? T->m.p - b.p : V3{}; const float l = len(flat(q)); auto face = [&](V3 d, float rate) { if (len(flat(d)) > .01f) b.yaw = wrapPi(b.yaw + clampf(wrapPi(yawOf(d) - b.yaw), -rate * dt, rate * dt)); };
	if (b.zug) { if (b.st == MobSt::Stagger) b.zug = 0; else { mod.kopfgeld.zug(*this, b, dt); b.stuck = std::max(0.f, b.stuck - dt * .5f); moveMob(b, dt); return; } }
	if (b.mark && T && b.zorn <= 0 && b.cool <= .3f && (b.st == MobSt::Chase || b.st == MobSt::Roam)) if (const int z = mod.kopfgeld.zugWahl(*this, b, l)) { b.zug = uint8_t(z); b.made = 0; b.aim = T->m.p; to(MobSt::Windup); emit(EvKind::Effect, -1, b.mid(), "kopf.zug", kopfKit().moves[size_t(z - 1)].key, float(b.mark), yawDir(b.yaw)); return; }
	int busy = 0; for (const Mob& o : mobs) busy += o.id != b.id && o.target == b.target && (o.st == MobSt::Windup || o.st == MobSt::Strike); const bool may = T && busy < 2 && b.cool <= 0;
	auto bite = [&](float reach) { for (size_t i = 0; i < players.size(); ++i) { Player& P = players[i]; if (!P.used || b.bit) continue; const V3 c = P.m.p + V3{0, 0, clampf(b.mid().z - P.m.p.z, .2f, 1.6f)}; if (dist(c, b.mid()) < reach) { b.bit = true; maul(b.p, foeLevel(b), int(i), b.harm(), norm(flat(P.m.p - b.p), yawDir(b.yaw)), 6.5f); } } };
	auto walk = [&](V3 d, float sp) { d = norm(flat(d)); if (b.steer > 0) { b.steer -= dt; d = rot(qYaw(std::sin(b.phase) > 0 ? 1.2f : -1.2f), d); } else if (b.stuck > .8f) { b.steer = .7f; b.phase += 2; b.stuck = .3f; } const V3 n = b.p + d * (.8f + b.r()); if (!frei && refuge(n) > .5f && refuge(b.p) <= refuge(n)) { d = rot(qYaw(std::sin(b.phase) > 0 ? 1.7f : -1.7f), d); if (refuge(b.p + d) > .5f) d = -d; } return d * (sp * pace); };
	switch (b.st) {
	case MobSt::Rise: if (b.t > .9f) to(T ? MobSt::Chase : MobSt::Roam); break;
	case MobSt::Stagger: if (b.t > (b.mark ? 1.5f : way == MobWay::Heavy ? .7f : .38f)) { b.cool = std::max(b.cool, .35f); to(MobSt::Chase); } break;
	case MobSt::Roam: case MobSt::Chase: {
		if (!T && b.st == MobSt::Chase && b.t > 1) to(MobSt::Roam); if (T && b.st == MobSt::Roam) to(MobSt::Chase); const V3 goal = T ? T->m.p : b.home + V3{std::cos(b.phase + b.t * .25f), std::sin(b.phase + b.t * .25f), 0} * 4.f;
		if (way == MobWay::Hop) { if (b.ground && b.cool < 1.4f && std::fmod(b.t + b.phase, .52f) < dt) { const V3 d = walk(goal - b.p, T ? D.speed * (l < 5 && !may ? .5f : 1.f) : 1.7f); b.v = d + V3{0, 0, 3.1f}; b.ground = false; face(d, 60); } else if (T) face(q, 7); if (may && l < D.reach && std::fabs(q.z) < 1.8f && b.ground) { b.aim = T->m.p; to(MobSt::Windup); } }
		else if (way == MobWay::Fly) { const float a = b.phase + float(std::fmod(time, 3600.0)) * (std::sin(b.phase * 3) > 0 ? .8f : -.8f); const V3 at = goal + V3{std::cos(a), std::sin(a), 0} * (T ? 4.6f : 3.f) + V3{0, 0, 2.7f + .35f * std::sin(a * 2.7f)}; const V3 d = at - b.p; const V3 w = clampLen(d * 2.2f, D.speed * pace); b.v = damp(b.v, !frei && refuge(b.p + norm(d)) > .5f ? w * -.4f : w, 4.f, dt); face(T ? q : d, 5); if (may && l < D.reach && l > 1.5f && b.t > 1.2f) { b.aim = T->m.p + V3{0, 0, 1}; to(MobSt::Windup); } }
		else if (way == MobWay::Spit) { const float keep = D.reach * .55f; const V3 d = walk(T && l < keep ? b.p - goal : goal - b.p, T ? D.speed * (l < keep ? .7f : 1.f) : .7f); if (!T || l > D.reach * .8f || l < keep) { b.v.x = d.x; b.v.y = d.y; } face(T ? q : d, 3.f); if (may && l < D.reach && l > 2.5f && std::fabs(q.z) < 4 && b.ground) { b.aim = T->m.p; to(MobSt::Windup); } } // haelt Abstand und wirft
		else { const V3 d = walk(goal - b.p, T ? D.speed : .9f); if (!T || l > D.reach * .72f) { b.v.x = d.x; b.v.y = d.y; } face(T && l < 5 ? q : d, way == MobWay::Heavy || shade ? 2.4f : 6.f); if (may && l < D.reach && std::fabs(q.z) < 2) { b.aim = T->m.p; to(MobSt::Windup); } }
		break; }
	case MobSt::Windup:
		if (T && b.t < D.windup * .75f) { b.aim = T->m.p + (way == MobWay::Fly ? V3{0, 0, .95f} : V3{}) + (way == MobWay::Hop ? flat(T->m.v) * .18f : way == MobWay::Spit ? flat(T->m.v) * (kSpitFly * .5f) : V3{}); face(b.aim - b.p, way == MobWay::Heavy ? 2.2f : 9.f); } if (way == MobWay::Fly) b.v = damp(b.v, V3{0, 0, .9f} - yawDir(b.yaw) * 1.2f, 5, dt); if (b.t < D.windup / pace) break; to(MobSt::Strike);
		if (way == MobWay::Hop) { const V3 d = clampLen(flat(b.aim - b.p), 4.6f); b.v = d * (1 / .42f) + V3{0, 0, 3.15f}; b.ground = false; face(d, 99); } else if (way == MobWay::Fly) { const V3 d = norm(b.aim - b.p); b.aim = d; b.v = d * 13.5f; }
		else if (way == MobWay::Dash) { b.v = yawDir(b.yaw) * 8.5f; for (size_t i = 0; i < players.size(); ++i) { Player& P = players[i]; const V3 e = P.m.p - b.p; if (P.used && len(flat(e)) < 2.9f + b.r() - D.r && std::fabs(e.z) < 1.6f && dot(norm(flat(e)), yawDir(b.yaw)) > .25f) maul(b.p, foeLevel(b), int(i), b.harm(), yawDir(b.yaw), 6); } }
		else if (way == MobWay::Spit) { const V3 from = b.p + V3{0, 0, b.h()}; b.aim = from + clampLen(flat(b.aim - from), D.reach + 2) + V3{0, 0, b.aim.z - from.z}; emit(EvKind::Effect, -1, from, "wesen.wurf", D.key, kSpitFly, b.aim - from); } // fliegt kSpitFly Sekunden, platzt in Strike
		else { const float gr = b.size(); const V3 c = b.p + yawDir(b.yaw) * (1.5f * gr); for (size_t i = 0; i < players.size(); ++i) { Player& P = players[i]; if (P.used && dist(flat(P.m.p), flat(c)) < 3.7f * gr && std::fabs(P.m.p.z - b.p.z) < 1.2f && P.m.p.z - b.p.z < .75f) maul(b.p, foeLevel(b), int(i), b.harm(), norm(flat(P.m.p - b.p), yawDir(b.yaw)), 9); } }
		break;
	case MobSt::Strike:
		if (way == MobWay::Hop) { bite(.78f + b.r() - D.r); if ((b.ground && b.t > .12f) || b.t > 1.2f) to(MobSt::Recover); } else if (way == MobWay::Fly) { b.v = b.aim * 13.5f; bite(.95f + b.r() - D.r); if (b.t > D.strike || b.p.z < world.ground(b.p) + .7f) to(MobSt::Recover); }
		else if (way == MobWay::Spit) { if (!b.bit && b.t >= kSpitFly) { b.bit = true; emit(EvKind::Effect, -1, b.aim, "wesen.platzt", D.key, kSpitR); for (size_t i = 0; i < players.size(); ++i) { Player& P = players[i]; if (P.used && distXY(P.m.p, b.aim) < kSpitR && std::fabs(P.m.p.z - b.aim.z) < 1.8f) maul(b.aim, foeLevel(b), int(i), b.harm(), norm(flat(P.m.p - b.aim), yawDir(b.yaw)), 5); } } if (b.t > D.strike) to(MobSt::Recover); }
		else if (b.t > D.strike) to(MobSt::Recover); break;
	case MobSt::Recover:
		if (way == MobWay::Fly) { const float gz = world.ground(b.p); b.v = damp(b.v, V3{0, 0, clampf((gz + 1.25f - b.p.z) * 3, -2.f, 2.f)}, 5, dt); } if (b.t > D.recover) { b.cool = mobRng.range(.7f, 2.1f) * (way == MobWay::Heavy ? .6f : 1.f); to(T ? MobSt::Chase : MobSt::Roam); } break;
	default: break;
	}
	b.stuck = std::max(0.f, b.stuck - dt * .5f); moveMob(b, dt);
}
bool Game::mobSpot(V3 c, float r0, float r1, V3& o) {
	const bool vale = realmAt(c) == Realm::Valley; // darueber und darunter gibt es keinen Boden aus terrain: dort zaehlt, was der Strahl trifft
	for (int k = 0; k < 12; ++k) { const float a = mobRng.range(0, kTau), r = mobRng.range(r0, r1); V3 q = c + V3{std::cos(a), std::sin(a), 0} * r; if (vale) { if (!inLand(q.x, q.y, 14) || Terrain::inVolume(q.x, q.y)) continue; q.z = world.terrain.height(q.x, q.y); } if (std::fabs(q.z - c.z) > 7) continue; const RayHit h = vale ? world.col.ray(q + V3{0, 0, 3.f}, {0, 0, -1}, 3.6f) : world.col.ray(q + V3{0, 0, 5.f}, {0, 0, -1}, 12.f); if (!h.hit || (h.flags & kTriFahrt) || h.n.z < .78f || (vale && std::fabs(h.p.z - q.z) > .4f)) continue; if (!vale) q.z = h.p.z; if (world.waterAt(q + V3{0, 0, .1f}).z > q.z - .1f || refuge(q) > .05f || world.shelter(q + V3{0, 0, .4f}) > .3f || nightBarred(q)) continue; o = h.p; return true; } return false;
}
void Game::spawnNight(float dt) {
	if (!mobHour() || peaceful || lureWave() > 0) return; mobT -= dt; if (mobT > 0) return; mobT = mobRng.range(8, 14); int n = 0; for (const Player& p : players) n += p.used; if (!n) return; const Player* P = nullptr; int k = int(mobRng.next() % uint32_t(n)); for (const Player& p : players) if (p.used && k-- == 0) P = &p; if (!P || P->fight.down > 0) { mobT = 4; return; }
	const int reg = regionAt(P->m.p); const MobKind own = nightOf(reg, 0); const bool wild = own != MobKind::Count; /* draussen, in Elysara und in Umbrael wohnen eigene Wesen; hinter den Portalen keine */ if ((!wild && realmAt(P->m.p) != Realm::Valley) || world.shelter(P->m.p + V3{0, 0, .4f}) > .5f || std::fabs(P->m.p.z - world.ground(P->m.p + V3{0, 0, .5f})) > 9 || nightBarred(P->m.p) || mod.kopfgeld.ruhig(P->m.p) || P->m.mit /* auf dem Himmelswal ist Ruhe */) { mobT = 4; return; }
	const int cap = 3 + 2 * n, free = cap - int(mobs.size()); if (free <= 0) return; const float seen = f.get("nacht.frei"); int mahre = 0; for (const Mob& b : mobs) mahre += b.heavy(); const float r = mobRng.f(); MobKind kind = seen >= 7 && r < .28f && mahre < (n > 2 ? 2 : 1) ? MobKind::Stone : seen >= 2 && r < .62f ? MobKind::Moth : MobKind::Soot;
	if (wild) { kind = nightOf(reg, r < .55f ? 0 : 1); if (mobDef(kind).way == MobWay::Heavy && mahre >= (n > 2 ? 2 : 1)) kind = nightOf(reg, kind == own ? 1 : 0); if (mobDef(kind).way == MobWay::Heavy && mahre >= (n > 2 ? 2 : 1)) { mobT = 5; return; } } // die alten drei bleiben im Tal
	V3 at; if (!mobSpot(P->m.p, 15, 27, at)) { mobT = 2.5f; return; }
	const MobWay way = mobDef(kind).way; const int group = std::min(free, !wild ? (kind == MobKind::Soot ? 3 : kind == MobKind::Moth ? 1 + int(seen >= 10) : 1) : way == MobWay::Hop ? 3 : way == MobWay::Dash ? 2 : way == MobWay::Fly ? 1 + int(mobRng.f() < .5f) : 1); for (int i = 0; i < group; ++i) { V3 q = at; if (i && !mobSpot(at, .8f, 2.6f, q)) continue; spawnMob(kind, q); }
}
void Game::tickLoot(float dt) {
	for (Loot& l : loot) { if (!fernDa(l.p)) continue; /* liegt an einem Ort, wo gerade niemand ist */ l.t += dt; int best = -1; float bd = 6.5f; if (l.t > .7f) for (size_t i = 0; i < players.size(); ++i) if (players[i].used && players[i].fight.down <= 0) if (const float d = dist(players[i].m.p + V3{0, 0, .9f}, l.p); d < bd) { bd = d; best = int(i); }
		if (best >= 0) { Player& P = players[size_t(best)]; const V3 d = P.m.p + V3{0, 0, .9f} - l.p; l.v = damp(l.v, norm(d) * mix(13.f, 5.f, sat(bd / 6.5f)) + P.m.v * .7f, 7, dt); l.p += l.v * dt; if (bd < .55f + len(l.v) * dt) { l.kind |= 128; const int k = l.kind & 127; f.add(lootItem(k), 1); if (k == 0) P.fight.light = std::min(maxLight(), P.fight.light + .5f); emit(EvKind::Effect, -1, l.p, "beute", lootItem(k), float(best)); } continue; }
		l.v.z -= 9 * dt; l.p += l.v * dt; const RayHit h = world.col.ray(l.p + V3{0, 0, .5f}, {0, 0, -1}, .95f); if (h.hit && l.p.z < h.p.z + .38f && l.v.z < 0) { l.p.z = h.p.z + .38f; l.v = {l.v.x * .4f, l.v.y * .4f, l.v.z < -1.5f ? -l.v.z * .35f : 0.f}; } if (l.p.z < grundlos(l.p)) l.t = 1e3f; }
	loot.erase(std::remove_if(loot.begin(), loot.end(), [](const Loot& l) { return (l.kind & 128) || l.t > 240; }), loot.end());
}
void Game::tickFight(float dt) {
	for (size_t i = 0; i < players.size(); ++i) if (players[i].used) tickFighter(int(i), dt); tickCrescents(dt);
	if (!authority) { for (Mob& b : mobs) { b.t += dt; b.flash += dt; b.age += dt; b.p = damp(b.p, b.np + b.nv * std::min(b.age, .25f), 16, dt); b.yaw = wrapPi(b.yaw + wrapPi(b.nyaw - b.yaw) * (1 - std::exp(-12 * dt))); } for (Loot& l : loot) { l.t += dt; l.p += l.v * dt; } return; }
	if (hour > 19.2f && !f.has("nacht.hinweis") && !peaceful) { f.set("nacht.hinweis", 1); emit(EvKind::Step, -1, kCarp, "Es wird dunkel", "Mit der Nacht kommen Wesen, die Licht fressen. In der Zimmerei hängt eine Klinge an der Wand."); }
	tickLure(dt); spawnNight(dt); const int n = std::max(1, int(std::ceil(dt / .034f))); for (int i = 0; i < n; ++i) for (size_t k = 0; k < mobs.size(); ++k) tickMob(mobs[k], dt / float(n)); mobs.erase(std::remove_if(mobs.begin(), mobs.end(), [](const Mob& b) { return b.st == MobSt::Fade && b.t > 1.1f; }), mobs.end()); tickLoot(dt);
}

} // namespace aether
