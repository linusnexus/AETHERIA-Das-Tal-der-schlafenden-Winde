// Bilder und Daten fuer die Anzeige im Spiel: spielt mit echter Eingabe ueber Session, legt Spielbilder und dazu {fest, bilder:[uiBild …]} der letzten Sekunden ab.
// Aufruf: aether_scene_ui <ausgabeordner> <szene> ...   Daten unter <ausgabeordner>/../ui (Ordner vorher anlegen). Bild mit Tools/Preview/shoot.mjs, dann Tools/Preview/oberflaeche.mjs mit daten=…&hinter=…
#include "../desk.h"
#include "shot.h"
#include "Aether/Layout.h"
#include <deque>
#include <fstream>
#include <functional>
using namespace aether::layout;

const Game& protoGame() { static const std::unique_ptr<Game> g = [] { auto q = std::make_unique<Game>(); q->init(false); return q; }(); return *g; }
struct Play : Desk {
	std::string out, name; int n = 0; std::deque<std::string> film; size_t lang = 240;
	void go(int k = 1) { for (int i = 0; i < k; ++i) { step(); film.push_back(uiBild(*S)); while (film.size() > lang) film.pop_front(); } }
	void snap() { const std::string id = "sz_" + name + "_" + std::to_string(n++); writeShot(g(), S->s, 0, out, id, nullptr, nullptr, 0); std::ofstream f(out + "/../ui/" + id + ".json"); f << "{\"fest\":" << uiFest(*S) << ",\"bilder\":["; for (size_t i = 0; i < film.size(); ++i) f << (i ? "," : "") << film[i]; f << "]}"; }
	void arm(int level, Arm a, Rarity r, Elem e, Arm b) { Game& G = g(); G.f.set("p." + G.players[0].id + ".klinge", 1); G.mod.rpg.grant(G, 0, level); Pack& p = G.mod.tasche.grant(G, 0); int i = 0; for (Arm k : {a, b}) { Gear q; q.def = std::string("arm.") + armKey(k); q.level = level; q.plus = 2; q.rar = i ? Rarity::Rare : r; q.elem = i ? Elem::None : e; p.on[size_t(i)] = G.mod.tasche.put(G, 0, q); ++i; } p.hand = 0; G.mod.rpg.gain(G, 0, levelXp(level) * .4f, 0, m().p); }
	V3 ground(float x, float y) { return {x, y, g().world.ground({x, y, 90})}; }
	void look(V3 at, float pitch = -.12f) { const V3 v = at - m().p; S->s.cam.yaw = yawOf(v); S->s.cam.pitch = pitch; }
};

