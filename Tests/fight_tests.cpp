// Nachtwache: Windsprung, Hiebe, Nachtwesen, Beute
#include "spiel.h"
#include "Aether/Quest.h"

static const V3 kArena{46, -13, 0}; // Erlenrain: offene Wiese suedlich des Bachwegs
static V3 ground(const Game& g, float x, float y) { return {x, y, g.world.terrain.height(x, y)}; }
static Game& night(bool blade = true) { Game& g = fresh(); g.hour = 22; g.hoursPerSec = 0; g.peaceful = false; if (blade) g.f.set("p.tester.klinge", 1); tp(g, ground(g, kArena.x, kArena.y)); g.players[0].aim = {1, 0, 0}; return g; }
static void hush(Game& g) { g.f.set("nacht.hinweis", 1); } 
static Mob* put(Game& g, MobKind k, float d, float a = 0) { const V3 p = g.players[0].m.p + yawDir(g.players[0].m.yaw + a) * d; Mob* b = g.spawnMob(k, ground(g, p.x, p.y)); b->st = MobSt::Chase; b->cool = 99; return b; }
static bool near(float a, float b, float e = .06f) { return std::fabs(a - b) <= e; }
static bool effect(const Game& g, const char* a) { for (const GameEvent& e : g.events) if (e.kind == EvKind::Effect && e.a == a) return true; return false; }
static void calm(Game& g) { for (Mob& b : g.mobs) b.cool = 99; }

