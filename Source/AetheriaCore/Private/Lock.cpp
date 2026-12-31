#include "Aether/Lock.h"
#include "Aether/Game.h"
#include "Aether/Realm.h"

namespace aether {
namespace {
bool open(const Game& g, V3 eye, const LockView& v) { // ein Riese ist auch zu sehen, wenn ein Pfeiler seine Brust verdeckt
	for (const V3 to : {v.aim, v.p + V3{0, 0, v.h * .9f}, v.p + V3{0, 0, v.h * .3f}}) { const V3 d = to - eye; const float l = len(d); if (l < v.r + .4f || !g.world.col.ray(eye, d * (1 / l), l - v.r * .8f - .1f, true).hit) return true; } return false;
}
void fill(const Game& g, const Foe& t, LockView& o) { // Stueck, das gerade zu treffen ist
	o.bare = true; o.level = t.level; o.r = t.r; o.aim = t.mid(); o.p = {o.aim.x, o.aim.y, std::min(t.a.z, t.b.z) - t.r}; o.h = std::fabs(t.b.z - t.a.z) + t.r * 2;
	switch (t.kind) {
	case FoeKind::Mob: { const Mob& b = g.mobs[size_t(t.idx)]; const MobDef D = mobForm(b); o.p = b.p; o.h = b.h(); o.aim = b.mid() + V3{0, 0, b.h() * .16f}; o.hp = sat(b.hp / b.full()); if (b.gross()) { static const std::array<std::string, size_t(MobKind::Count)> n = [] { std::array<std::string, size_t(MobKind::Count)> a; for (size_t i = 0; i < a.size(); ++i) a[i] = std::string(mobDef(MobKind(i)).name) + ", gezeichnet"; return a; }(); o.name = n[size_t(b.kind)].c_str(); } else o.name = b.mark && b.mark != kAnfuehrer ? gesuchte()[size_t(b.mark) - 1].name : D.name; break; }
	case FoeKind::Beast: { const Beast& b = g.fauna[size_t(t.idx)]; o.p = b.p; o.aim = b.eye(); o.h = kinDef(b.kin).h * b.scale; o.name = kinDef(b.kin).name; break; }
	case FoeKind::Puppet: o.name = "Übungspuppe"; break;
	default: break;
	}
}
bool giant(const Game& g, const Lock& l, LockView& o) { // die drei Arten von Hueter bleiben auch erfasst, wenn sie gerade nicht zu treffen sind
	if (l.kind == FoeKind::Nyxar) { const NyxState& N = g.nyx; if (!N.on() || N.st == NyxSt::Fade) return false; o.p = N.p; o.aim = N.core(); o.r = kNyxR; o.h = 12; o.hp = N.share(); o.level = 31; o.name = "Nyxar"; o.arm = 8.6f; o.bare = N.hittable(); }
	else if (l.kind == FoeKind::Aurelion) { const AurState& A = g.aur; if (!A.on() || A.st == AurSt::Free) return false; const bool bound = A.st == AurSt::Bound; o.p = bound ? A.sealAt(A.seals, g.time) : A.p; o.aim = o.p + V3{0, 0, bound ? 2.f : 1.2f}; o.r = 2.4f; o.h = 5; o.hp = A.share(); o.level = 34; o.name = "Aurelion"; o.arm = 12.6f; o.share = .62f; o.lift = .6f; o.back = 6; o.lo = -.10f; o.hi = .34f; o.follow = A.act(AurMove::Dive) ? .4f : 1.f; o.bare = A.hittable(); }
	else { const WardenFight* w = g.mod.hueter.find(l.id); if (!w || w->st == WSt::Down || w->st == WSt::Sleep) return false; const WKit& k = w->kit(); o.p = w->p; o.aim = w->p + V3{0, 0, w->air * .5f + k.h * .55f}; o.r = k.r; o.h = k.h; o.hp = w->share(); o.level = w->level(); o.name = wardenDef(w->who).name; o.arm = k.h < 3 ? 4.4f : clampf(4.2f + k.h * .82f, 5.2f, 13.f); o.share = .6f; o.lo = -.08f; o.hi = .40f; o.bare = w->hittable(); }
	o.boss = true; return true;
}
bool lordly(FoeKind k) { return k == FoeKind::Nyxar || k == FoeKind::Aurelion || k == FoeKind::Warden; }
} // namespace

bool lockView(const Game& g, const Lock& l, LockView& out) {
	if (!l.held) return false; out = LockView{}; if (lordly(l.kind)) return giant(g, l, out);
	static thread_local std::vector<Foe> all; all.clear(); g.foes(all); const Foe* best = nullptr; for (const Foe& t : all) if (t.kind == l.kind && t.id == l.id && (!best || t.part == l.part)) best = &t; if (!best) return false; fill(g, *best, out); return true;
}
Lock lockPick(const Game& g, int pl, V3 eye, V3 look, int side, float far) {
	const Player& P = g.players[size_t(pl)]; const V3 head = P.m.p + V3{0, 0, 1.48f}; LockView cur; const bool from = side && lockView(g, P.lock, cur); const float base = from ? yawOf(flat(cur.aim - head)) : 0; Lock best; float bk = 1e9f;
	std::vector<Foe> all; g.foes(all); std::vector<uint32_t> had; for (const Foe& t : all) {
		if (!t.lock) continue; if (std::find(had.begin(), had.end(), t.key()) != had.end()) continue; had.push_back(t.key()); Lock q; q.held = true; q.kind = t.kind; q.id = t.id; q.part = t.part; if (P.lock.held && P.lock.kind == q.kind && P.lock.id == q.id) continue;
		LockView v; if (!lockView(g, q, v)) continue; const float l = std::max(0.f, dist(v.aim, head) - v.r); if (l > (far > 0 ? far : v.boss ? kLockBoss : kLockRange)) continue; float k;
		if (from) { const float a = wrapPi(yawOf(flat(v.aim - head)) - base) * float(side); if (a < .02f || a > 1.9f) continue; k = a + l * .02f; }
		else { const float a = std::acos(clampf(dot(norm(v.aim - eye), norm(look)), -1, 1)); if (a > kLockCone && !(l < 3.5f && a < 1.9f) && far <= 0) continue; k = a + l * .03f; } // was einem fast auf den Fuessen steht, zaehlt auch neben dem Bild
		if (k < bk && open(g, head, v)) { bk = k; best = q; }
	}
	return best;
}
bool lockTick(Game& g, int pl, float dt, V3 eye, V3 look) {
	Player& P = g.players[size_t(pl)]; if (!P.lock.held) return false; if (P.fight.down > 0) { P.lock = {}; return false; }
	LockView v; if (!lockView(g, P.lock, v)) { const Lock next = lockPick(g, pl, eye, look, 0, kLockHop); P.lock = next; return next.held; }
	const V3 head = P.m.p + V3{0, 0, 1.48f}; P.lock.lost = open(g, head, v) ? 0.f : P.lock.lost + dt; if (dist(v.aim, head) - v.r > (v.boss ? kLockBossLose : kLockLose) || P.lock.lost > (v.boss ? kLockBlind * 3 : kLockBlind)) { P.lock = {}; return false; } return true;
}
} // namespace aether