int main(int argc, char** argv) {
	std::map<std::string, std::function<void(Play&)>> S;
	S["ruhe"] = [](Play& p) { p.play(kHome, -1.2f, 10); p.go(200); p.snap(); p.go(1000); p.snap(); };
	S["wesen"] = [](Play& p) { p.play({46, -13, 23.4f}, 0, 22.4f); Game& g = p.g(); g.peaceful = p.S->o.peaceful = false; g.mobT = 1e6f; g.f.set("nacht.hinweis", 1); g.f.set("a.lichtkrug", 1); p.arm(14, Arm::Sword, Rarity::Fine, Elem::Frost, Arm::Bow); p.go(60); const V3 a = p.m().p, d = yawDir(p.S->s.cam.yaw); std::vector<Mob*> b; for (int i = 0; i < 3; ++i) { const MobKind k[] = {MobKind::Soot, MobKind::Moth, MobKind::Stone}; g.spawnMob(k[i], p.ground(a.x + d.x * (3.4f + float(i) * 2) - d.y * (float(i) - 1) * 2.6f, a.y + d.y * (3.4f + float(i) * 2) + d.x * (float(i) - 1) * 2.6f)); } g.players[0].fight.glow = .7f;
		for (int i = 0; i < 260; ++i) { g.players[0].fight.idle = 0; if (!g.mobs.empty()) p.look(g.mobs[0].p); if (i % 26 == 0) p.in.press.push_back("LeftMouseButton"); if (i % 26 == 4) p.in.release.push_back("LeftMouseButton"); if (i == 100) { std::vector<Foe> F; g.foes(F); if (!F.empty()) p.hud().feed.lock = F[0].key(); } p.go(); if (i == 120 || i == 180 || i == 259) p.snap(); } };
	S["gast"] = [](Play& p) { p.play(p.ground(-137, -30), kPi, 17.4f); Game& g = p.g(); g.peaceful = p.S->o.peaceful = false; g.mobT = 1e6f; g.f.set("nacht.hinweis", 1); g.f.set("a.lichtkrug", 1); p.arm(34, Arm::Great, Rarity::Woven, Elem::Ember, Arm::Spear); const int who = wardenIndex("mahlgast"); const V3 c = p.ground(-144, -30); g.mod.hueter.start(g, who, 1, c, wardenKit(who)->arena); auto W = [&] { return g.mod.hueter.find(who); }; auto lauf = [&](int k, bool hau) { for (int i = 0; i < k; ++i) { Player& P = g.players[0]; P.fight.light = std::max(P.fight.light, 1.4f); P.fight.idle = 0; if (W()) p.look(W()->p + V3{0, 0, 2}, -.02f); if (hau && i % 40 == 0) p.in.press.push_back("LeftMouseButton"); if (hau && i % 40 == 5) p.in.release.push_back("LeftMouseButton"); p.go(); } };
		lauf(270, false); p.snap(); if (W()) { W()->st = WSt::Idle; W()->t = 0; W()->hp = W()->full * .74f; g.players[0].fight.light = 3.2f; g.players[0].fight.glow = .62f; } lauf(260, true); p.snap(); if (W()) { W()->hp = W()->full * .31f; W()->phase = 3; } lauf(150, true); p.snap(); if (W()) { W()->hp = 0; } lauf(5, true); if (W() && W()->st != WSt::Down) { W()->hp = .01f; g.players[0].m.teleport(W()->p + V3{W()->kit().r + 1.f, 0, .1f}, kPi); lauf(120, true); } lauf(110, false); p.snap(); lauf(200, false); p.snap(); };
	S["beute"] = [](Play& p) { p.play(p.ground(-9, 13), .7f, 16.5f); Game& g = p.g(); p.arm(9, Arm::Twin, Rarity::Rare, Elem::Storm, Arm::Hammer); p.go(80); const V3 a = p.m().p; g.mod.rpg.gain(g, 0, levelXp(9) * .8f, 120, a); for (int i = 0; i < 4; ++i) { Gear q; q.def = std::string("arm.") + armKey(Arm(i * 2)); q.level = 10; q.rar = Rarity(i + 1); g.mod.tasche.put(g, 0, q); g.emit(EvKind::Effect, 0, a, "tasche.nimm", "", float(i + 1)); } GameEvent e; e.kind = EvKind::Effect; e.p = a; e.a = "beute"; e.b = "lichtsplitter"; e.k = 0; g.events.push_back(e); p.go(70); p.snap(); p.go(120); p.snap(); };
	S["mira"] = [](Play& p) { p.play(kHome, 0, 13); p.go(100); const int i = p.g().npcIndex("Mira"); if (i < 0) return; const V3 q = p.g().npcs[size_t(i)].m.p; p.to(q + yawDir(p.g().npcs[size_t(i)].m.yaw) * 1.6f, wrapPi(p.g().npcs[size_t(i)].m.yaw + kPi)); p.go(60); p.snap(); p.tap("E"); p.go(80); p.snap(); };
	S["hell"] = [](Play& p) { p.play(p.ground(20, 40), 2.2f, 12); p.arm(5, Arm::Staff, Rarity::Rare, Elem::Light, Arm::Scythe); p.go(60); p.tap("Tab"); p.go(60); p.snap(); };
	if (argc < 3) { for (const auto& q : S) std::printf("%s ", q.first.c_str()); std::printf("\n"); return 1; }
	for (int i = 2; i < argc; ++i) { const auto q = S.find(argv[i]); if (q == S.end()) { std::printf("Szene %s gibt es nicht\n", argv[i]); return 1; } Play p; p.out = argv[1]; p.name = q->first; q->second(p); std::printf("%s: %d Bilder\n", argv[i], p.n); }
}
