// Die acht Waffenarten: Zuege, Folgen, Geschosse, Felder, Abwehr
#include "spiel.h"
#include <set>

namespace {
const V3 kYard{-29.0f, 29.5f, 0}; // vor der Eichenpuppe, Blick nach Osten
void wield(Game& g, Arm a, int level = 20) { g.mod.rpg.grant(g, 0, level); Pack& p = g.mod.tasche.grant(g, 0); Gear q; q.def = std::string("arm.") + armKey(a); q.level = level; q.plus = 3; q.rar = Rarity::Rare; p.on[0] = g.mod.tasche.put(g, 0, q); p.hand = 0; }
Game& yard(Arm a, float back = 0, int level = 20) { Game& g = fresh(); wield(g, a, level); V3 p = kYard - V3{back, 0, 0}; p.z = g.world.ground(p + V3{0, 0, 40}); tp(g, p, 0); g.players[0].aim = norm(puppetSpot(g, 1) + V3{0, 0, 1.1f} - p - V3{0, 0, 1.25f}); g.players[0].eye = p + V3{0, 0, 1.25f}; run(g, .2f); g.events.clear(); g.mod.puppen.at = {}; return g; }
void beat(Game& g, const FightKeys& k) { g.fightKeys(0, k, 1 / 60.f); g.players[0].m.events.clear(); g.events.clear(); g.tick(1 / 60.f); }
float sum(const Game& g, int i = 1) { return g.mod.puppen.at[size_t(i)].sum; }
}