TEST(kampf_windsprungweiteundschutz, "Kampf: Windsprung traegt weit und schuetzt") {
	Game& g = night(); g.peaceful = true; Mover& m = g.players[0].m; const V3 a = m.p; g.players[0].in.wish = {1, 0, 0}; g.players[0].in.dash = true; g.tick(1 / 60.f); g.players[0].in.dash = false; CHECK(m.dashT < .05f, "Windsprung beginnt nicht");
	for (int i = 0; i < 12; ++i) g.tick(1 / 60.f); const float d = distXY(m.p, a); CHECK(d > 3.6f && d < 6.f, "Windsprung %.2f m", d); CHECK(m.grounded(), "nach dem Sprung nicht am Boden");
	bool ev = false; for (const MoveEvent& e : m.events) ev |= e.e == Ev::Dash; CHECK(ev, "kein Ereignis"); CHECK(m.stamina < 1, "kostet keine Ausdauer");
	// Schutz: ein Biss mitten im Sprung geht ins Leere und laedt den Glanz
	g.players[0].in = {}; run(g, 1); g.players[0].in.dash = true; g.tick(1 / 60.f); g.players[0].in.dash = false; const float l = g.players[0].fight.light; g.wound(0, 1, {1, 0, 0}, 5); CHECK(g.players[0].fight.light == l, "im Windsprung getroffen"); CHECK(g.players[0].fight.glow > .2f, "knappes Ausweichen laedt nicht"); CHECK(effect(g, "ausgewichen"), "kein Zeichen fuers Ausweichen");
	run(g, 1); g.wound(0, 1, {1, 0, 0}, 5); CHECK(near(g.players[0].fight.light, l - 1), "ohne Sprung nicht getroffen: %.2f", g.players[0].fight.light);
}
TEST(kampf_windsprunginderlufteinmal, "Kampf: Windsprung in der Luft genau einmal") {
	Game& g = night(); g.peaceful = true; Mover& m = g.players[0].m; auto count = [&] { int n = 0; m.events.clear(); m.teleport(ground(g, kArena.x, kArena.y) + V3{0, 0, 14}, 0); m.dashT = 10; m.dashLeft = 1; g.players[0].in = {}; for (int i = 0; i < 60; ++i) { g.players[0].in.dash = i % 20 == 5; g.tick(1 / 60.f); } for (const MoveEvent& e : m.events) n += e.e == Ev::Dash; return n; };
	CHECK(count() == 1, "in der Luft genau einmal"); g.f.set("a.windsohlen", 1); m.teleport(ground(g, kArena.x, kArena.y), 0); run(g, 1); CHECK(m.dashLeft == 2, "Windsohlen laden nicht zwei"); m.events.clear(); int n = 0; m.p.z += 14; m.mode = Move::Air; for (int i = 0; i < 60; ++i) { g.players[0].in.dash = i % 20 == 5; g.tick(1 / 60.f); } for (const MoveEvent& e : m.events) n += e.e == Ev::Dash; CHECK(n == 2, "Windsohlen: %d statt zwei Spruenge", n);
}
TEST(kampf_windsprungdurchkeinewand, "Kampf: Windsprung geht durch keine Wand") {
	Game& g = night(); g.peaceful = true; Mover& m = g.players[0].m; int bad = 0, n = 0; // von aussen gegen jedes Haus, aus allen Richtungen; geprueft wird jeder Schritt einzeln
	for (const V3& c : {kCarp, kStore, kMill, kHome, kPott}) for (int i = 0; i < 16; ++i) { const V3 d = yawDir(kTau * float(i) / 16); V3 p = c - d * 9.5f; p.z = g.world.terrain.height(p.x, p.y); if (g.world.shelter(p + V3{0, 0, .5f}) > .4f) continue; tp(g, p, yawOf(d)); run(g, .3f); ++n;
		for (int k = 0; k < 110; ++k) { g.players[0].in.wish = d; g.players[0].in.dash = k % 28 == 2; const V3 a = m.p; g.tick(1 / 60.f); const V3 q = m.p - a; for (float h : {.8f, 1.3f}) if (len(flat(q)) > .02f) { const RayHit r = g.world.col.ray(a + V3{0, 0, h}, norm(flat(q)), len(flat(q))); if (r.hit && std::fabs(r.n.z) < .3f) { ++bad; printf("  Haus %.0f %.0f Richtung %d bei %.2f %.2f\n", c.x, c.y, i, m.p.x, m.p.y); } } } }
	CHECK(n > 40, "nur %d Anlaeufe", n); CHECK(bad == 0, "%d mal durch eine Wand gesprungen", bad);
}
TEST(kampf_ohneklingekeinhieb, "Kampf: ohne Klinge kein Hieb") {
	Game& g = night(false); g.fightInput(0, true, true, false, 1 / 60.f); CHECK(g.players[0].fight.cur == Strike::None, "Hieb ohne Klinge"); CHECK(!g.events.empty() && g.events.back().kind == EvKind::Toast, "kein Hinweis auf die Klinge");
	CHECK(step(g, kCarp + V3{3.7f, -1.7f, 0}, "klinge.nehmen"), "Klinge nicht zu nehmen"); CHECK(g.hasBlade(0), "Klinge nicht eingesteckt"); std::vector<Interact> b; g.interacts(0, b); for (const Interact& i : b) CHECK(i.id != "klinge.nehmen", "Klinge zweimal zu nehmen"); g.players[0].aim = {1, 0, 0}; g.fightInput(0, true, true, false, 1 / 60.f); CHECK(g.players[0].fight.cur == Strike::Cut1, "kein Hieb mit Klinge");
	const std::string s = g.save(); g.f.set("p.tester.klinge", 0); std::string e; CHECK(g.load(s, &e), "%s", e.c_str()); CHECK(g.hasBlade(0), "Klinge fehlt im Spielstand");
}
static Strike press(Game& g, bool held = false, bool wave = false) { g.fightInput(0, !wave, held, wave, 1 / 60.f); g.tick(1 / 60.f); return g.players[0].fight.cur; }
static void idle(Game& g, float s, bool held = false) { for (float t = 0; t < s; t += 1 / 60.f) { g.fightInput(0, false, held, false, 1 / 60.f); g.tick(1 / 60.f); } }
TEST(kampf_dreierfolgeundvormerken, "Kampf: Dreierfolge und Vormerken") {
	Game& g = night(); hush(g); g.peaceful = true; FightState& F = g.players[0].fight; CHECK(press(g) == Strike::Cut1, "erster Hieb"); idle(g, .1f); press(g); idle(g, .22f); CHECK(F.cur == Strike::Cut2, "zweiter Hieb nicht vorgemerkt: %d", int(F.cur)); idle(g, .1f); press(g); idle(g, .25f); CHECK(F.cur == Strike::Cut3, "dritter Hieb: %d", int(F.cur)); idle(g, 2); CHECK(F.cur == Strike::None && F.count == 3, "Folge endet nicht"); CHECK(press(g) == Strike::Cut1, "Folge beginnt nicht neu");
}
TEST(kampf_trefferunderloesung, "Kampf: Treffer, Erloesung, Beute") {
	Game& g = night(); hush(g); g.mobs.clear(); g.mobT = 1e3f; put(g, MobKind::Soot, 1.9f); Player& P = g.players[0]; const float hp = g.mobs[0].hp; press(g); idle(g, .25f); calm(g); CHECK(!g.mobs.empty() && g.mobs[0].hp < hp, "Hieb trifft nicht"); CHECK(effect(g, "klinge.treffer"), "kein Trefferzeichen"); CHECK(P.fight.glow > .03f, "Treffer laedt keinen Glanz");
	bool dead = false; for (int i = 0; i < 400 && !dead; ++i) { calm(g); if (!g.mobs.empty()) { P.aim = norm(flat(g.mobs[0].p - P.m.p)); P.in.wish = dist(g.mobs[0].p, P.m.p) > 2 ? P.aim : V3{}; } g.fightInput(0, i % 12 == 0, false, false, 1 / 60.f); g.tick(1 / 60.f); dead = effect(g, "wesen.frei"); } CHECK(dead, "Russling nicht zu besiegen"); CHECK(!g.loot.empty(), "keine Beute");
	P.in = {}; const float before = g.f.get("lichtsplitter"); for (int i = 0; i < 300 && !g.loot.empty(); ++i) { const V3 q = g.loot[0].p - P.m.p; P.in.wish = len(flat(q)) > 4 ? norm(flat(q)) : V3{}; g.tick(1 / 60.f); } CHECK(g.loot.empty(), "Beute bleibt liegen"); CHECK(g.f.get("lichtsplitter") > before, "kein Splitter im Vorrat"); CHECK(g.f.get("nacht.frei") == 1, "nicht gezaehlt"); run(g, 1.5f); CHECK(g.mobs.empty(), "Wesen verblasst nicht");
}
TEST(kampf_allehiebetreffen, "Kampf: jede Fertigkeit trifft") { // jede Fertigkeit in ihrer Lage, gemessen am zaehen Steinmahr
	for (int k = 0; k < 5; ++k) { Game& g = night(); hush(g); g.mobs.clear(); g.mobT = 1e3f; Player& P = g.players[0]; Strike want = Strike::None; Mob* b = nullptr;
		if (k == 0) { want = Strike::Thrust; b = put(g, MobKind::Stone, 8); P.in.wish = {1, 0, 0}; P.in.dash = true; g.tick(1 / 60.f); P.in.dash = false; run(g, .15f, 1 / 60.f); press(g); }
		else if (k == 1) { want = Strike::Spin; b = put(g, MobKind::Stone, 2.4f, 2.6f); press(g, true); idle(g, 1.1f, true); g.fightInput(0, false, false, false, 1 / 60.f); }
		else if (k == 2) { want = Strike::Plunge; b = put(g, MobKind::Stone, 2.5f); P.m.p.z += 5; P.m.mode = Move::Air; for (Mob& q : g.mobs) q.p.x += 1.8f; press(g); }
		else if (k == 3) { want = Strike::Wave; b = put(g, MobKind::Stone, 11); P.fight.glow = 1; press(g, false, true); }
		else { want = Strike::Cut3; b = put(g, MobKind::Stone, 2.2f); P.fight.last = Strike::Cut2; P.fight.chain = 1; press(g); }
		(void)b; CHECK(P.fight.cur == want, "%s statt %s", strikeDef(P.fight.cur).key, strikeDef(want).key); const float hp = g.mobs[0].hp; P.in = {}; idle(g, 1.4f); CHECK(!g.mobs.empty() && g.mobs[0].hp <= hp - strikeDef(want).dmg + .01f, "%s: %.1f von %.1f", strikeDef(want).key, g.mobs[0].hp, hp); if (want == Strike::Wave) CHECK(P.fight.glow < .5f, "Welle verbraucht keinen Glanz"); if (want == Strike::Spin) CHECK(g.mobs[0].hp <= hp - 2.9f, "Wirbel trifft nur einmal"); CHECK(P.m.grounded(), "%s endet nicht am Boden", strikeDef(want).key); }
	Game& g = night(); hush(g); press(g, false, true); CHECK(g.players[0].fight.cur == Strike::None, "Lichtwelle ohne Glanz");
}
TEST(kampf_wesengreifenanunddienachtnimmtnichts, "Kampf: Wesen greifen an, die Nacht nimmt nichts") {
	for (int k = 0; k < kLootKinds; ++k) { Game& g = night(); hush(g); g.mobs.clear(); g.mobT = 1e3f; g.f.set("garn", 5); Mob* b = put(g, MobKind(k), 7); b->cool = 0; bool hit = false; float first = 0; for (int i = 0; i < 1200 && !hit; ++i) { g.tick(1 / 60.f); hit = effect(g, "getroffen"); first += 1 / 60.f; } CHECK(hit, "%s trifft nie", mobDef(MobKind(k)).name); CHECK(g.players[0].fight.light < kLights, "kein Licht verloren"); CHECK(first > mobDef(MobKind(k)).windup, "%s ohne Ansage", mobDef(MobKind(k)).name); CHECK(len(flat(g.players[0].m.v)) > .5f || g.players[0].m.driveT > 0, "kein Rueckstoss");
		if (k) continue; bool down = false, home = false; for (int i = 0; i < 60 * 90 && !home; ++i) { g.events.clear(); g.mobT = 1e3f; if (g.players[0].fight.light < 5 && !down) g.players[0].fight.calm = 0; for (Mob& q : g.mobs) q.cool = std::min(q.cool, .3f); g.tick(1 / 60.f); down |= g.players[0].fight.down > 0; home |= effect(g, "heim"); } CHECK(down && home, "Niederlage fuehrt nicht heim"); CHECK(distXY(g.players[0].m.p, kSquare) < 9, "nicht am Dorfplatz"); CHECK(near(g.players[0].fight.light, g.maxLight()), "Licht nicht zurueck"); CHECK(g.f.get("garn") == 5, "Vorrat angetastet"); run(g, 2); CHECK(g.players[0].fight.down <= 0, "bleibt liegen"); }
}
TEST(kampf_laternenscheinhaeltfern, "Kampf: Laternenschein haelt Wesen fern") {
	Game& g = night(); hush(g); g.mobs.clear(); g.mobT = 1e3f; tp(g, kSquare + V3{0, -3, 0}); CHECK(g.refuge(g.players[0].m.p) > .9f, "Dorfplatz ist kein Schutz"); for (int i = 0; i < 6; ++i) { V3 o; if (g.refuge(o = ground(g, kSquare.x + 19 * std::cos(float(i)), kSquare.y + 19 * std::sin(float(i)))) < .1f) { Mob* b = g.spawnMob(MobKind(i % 3), o); b->st = MobSt::Chase; b->cool = 0; } } CHECK(g.mobs.size() >= 3, "zu wenige Plaetze im Dunkeln");
	float worst = 0; for (int i = 0; i < 60 * 25; ++i) { g.tick(1 / 60.f); for (const Mob& b : g.mobs) if (b.st != MobSt::Fade) worst = std::max(worst, 19.f - distXY(b.p, kSquare)); } CHECK(!effect(g, "getroffen"), "am Dorfplatz getroffen"); CHECK(worst < 7, "Wesen bis %.1f m an den Platz", 19 - worst);
}
TEST(kampf_nachtundmorgen, "Kampf: Nacht und Morgen") {
	Game& g = night(); hush(g); g.f.set("nacht.frei", 20); g.mobT = 0; size_t most = 0; int kinds = 0; for (int i = 0; i < 30 * 150; ++i) { g.players[0].fight.safe = 1; if (i % 450 == 449) g.mobs.clear(); g.tick(1 / 30.f); most = std::max(most, g.mobs.size()); for (const Mob& b : g.mobs) kinds |= 1 << int(b.kind); } CHECK(most >= 3 && most <= 6, "%d Wesen", int(most)); CHECK(kinds == 7, "nicht alle Arten: %d", kinds); for (const Mob& b : g.mobs) { const float gz = g.world.terrain.height(b.p.x, b.p.y); CHECK(b.p.z > gz - .6f && b.p.z < gz + 12, "Wesen bei %.1f ueber Grund %.1f", b.p.z, gz); }
	g.hour = 5.6f; run(g, 2.5f); CHECK(g.mobs.empty(), "am Morgen noch %d Wesen", int(g.mobs.size())); g.hour = 12; run(g, 20); CHECK(g.mobs.empty(), "Wesen am Tag"); g.hour = 23; g.peaceful = true; run(g, 40); CHECK(g.mobs.empty(), "Wesen in friedlicher Nacht");
}
TEST(kampf_beutewirdzuausbau, "Kampf: Beute wird zu Ausbau") {
	Game& g = night(); g.f.set("lichtsplitter", 30); g.f.set("nachteisen", 9); g.f.set("schattenseide", 9); g.f.set("garn", 9); for (const char* k : {"a.schliff", "a.morgenklinge", "a.windsohlen", "a.daemmerfutter"}) { const UpgradeDef* u = upgradeDef(k); CHECK(u != nullptr, "%s fehlt", k); std::string w; CHECK(upgradeCan(g.f, *u, &w), "%s: %s", k, w.c_str()); CHECK(g.buy(0, k), "%s nicht zu kaufen", k); } CHECK(g.bladeLevel() == 2, "Klinge %d", g.bladeLevel()); CHECK(near(g.maxLight(), kLights + 2), "Futter wirkt nicht"); CHECK(g.env().dashes == 2, "Sohlen wirken nicht"); CHECK(g.f.get("lichtsplitter") == 12, "Splitter: %.0f", g.f.get("lichtsplitter"));
	hush(g); g.mobs.clear(); g.mobT = 1e3f; put(g, MobKind::Stone, 2.2f); const float hp = g.mobs[0].hp; press(g); idle(g, .4f); CHECK(near(g.mobs[0].hp, hp - 2, .01f), "Morgenklinge: %.1f statt zwei Schaden", hp - g.mobs[0].hp);
}
TEST(kampf_kraeftewirkenaufwesen, "Kampf: Kraefte wirken auf Wesen") {
	Game& g = night(); hush(g); g.mobs.clear(); g.mobT = 1e3f; put(g, MobKind::Soot, 4); const float d0 = dist(g.mobs[0].p, g.players[0].m.p); g.f.set("p.tester.kraft.wind", 1); cast(g, Power::Wind, g.mobs[0].p + V3{0, 0, .5f}, .5f); CHECK(!g.mobs.empty() && dist(g.mobs[0].p, g.players[0].m.p) > d0 + 1.f, "Wind wirft nicht zurueck: %.1f", dist(g.mobs[0].p, g.players[0].m.p));
}

