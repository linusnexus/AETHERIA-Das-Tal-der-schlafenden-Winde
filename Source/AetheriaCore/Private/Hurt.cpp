// Treffer verrechnen: eine Stelle fuer alle Ziele und alle Angreifer. Woerter siehe Hurt.h.
#include "Aether/Game.h"
#include "Aether/HudData.h"

namespace aether {
void Game::foes(std::vector<Foe>& out) const {
	for (size_t i = 0; i < mobs.size(); ++i) { const Mob& b = mobs[i]; if (b.st == MobSt::Fade || (b.st == MobSt::Rise && b.t < .3f)) continue; const MobDef& D = mobDef(b.kind); Foe t; t.level = foeLevel(b); t.kind = FoeKind::Mob; t.id = b.id; t.idx = int(i); t.r = D.r; const bool air = b.flies(); t.a = air ? b.p : b.p + V3{0, 0, std::min(D.r, D.h * .5f)}; t.b = air ? b.p : b.p + V3{0, 0, std::max(D.h - D.r, D.h * .5f)}; t.big = b.heavy(); out.push_back(t); }
	if (nyx.hittable()) { Foe t; t.kind = FoeKind::Nyxar; t.level = 31; t.r = kNyxR; t.a = nyx.p + V3{0, 0, .8f}; t.b = nyx.p + V3{0, 0, 9.f}; t.big = true; out.push_back(t); }
	if (aur.hittable()) { Foe t; t.kind = FoeKind::Aurelion; t.level = 34; t.r = kAurR; t.a = t.b = aur.p; t.big = true; out.push_back(t); t.part = 1; t.r = kAurHeadR; t.a = t.b = aur.head(); out.push_back(t); }
	for (size_t i = 0; i < fauna.size(); ++i) { const Beast& b = fauna[i]; if (b.kin != Kin::Stalker || b.hidden()) continue; const float r = kinDef(b.kin).r; Foe t; t.kind = FoeKind::Beast; t.id = b.id; t.idx = int(i); t.r = r; t.a = b.p + V3{0, 0, r}; t.b = b.eye(); out.push_back(t); }
	mod.each([&](const auto& m) { m.foes(*this, out); });
}
float Game::strike(const Foe& t, const Hit& h) {
	if (!authority) return 0; const float raw = h.raw * t.mul;
	switch (t.kind) { // diese vier verrechnen Stufe und Volltreffer selbst, weil sie auch ohne strike getroffen werden
	case FoeKind::Mob: for (Mob& b : mobs) if (b.id == t.id && b.st != MobSt::Fade) return strikeMob(b, h.pl, raw, h.dir, h.push); return 0;
	case FoeKind::Nyxar: return hitNyx(h.pl, raw, h.stagger, h.at, h.dir) ? raw * mod.rpg.deal(*this, h.pl, t.level) : 0.f;
	case FoeKind::Aurelion: return hitAur(h.pl, raw, h.stagger, h.at, h.dir) ? raw * mod.rpg.deal(*this, h.pl, t.level) : 0.f;
	case FoeKind::Beast: for (Beast& b : fauna) if (b.id == t.id && !b.hidden() && b.hurt >= .22f) { strikeBeast(b, h.pl, raw, h.dir); return raw; } return 0;
	default: { float soft = 1; mod.each([&](const auto& m) { soft *= m.soft(t); }); const float k = soft > 0 ? land(h.pl, raw, t.level, h.at, h.dir, h.crit, soft) : raw; /* am Schutz prallt es ab: keine Zahl, aber der Hueter erfaehrt davon */ bool any = false; mod.each([&](auto& m) { if (!any) any = m.struck(*this, t, h, k); }); return any && soft > 0 ? k : 0.f; } }
}
float Game::land(int pl, float raw, int foe, V3 at, V3 dir, bool crit, float soft) { // pl -1: zurueckgeworfene Geschosse zaehlen wie der staerkste Anwesende
	if (pl < 0) { float k = 0; for (size_t i = 0; i < players.size(); ++i) if (players[i].used && mod.rpg.stats(*this, int(i))) k = std::max(k, mod.rpg.deal(*this, int(i), foe)); return raw * (k > 0 ? k : 1.f); }
	const Stats* own = mod.rpg.stats(*this, pl); const float luck = own && raw > 0 ? own->crit() + .01f * std::max(0.f, heroEdge(f, own->who, Trait::Luck)) + mod.tasche.boon(*this, pl, Boon::Luck) : 0.f; if (luck > 0 && mobRng.f() < luck) crit = true; const float k = raw * mod.rpg.deal(*this, pl, foe) * (crit ? 1.5f + mod.tasche.boon(*this, pl, Boon::Crit) : 1.f); if (raw > 0) emit(EvKind::Effect, pl, at, "schaden", std::to_string(pl) + (crit ? " v" : ""), shownHarm(k * soft, foe)); if (crit && raw > 0) emit(EvKind::Effect, -1, at, "volltreffer", std::to_string(pl), k, dir); return k;
}
int Game::foeLevel(const Mob& b) const { if (b.lvl) return b.lvl; /* draussen: fest nach dem Ort der Geburt */ int L = 0; for (size_t i = 0; i < players.size(); ++i) if (players[i].used && dist(players[i].m.p, b.p) < 70) L = std::max(L, mod.rpg.level(*this, int(i))); if (L <= 0) return 0; const bool stone = b.kind == MobKind::Stone; return std::clamp(L + (stone ? 2 : 0), stone ? 6 : b.kind == MobKind::Moth ? 3 : 1, std::max(kMobCap, 1)); }
Took Game::maul(V3 from, int level, int pl, float n, V3 dir, float push, bool dodge) { Bite b; b.at = from; b.block = b.parry = dodge && len(flat(dir)) > .3f; b.n = n; b.level = level; b.dir = dir; b.push = push; b.dodge = dodge; return bite(pl, b); }
Took Game::bite(int pl, const Bite& b) {
	if (!authority || pl < 0 || pl >= int(players.size())) return Took::None; const Player& P = players[size_t(pl)]; if (!P.used || P.fight.down > 0) return Took::None;
	const bool dodged = b.dodge && P.m.dashT < Mover::kDashSafe; if (!dodged && P.fight.safe <= 0) if (const Took t = mod.waffen.guard(*this, pl, b); t != Took::None) return t;
	return wound(pl, b.n * mod.rpg.take(*this, pl, b), b.dir, b.push, b.dodge);
}
} // namespace aether