TEST(waffen_tafel, "Waffen: jede Art hat ihre Zuege, Kennungen sind einmalig, Zeiten passen ins Netz") {
	std::set<std::string> keys; int n = 0; for (int a = 0; a < int(Arm::Count); ++a) for (int b = 0; b < int(Blow::Count); ++b) {
		const Strike s = blowOf(Arm(a), Blow(b)); if (s == Strike::None) { CHECK(b >= 3 && b <= 4, "%s fehlt Zug %d", armKey(Arm(a)), b); continue; } const StrikeDef& d = strikeDef(s); ++n; CHECK(keys.insert(d.key).second, "Kennung doppelt: %s", d.key); CHECK(*d.name && d.windup >= .02f && d.active >= .04f && d.windup + d.active + d.recover < 3.1f, "%s: Zeiten", d.key); CHECK(armOf(s) == Arm(a) && blowKind(s) == Blow(b) && strikeValid(int(s)), "%s: Zuordnung", d.key); }
	printf("  %d Zuege\n", n); CHECK(n > 85, "nur %d Zuege", n); for (int k : {0, 8, 15, 19, 20, 200, 255}) CHECK(!strikeValid(k), "Nummer %d gilt", k);
}
TEST(waffen_folge, "Waffen: die Folge laeuft durch und beginnt von vorn, Lage waehlt den Zug") {
	for (int a = 0; a < int(Arm::Count); ++a) { Game& g = yard(Arm(a)); FightState& F = g.players[0].fight; std::vector<int> seen; uint8_t c = F.count; for (int i = 0; i < 60 * 9 && seen.size() < 7; ++i) { FightKeys k; k.light = i % 5 == 0; g.players[0].m.stamina = 1; beat(g, k); if (F.count != c) { c = F.count; seen.push_back(int(blowKind(F.cur))); } }
		int links = 3; if (blowOf(Arm(a), Blow::L4) != Strike::None) links = blowOf(Arm(a), Blow::L5) != Strike::None ? 5 : 4; CHECK(seen.size() == 7, "%s: nur %d Zuege", armKey(Arm(a)), int(seen.size())); for (size_t i = 0; i < seen.size(); ++i) CHECK(seen[i] == int(i) % links, "%s: Zug %d ist %d", armKey(Arm(a)), int(i), seen[i]);
		run(g, 1.5f); g.players[0].in.dash = true; g.players[0].in.wish = {1, 0, 0}; g.tick(1 / 60.f); g.players[0].in = {}; FightKeys k; k.light = true; beat(g, k); CHECK(blowKind(F.cur) == Blow::Roll, "%s: aus dem Windsprung", armKey(Arm(a))); run(g, 2); k = {}; k.heavy = k.heavyHeld = true; beat(g, k); beat(g, {}); CHECK(F.cur == blowOf(Arm(a), Blow::Heavy), "%s: schwerer Zug", armKey(Arm(a))); run(g, 2.5f);
		k = {}; k.heavyHeld = true; k.heavy = true; beat(g, k); k.heavy = false; for (int i = 0; i < 50; ++i) beat(g, k); beat(g, {}); CHECK(F.cur == blowOf(Arm(a), Blow::Charged), "%s: geladener Zug", armKey(Arm(a))); }
}
TEST(waffen_wirkung, "Waffen: jeder Zug trifft sein Ziel, und nur mit Schaden") {
	for (int a = 0; a < int(Arm::Count); ++a) for (int b = 0; b < int(Blow::Count); ++b) { const Strike s = blowOf(Arm(a), Blow(b)); if (s == Strike::None) continue; const StrikeDef& d = strikeDef(s); Game& g = yard(Arm(a), d.kind == Reach::Shot ? 5.f : 0.f); Player& P = g.players[0]; P.fight.glow = 1; if (d.kind == Reach::Drop) { P.m.p.z += 4; P.m.mode = Move::Air; P.m.p.x += .3f; }
		float got = 0; CHECK(g.beginStrike(0, s, {1, 0, 0}, true), "%s beginnt nicht", d.key); for (int i = 0; i < 60 * 7; ++i) { g.events.clear(); g.tick(1 / 60.f); got = std::max(got, sum(g)); } printf("  %-10s %.2f\n", d.key, double(got)); CHECK(got > .3f, "%s trifft die Puppe nicht", d.key); CHECK(P.fight.glow <= 1 - glowCost(s) + .3f, "%s verbraucht keinen Glanz", d.key); }
}
TEST(waffen_gleichgewicht, "Waffen: die Arten sind gleich stark, jede auf ihre Weise") {
	float lo = 1e9f, hi = 0; for (int a = 0; a < int(Arm::Count); ++a) { Game& g = yard(Arm(a)); float t = 0; int breath = 0; for (; t < 14; t += 1 / 60.f) { FightKeys k; k.light = int(t * 60) % 4 == 0; breath += g.players[0].m.stamina < .05f; beat(g, k); } const float dps = sum(g) / 14; lo = std::min(lo, dps); hi = std::max(hi, dps); printf("  %-7s %.2f je Sekunde, %.1f s ausser Atem\n", armKey(Arm(a)), double(dps), breath / 60.0); }
	CHECK(lo > 1.8f && hi < lo * 1.7f, "Spanne %.2f bis %.2f", double(lo), double(hi));
}
TEST(waffen_geschosse, "Waffen: Pfeile und Kugeln enden an Waenden und treffen im Flug nur einmal") {
	Game& g = yard(Arm::Bow, 9); Player& P = g.players[0]; g.beginStrike(0, blowOf(Arm::Bow, Blow::Heavy), {1, 0, 0}, true); bool flew = false; int n = 0; float last = 0; for (int i = 0; i < 240; ++i) { g.events.clear(); g.tick(1 / 60.f); flew |= !g.mod.waffen.shots.empty(); if (sum(g) > last + .01f) { ++n; last = sum(g); } } CHECK(flew && n == 1, "Pfeil fliegt %d, Treffer %d", int(flew), n);
	tp(g, kCarp + V3{0, -1, .1f}, 0); run(g, .3f); for (int i = 0; i < 16; ++i) { P.aim = yawDir(float(i) * kTau / 16); P.eye = P.m.p + V3{0, 0, 1.25f}; g.beginStrike(0, blowOf(Arm::Bow, Blow::Charged), P.aim, true); for (int k = 0; k < 70; ++k) { g.tick(1 / 60.f); for (const ArmShot& s : g.mod.waffen.shots) { const V3 q = s.p - s.from; const RayHit h = g.world.col.ray(s.from, norm(q), std::max(0.f, len(q) - .1f)); CHECK(!h.hit, "Pfeil %d geht durch eine Wand", i); } } }
}
TEST(waffen_abwehr, "Waffen: Block haelt von vorn und kostet Atem, Parade wirft den Angreifer zurueck") {
	Game& g = yard(Arm::Sword); g.f.set("p.tester.klinge", 1); Player& P = g.players[0]; FightState& F = P.fight; FightKeys k; k.block = true; for (int i = 0; i < 30; ++i) beat(g, k); CHECK(F.guard > kParry, "Abwehr steht nicht"); Bite b; b.n = 1; b.at = P.m.p + V3{2, 0, 0}; b.dir = {-1, 0, 0}; b.push = 6; const float l = F.light, st = P.m.stamina; CHECK(g.bite(0, b) == Took::Blocked && F.light < l && F.light > l - .4f && P.m.stamina < st - .05f, "Block: %.2f statt %.2f", double(F.light), double(l));
	run(g, .01f); F.safe = 0; F.guard = 1; b.at = P.m.p - V3{2, 0, 0}; b.dir = {1, 0, 0}; CHECK(g.bite(0, b) == Took::Hurt, "von hinten geblockt"); for (int i = 0; i < 90; ++i) beat(g, {}); F.safe = 0; Mob* m = g.spawnMob(MobKind::Soot, P.m.p + V3{1.5f, 0, 0}); m->st = MobSt::Windup; beat(g, k); b.at = g.mobs[0].p; b.dir = {-1, 0, 0}; const float glow = F.glow; CHECK(g.bite(0, b) == Took::Parried && g.mobs[0].st == MobSt::Stagger && F.glow > glow + .2f, "Parade");
	for (int i = 0; i < 90; ++i) beat(g, {}); F.safe = 0; for (int i = 0; i < 30; ++i) beat(g, k); P.m.stamina = .03f; F.light = 5; F.safe = 0; b.at = P.m.p + V3{2, 0, 0}; CHECK(g.bite(0, b) == Took::Blocked && F.guard < 0 && F.light < 4.7f, "Abwehr bricht nicht ohne Atem"); F.safe = 0; F.guard = 1; b.block = false; CHECK(g.bite(0, b) == Took::Hurt, "Unblockbares geblockt");
}
TEST(waffen_fertigkeiten, "Waffen: Fertigkeiten kommen mit der Stufe und brauchen Glanz") {
	for (int a = 0; a < int(Arm::Count); ++a) for (int i = 0; i < 3; ++i) { if (a == 0 && i == 2) continue; Game& g = yard(Arm(a), 4, kSkillLevel[i]); FightState& F = g.players[0].fight; FightKeys k; k.skill = i + 1; const Strike s = blowOf(Arm(a), Blow(int(Blow::F1) + i)); F.glow = glowCost(s) - .05f; beat(g, k); CHECK(F.cur == Strike::None, "%s ohne Glanz", strikeDef(s).key); F.glow = 1; beat(g, k); CHECK(F.cur == s && std::fabs(F.glow - (1 - glowCost(s))) < .02f, "%s: Glanz %.2f", strikeDef(s).key, double(F.glow)); if (i) { Game& h = yard(Arm(a), 4, kSkillLevel[i] - 1); h.players[0].fight.glow = 1; beat(h, k); CHECK(h.players[0].fight.cur == Strike::None, "%s zu frueh", strikeDef(s).key); } }
}
TEST(waffen_eigenheiten, "Waffen: Sense heilt und holt heran, Hammer wirft um, Waffenwechsel wechselt die Zuege") {
	Game& g = yard(Arm::Scythe, 6); Player& P = g.players[0]; P.fight.light = 2; Mob* m = g.spawnMob(MobKind::Stone, P.m.p + V3{3.2f, 0, 0}); m->st = MobSt::Chase; m->cool = 99; m->hp = 99; const float l = P.fight.light; g.beginStrike(0, blowOf(Arm::Scythe, Blow::Heavy), {1, 0, 0}, false); float vx = 0; for (int i = 0; i < 40; ++i) { P.fight.calm = 0; g.tick(1 / 60.f); vx = std::min(vx, g.mobs[0].v.x); } CHECK(P.fight.light > l + .08f, "Ernte heilt nicht: %.2f", double(P.fight.light)); CHECK(vx < -.3f, "zieht nicht heran: %.2f", double(vx));
	Pack& q = g.mod.tasche.grant(g, 0); Gear b; b.def = "arm.hammer"; b.level = 20; q.on[1] = g.mod.tasche.put(g, 0, b); CHECK(g.mod.waffen.arm(g, 0) == Arm::Scythe, "falsche Hand"); Order o; o.k = Ord::Mod; o.s = "tasche.hand"; CHECK(g.order(0, o) && g.mod.waffen.arm(g, 0) == Arm::Hammer, "Wechsel"); run(g, 1); FightKeys k; k.light = true; beat(g, k); CHECK(armOf(P.fight.cur) == Arm::Hammer, "nach dem Wechsel schlaegt die alte Waffe");
}
