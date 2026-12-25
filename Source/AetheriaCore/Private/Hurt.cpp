// Treffer verrechnen: eine Stelle fuer alle Ziele und alle Angreifer. Woerter siehe Hurt.h.
#include "Aether/Game.h"

namespace aether {
void Game::foes(std::vector<Foe>& out) const {
	for (size_t i = 0; i < mobs.size(); ++i) { const Mob& b = mobs[i]; if (b.st == MobSt::Fade || (b.st == MobSt::Rise && b.t < .3f)) continue; const MobDef& D = mobDef(b.kind); Foe t; t.kind = FoeKind::Mob; t.id = b.id; t.idx = int(i); t.r = D.r; const bool air = b.kind == MobKind::Moth; t.a = air ? b.p : b.p + V3{0, 0, std::min(D.r, D.h * .5f)}; t.b = air ? b.p : b.p + V3{0, 0, std::max(D.h - D.r, D.h * .5f)}; t.big = b.kind == MobKind::Stone; out.push_back(t); }
	if (nyx.hittable()) { Foe t; t.kind = FoeKind::Nyxar; t.level = 31; t.r = kNyxR; t.a = nyx.p + V3{0, 0, .8f}; t.b = nyx.p + V3{0, 0, 9.f}; t.big = true; out.push_back(t); }
	if (aur.hittable()) { Foe t; t.kind = FoeKind::Aurelion; t.level = 34; t.r = kAurR; t.a = t.b = aur.p; t.big = true; out.push_back(t); t.part = 1; t.r = kAurHeadR; t.a = t.b = aur.head(); out.push_back(t); }
	for (size_t i = 0; i < fauna.size(); ++i) { const Beast& b = fauna[i]; if (b.kin != Kin::Stalker || b.hidden()) continue; const float r = kinDef(b.kin).r; Foe t; t.kind = FoeKind::Beast; t.id = b.id; t.idx = int(i); t.r = r; t.a = b.p + V3{0, 0, r}; t.b = b.eye(); out.push_back(t); }
	mod.each([&](const auto& m) { m.foes(*this, out); });
}
float Game::strike(const Foe& t, const Hit& h) {
	if (!authority) return 0; const float k = h.raw * t.mul * mod.rpg.deal(*this, h.pl, t.level);
	switch (t.kind) {
	case FoeKind::Mob: for (Mob& b : mobs) if (b.id == t.id && b.st != MobSt::Fade) { strikeMob(b, h.pl, k, h.dir, h.push); return k; } return 0;
	case FoeKind::Nyxar: return hitNyx(h.pl, k, h.stagger, h.at, h.dir) ? k : 0.f;
	case FoeKind::Aurelion: return hitAur(h.pl, k, h.stagger, h.at, h.dir) ? k : 0.f;
	case FoeKind::Beast: for (Beast& b : fauna) if (b.id == t.id && !b.hidden() && b.hurt >= .22f) { strikeBeast(b, h.pl, k, h.dir); return k; } return 0;
	default: { bool any = false; mod.each([&](auto& m) { if (!any) any = m.struck(*this, t, h, k); }); return any ? k : 0.f; } }
}
Took Game::bite(int pl, const Bite& b) {
	if (!authority || pl < 0 || pl >= int(players.size())) return Took::None; const Player& P = players[size_t(pl)]; if (!P.used || P.fight.down > 0) return Took::None;
	const bool dodged = b.dodge && P.m.dashT < Mover::kDashSafe; if (!dodged && P.fight.safe <= 0) if (const Took t = mod.waffen.guard(*this, pl, b); t != Took::None) return t;
	return wound(pl, b.n * mod.rpg.take(*this, pl, b), b.dir, b.push, b.dodge);
}
} // namespace aether
