#include "Aether/Foe.h"
#include "Aether/Aurelion.h"
#include "Aether/Game.h"
#include "Aether/Realm.h"

namespace aether {
namespace {
bool mobView(const Game& g, uint8_t id, FoeView& o) {
	for (const Mob& b : g.mobs) if (b.id == id) { if (b.st == MobSt::Fade || (b.st == MobSt::Rise && b.t < .3f)) return false; const MobDef& D = mobDef(b.kind); o.p = b.p; o.r = D.r; o.h = D.h; o.aim = b.mid() + V3{0, 0, D.h * .16f}; o.hp = sat(b.hp / D.hp); o.name = D.name; return true; } return false;
}
void mobIds(const Game& g, std::vector<uint8_t>& ids) { for (const Mob& b : g.mobs) ids.push_back(b.id); }
bool nyxView(const Game& g, uint8_t, FoeView& o) {
	const NyxState& N = g.nyx; if (!N.on()) return false; o.over = N.st == NyxSt::Fade; o.p = N.p; o.aim = N.core(); o.r = kNyxR; o.h = 12; o.hp = N.share(); o.guard = sat(N.poise / kNyxPoise); o.boss = true; o.bare = N.hittable(); o.name = "Nyxar"; o.cam.dist = 8.6f; return true;
}
bool aurView(const Game& g, uint8_t, FoeView& o) { // gefesselt zaehlt das Siegel
	const AurState& A = g.aur; if (!A.on()) return false; o.over = A.st == AurSt::Free; const bool bound = A.st == AurSt::Bound; const V3 s = bound ? A.sealAt(A.seals, g.time) : A.p; o.p = s; o.aim = s + V3{0, 0, bound ? 2.f : 1.2f}; o.r = 2.4f; o.h = 5; o.hp = A.share(); o.guard = sat(A.poise / kAurPoise); o.boss = true; o.bare = A.hittable(); o.name = "Aurelion";
	o.cam = {12.6f, .4f, .62f, .6f, 6, -.10f, .34f, A.act(AurMove::Dive) ? .4f : 1.f}; return true;
}
void only(const Game&, std::vector<uint8_t>& ids) { ids.push_back(0); }
bool beastView(const Game& g, uint8_t id, FoeView& o) { // nur, was selbst angreift
	if (id >= g.fauna.size()) return false; const Beast& b = g.fauna[id]; if (b.kin != Kin::Stalker || b.hidden()) return false; const KinDef& D = kinDef(b.kin); o.p = b.p; o.r = D.r; o.h = D.h * b.scale; o.aim = b.eye(); o.name = D.name; return true;
}
void beastIds(const Game& g, std::vector<uint8_t>& ids) { for (size_t i = 0; i < g.fauna.size() && i < 256; ++i) if (g.fauna[i].kin == Kin::Stalker) ids.push_back(uint8_t(i)); }
bool inHall(const Game&, uint8_t, V3 p) { return inThrone(p); }
bool inRing(const Game&, uint8_t, V3 p) { return inCrown(p); }

bool open(const Game& g, V3 eye, const FoeView& v) { // ein Riese ist auch zu sehen, wenn ein Pfeiler seine Brust verdeckt
	for (const V3 to : {v.aim, v.p + V3{0, 0, v.h * .9f}, v.p + V3{0, 0, v.h * .3f}}) { const V3 d = to - eye; const float l = len(d); if (l < v.r + .4f || !g.world.col.ray(eye, d * (1 / l), l - v.r * .8f - .1f, true).hit) return true; } return false;
}
} // namespace

const std::vector<FoeSource>& foeSources() {
	static const std::vector<FoeSource> s = {
		{FoeKind::Nyxar, nyxView, only, inHall},
		{FoeKind::Aurelion, aurView, only, inRing},
		{FoeKind::Mob, mobView, mobIds, nullptr},
		{FoeKind::Beast, beastView, beastIds, nullptr}}; return s;
}
bool Game::foe(FoeRef q, FoeView& out) const { if (q.on()) for (const FoeSource& s : foeSources()) if (s.k == q.k) { out = FoeView{}; return s.view(*this, q.id, out) && !out.over; } return false; }
void Game::foes(V3 from, float far, std::vector<FoeSeen>& out) const {
	std::vector<uint8_t> ids; for (const FoeSource& s : foeSources()) { ids.clear(); s.list(*this, ids); for (uint8_t id : ids) { FoeSeen q{{s.k, id}, {}}; if (s.view(*this, id, q.v) && !q.v.over && dist(q.v.p, from) - q.v.r < far) out.push_back(q); } }
}
bool Game::bossAt(V3 p, FoeSeen& out) const {
	std::vector<uint8_t> ids; for (const FoeSource& s : foeSources()) if (s.arena) { ids.clear(); s.list(*this, ids); for (uint8_t id : ids) if (s.arena(*this, id, p)) { out = {{s.k, id}, {}}; if (s.view(*this, id, out.v)) return true; } } return false;
}
// side 0: was der Blickmitte am naechsten liegt. Sonst das naechste links (-1) oder rechts (+1) vom jetzigen Ziel
FoeRef Game::pickFoe(int pl, V3 eye, V3 look, int side, float far) const {
	const Player& P = players[size_t(pl)]; const V3 head = P.m.p + V3{0, 0, 1.48f}; FoeView cur; const bool from = side && foe(P.lock, cur); const float base = from ? yawOf(flat(cur.aim - head)) : yawOf(look); FoeRef best; float bk = 1e9f; std::vector<FoeSeen> all; foes(P.m.p, far > 0 ? far : kLockBoss, all);
	for (const FoeSeen& q : all) {
		const float l = dist(q.v.aim, head) - q.v.r; if (q.ref == P.lock || (!q.v.boss && l > kLockRange)) continue; float k;
		if (from) { const float a = wrapPi(yawOf(flat(q.v.aim - head)) - base) * float(side); if (a < .02f || a > 1.9f) continue; k = a + l * .02f; }
		else { const float a = std::acos(clampf(dot(norm(q.v.aim - eye), norm(look)), -1, 1)); if (a > kLockCone && !(l < 3.5f && a < 1.9f)) continue; k = a + l * .03f; } // was einem fast auf den Fuessen steht, zaehlt auch neben dem Bild
		if (k < bk && open(*this, head, q.v)) { bk = k; best = q.ref; }
	}
	return best;
}
// Haelt das Ziel, solange es lebt, nahe genug und zu sehen ist. Faellt es, springt der Blick zum naechsten in der Naehe.
bool Game::lockTick(int pl, float dt, V3 eye, V3 look) {
	Player& P = players[size_t(pl)]; if (!P.lock.on()) return false; const V3 head = P.m.p + V3{0, 0, 1.48f}; FoeView v; if (P.fight.down > 0) { P.lock = {}; return false; }
	if (!foe(P.lock, v)) { P.lock = {}; P.lockLost = 0; P.lock = pickFoe(pl, eye, look, 0, kLockHop); return P.lock.on(); }
	P.lockLost = open(*this, head, v) ? 0.f : P.lockLost + dt; if (dist(v.aim, head) - v.r > (v.boss ? kLockBossLose : kLockLose) || P.lockLost > (v.boss ? kLockBlind * 3 : kLockBlind)) { P.lock = {}; P.lockLost = 0; return false; } return true;
}

} // namespace aether