static void walkWay(Game& g, const std::vector<V3>& way, const char* what) { Mover& m = g.players[0].m; for (const V3& t : way) { int k = 0; while (distXY(m.p, t) > .8f && k < 60 * 14) { g.players[0].in.wish = norm(flat(t - m.p)); g.tick(1 / 60.f); ++k; } CHECK(distXY(m.p, t) <= .8f, "%s: haengt bei %.1f %.1f vor %.1f %.1f", what, m.p.x, m.p.y, t.x, t.y); } g.players[0].in = {}; }
TEST(kampf_wachlaternen, "Kampf: Wachlaternen schuetzen den ganzen Stollenweg") {
	Game& g = night(); hush(g); g.mobs.clear(); g.mobT = 1e3f; const Polyline* way = nullptr; for (const Polyline& l : g.world.terrain.trails) if (l.id == "stollenweg") way = &l; CHECK(way != nullptr, "kein Stollenweg"); auto dark = [&] { int n = 0; for (size_t i = 0; i + 3 < way->pts.size(); ++i) { V3 p = way->pts[i].p; p.z = g.world.terrain.height(p.x, p.y); n += g.refuge(p) < .5f; } return n; }; const int d0 = dark();
	g.f.set("lichtsplitter", 8); g.f.set("bretter", 4); CHECK(g.buy(0, "a.wachlaternen"), "nicht zu kaufen"); std::string why; CHECK(!upgradeCan(g.f, *upgradeDef("a.lockfeuer"), &why), "beide Zweige der Gabelung offen"); const std::vector<V3> p = watchPosts(g.world); CHECK(p.size() >= 8, "%d Laternen", int(p.size())); CHECK(d0 > 10, "der Weg war schon hell: %d dunkle Stellen", d0); CHECK(dark() == 0, "%d Stellen ohne Schutz", dark());
	for (const V3& q : p) CHECK(g.world.shelter(q + V3{0, 0, .4f}) < .4f && !g.world.waterAt(q + V3{0, 0, .05f}).in, "Pfosten im Haus oder Bach: %.1f %.1f", q.x, q.y); std::vector<V3> w; for (size_t i = 0; i + 1 < way->pts.size(); i += 3) w.push_back(way->pts[i].p); tp(g, w[0]); walkWay(g, w, "Stollenweg");
}
TEST(kampf_lockfeuer, "Kampf: Lockfeuer ruft drei Wellen und gibt mehr zurueck") {
	Game& g = night(); hush(g); g.mobs.clear(); g.mobT = 1e3f; g.f.set("lichtsplitter", 9); g.f.set("ziegel", 2); CHECK(g.buy(0, "a.lockfeuer"), "nicht zu kaufen"); tp(g, ground(g, 57.6f, -14.9f)); walkWay(g, {ground(g, 56.3f, -17.f), ground(g, 55.6f, -17.75f)}, "zur Schale"); const V3 at = g.players[0].m.p; auto can = [&] { std::vector<Interact> b; g.interacts(0, b); for (const Interact& i : b) if (i.id == "lockfeuer") return i.enabled ? 2 : 1; return 0; };
	CHECK(can() == 2, "in Reichweite nicht zu entzuenden"); g.hour = 12; CHECK(can() == 1 && !g.lureStart(0), "am Tag zu entzuenden"); g.hour = 22; g.peaceful = true; CHECK(can() == 1, "in friedlicher Nacht"); g.peaceful = false; CHECK(g.use(0, "lockfeuer"), "laesst sich nicht entzuenden"); CHECK(g.f.get("lichtsplitter") == 0 && g.lureWave() == 1, "kostet nichts oder brennt nicht"); CHECK(can() == 0, "zweimal zu entzuenden");
	CHECK(g.refuge(at) < .5f, "das Feuer schuetzt"); int seen[4] = {}, kinds[4] = {}; size_t spoils = 0; for (int i = 0; i < 60 * 60 && g.lureWave() > 0; ++i) { g.players[0].fight.safe = 1; g.players[0].fight.light = 5; g.tick(1 / 60.f); const int w = g.lureWave(); int n = 0; for (Mob& b : g.mobs) if (b.st != MobSt::Fade) { ++n; kinds[w] |= 1 << int(b.kind); CHECK(b.lured, "fremdes Wesen"); CHECK(distXY(b.p, kLure) < 40, "Wesen zu weit weg"); if (b.t > .5f && b.st != MobSt::Rise) { g.strikeMob(b, 0, 99, {1, 0, 0}, 1); break; } } seen[w] = std::max(seen[w], n); spoils = std::max(spoils, g.loot.size()); }
	CHECK(g.lureWave() == 0 && g.f.get("lockfeuer.mal") == 1, "nicht zu Ende: Welle %d", g.lureWave()); CHECK(seen[1] >= 3 && seen[2] >= 3 && seen[3] >= 2, "Wellen: %d %d %d", seen[1], seen[2], seen[3]); CHECK(kinds[1] == 1 && kinds[2] == 3 && (kinds[3] & 4), "Arten: %d %d %d", kinds[1], kinds[2], kinds[3]); CHECK(spoils >= 5, "nur %d Stueck Beute", int(spoils));
	// Wer davonlaeuft oder laedt, laesst kein Feuer zurueck
	g.f.set("lichtsplitter", 2); tp(g, at); CHECK(g.lureStart(0), "zweites Feuer"); const std::string t = g.save(); run(g, 1); tp(g, kSquare); run(g, 9); CHECK(g.lureWave() == 0, "brennt ohne Wache weiter"); std::string e; CHECK(g.load(t, &e), "laden: %s", e.c_str()); CHECK(g.lureWave() == 0 && g.mobs.empty(), "Feuer brennt nach dem Laden");
}
