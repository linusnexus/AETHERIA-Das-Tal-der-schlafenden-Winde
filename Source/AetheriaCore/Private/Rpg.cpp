#include "Aether/Rpg.h"
#include "Aether/Errand.h"
#include "Aether/Game.h"
#include "Aether/Heroes.h"
#include "Zeile.h"
#include <algorithm>

namespace aether {
float dealGap(float d) { const float k = clampf(1 - .045f * d, .08f, 1.25f); return d <= 15 ? k : mix(std::max(k, .02f), .02f, sat((d - 15) / 5)); }
float takeGap(float d) { return clampf(1 + .09f * d, .8f, 3.f); }

const Stats* Rpg::stats(const Game& g, int pl) const { if (pl < 0 || pl >= int(g.players.size())) return nullptr; for (const Stats& s : all) if (s.who == g.players[size_t(pl)].id) return &s; return nullptr; }
int Rpg::level(const Game& g, int pl) const { const Stats* s = stats(g, pl); return s ? s->level : 0; }
Stats& Rpg::grant(Game& g, int pl, int level) { const std::string& who = g.players[size_t(pl)].id; Stats* s = nullptr; for (Stats& q : all) if (q.who == who) s = &q; if (!s) { all.push_back({}); s = &all.back(); s->who = who; } s->level = std::clamp(level, 1, kMaxLevel); return *s; }
float Rpg::deal(const Game& g, int pl, int foe) const { const Stats* s = stats(g, pl); return !s || foe <= 0 ? 1.f : growth(float(s->level)) / growth(float(foe)) * dealGap(float(foe - s->level)) * s->share(Trait::Might) * (1 + .03f * heroEdge(g.f, s->who, Trait::Might)) * g.mod.tasche.deal(g, pl, s->level); }
float Rpg::take(const Game& g, int pl, const Bite& b) const { const Stats* s = stats(g, pl); return !s || b.level <= 0 ? 1.f : growth(float(b.level)) / growth(float(s->level)) * takeGap(float(b.level - s->level)) / s->share(Trait::Light) / (1 + .03f * heroEdge(g.f, s->who, Trait::Light)) * g.mod.tasche.take(g, pl, s->level); }

const char* traitName(Trait t) { static const char* n[] = {"Kraft", "Licht", "Ausdauer", "Glück"}; return n[size_t(t) % size_t(kTraits)]; }
const char* traitKey(Trait t) { static const char* n[] = {"kraft", "licht", "ausdauer", "glueck"}; return n[size_t(t) % size_t(kTraits)]; }
float xpGap(float d) { return d >= 0 ? std::min(1.5f, 1 + .05f * d) : std::max(.02f, 1 + .12f * d); }

void Rpg::gain(Game& g, int pl, float xp, float funken, V3) {
	if (!g.authority || !stats(g, pl) || !(xp >= 0) || !(funken >= 0)) return; Stats& s = grant(g, pl, level(g, pl)); s.funken = std::min(1e12, s.funken + std::floor(double(funken) * double(1 + g.mod.tasche.boon(g, pl, Boon::Sparks) + gabe(g, pl).spark))); if (s.level >= kMaxLevel) { s.xp = 0; return; }
	s.xp += xp * (1 + g.mod.tasche.boon(g, pl, Boon::Lore) + gabe(g, pl).lore); int up = 0; while (s.level < kMaxLevel && s.xp >= levelXp(s.level)) { s.xp -= levelXp(s.level); ++s.level; ++up; } if (s.level >= kMaxLevel) s.xp = 0; if (!up) return;
	Player& P = g.players[size_t(pl)]; if (P.fight.down <= 0) P.fight.light = std::max(P.fight.light, g.maxLight()); // wer aufsteigt, steht wieder in vollem Licht
	g.emit(EvKind::Effect, -1, P.m.p, "stufe.auf", std::to_string(pl), float(s.level)); g.emit(EvKind::Step, pl, P.m.p, "Stufe " + std::to_string(s.level), std::to_string(s.open()) + (s.open() == 1 ? " Punkt wartet" : " Punkte warten") + " darauf, verteilt zu werden.");
}
void Rpg::felled(Game& g, V3 at, int foe, float worth) { if (!g.authority || foe <= 0) return; for (size_t i = 0; i < g.players.size(); ++i) { const Player& P = g.players[i]; if (!P.used || dist(P.m.p, at) > 60) continue; const int L = level(g, int(i)); if (L > 0) gain(g, int(i), foeXp(foe) * worth * xpGap(float(foe - L)), 4 * worth * growth(float(foe)), at); } }
bool Rpg::pay(const Game& g, int pl, double n) { if (!stats(g, pl) || !(n >= 0)) return false; for (Stats& s : all) if (s.who == g.players[size_t(pl)].id) { if (s.funken < n) return false; s.funken -= n; return true; } return false; }
void Rpg::credit(const Game& g, int pl, double n) { if (!g.authority || !stats(g, pl) || !(n >= 0)) return; for (Stats& s : all) if (s.who == g.players[size_t(pl)].id) s.funken = std::min(1e12, s.funken + n); }
const std::vector<Mile>& miles() {
	static const std::vector<Mile> m = {{"rad.lief", .7f}, {"grotte.betreten", .5f}, {"glocke.1", 1.2f}, {"drachen.repariert", .6f}, {"turm.betreten", .4f}, {"glocke.2", 1.2f}, {"glocke.3", 1.4f}, {"himmelsband", .8f}, {"stollen.auf", .5f}, {"stollen.schieber", .6f}, {"stollen.bruecke", .7f}, {"krone.betreten", .6f}, {"krone.korb", .4f}, {"ofen.gebrannt", .5f}, {"lockfeuer.mal", .9f},
		{"himmel.offen", 1.2f}, {"himmel.betreten", .8f}, {"garten.linse", .8f}, {"garten.blueht", 1.4f}, {"umbrael.offen", .8f}, {"umbrael.betreten", .8f}, {"glocke.5", 1.4f}, {"faden.ende", 2.f}, {"freund.valdoria", .8f}, {"freund.dreistegen", .8f}, {"freund.seraphina", .8f}, {"freund.nocthollow", .8f}}; return m;
}
static std::string paid(const Mile& m) { return std::string("lohn.") + m.fact; }
int storyLevel(const Facts& f) { float sum = .35f * float(errandsDone(f)); for (const Mile& m : miles()) if (f.has(m.fact)) sum += m.worth; int L = 1 + int(sum); if (f.has("nyxar.besiegt")) L = std::max(L, 31); if (f.has("aurelion.befreit")) L = std::max(L, 34); return L; }
Stats& Rpg::settle(Game& g, int pl) {
	if (const Stats* s = stats(g, pl)) { g.mod.tasche.grant(g, pl); return grant(g, pl, s->level); } const int L = storyLevel(g.f); for (const Mile& m : aether::miles()) if (g.f.has(m.fact)) g.f.set(paid(m), 1);
	Stats& s = grant(g, pl, L); if (!g.mod.tasche.pack(g, pl)) for (Gear& q : g.mod.tasche.grant(g, pl).all) q.level = L; return s;
}
void Rpg::miles(Game& g) { for (const Mile& m : aether::miles()) if (g.f.has(m.fact) && !g.f.has(paid(m))) { g.f.set(paid(m), 1); for (size_t i = 0; i < g.players.size(); ++i) if (g.players[i].used) if (const int L = level(g, int(i)); L > 0) gain(g, int(i), levelXp(L) * m.worth, 25 * m.worth * growth(float(L)), {}); } }
void Rpg::tick(Game& g, float dt) {
	if (g.authority && !all.empty()) { due -= dt; if (due <= 0) { due = .5f; for (size_t i = 0; i < g.players.size(); ++i) if (g.players[i].used && g.players[i].ready && !stats(g, int(i))) settle(g, int(i)); miles(g); } }
	 for (size_t i = 0; i < g.players.size(); ++i) { Player& P = g.players[i]; const Stats* s = P.used && P.ready ? stats(g, int(i)) : nullptr; const float more = s ? .0016f * float(s->at(Trait::Stamina)) + .02f * std::max(0.f, heroEdge(g.f, s->who, Trait::Stamina)) + .3f * g.mod.tasche.boon(g, int(i), Boon::Wind) : 0.f; if (more > 0 && P.m.grounded() && P.m.dashT > .5f && P.m.atemT > Mover::kAtemPause && P.m.stamina < 1) P.m.stamina = std::min(1.f, P.m.stamina + dt * .45f * std::min(.3f, more)); /* .45: im selben Mass langsamer wie die Ausdauer selbst */ } }
bool Rpg::order(Game& g, int pl, const std::string& what, int n, V3, float) {
	if (!g.authority || !stats(g, pl)) return false; Stats& s = grant(g, pl, level(g, pl)); const V3 at = g.players[size_t(pl)].m.p;
	if (what == "punkte.neu") { if (s.spent() == 0) return false; if (!pay(g, pl, respecCost(s.level))) { g.emit(EvKind::Toast, pl, at, "Dafür fehlen dir Funken."); return false; } s.pts = {}; return true; }
	for (int t = 0; t < kTraits; ++t) if (what == std::string("punkt.") + traitKey(Trait(t))) { if (n < 1 || n > s.open()) return false; s.pts[size_t(t)] += n; return true; } return false;
}
void Rpg::save(ModLines& l, bool) const { for (const Stats& s : all) { std::string o; LineOut w{o}; w.s(lineEsc(s.who)).n(s.level).n(s.xp).n(0); o.resize(o.rfind(' ')); char b[32]; std::snprintf(b, sizeof b, " %.0f", s.funken); o += b; for (int p : s.pts) w.n(p); l.push_back(std::move(o)); } }
bool Rpg::read(const ModLines& l, int) { for (const std::string& q : l) { LineIn r{q}; Stats s; s.who = r.word(); s.level = r.whole(1, kMaxLevel); if (r.more()) { s.xp = float(r.n()); s.funken = r.n(); for (int& p : s.pts) p = r.whole(0, kMaxLevel * kTraitPoints); } if (!r.ok || s.xp < 0 || s.funken < 0 || s.funken > 1e12 || s.open() < 0) return false; if (s.level >= kMaxLevel || s.xp >= levelXp(s.level)) s.xp = 0; for (const Stats& o : all) if (o.who == s.who) return false; all.push_back(std::move(s)); } return true; }
uint64_t Rpg::sig() const { uint64_t h = 7; for (const Stats& s : all) { h = h * 131 + uint64_t(s.level); h = h * 131 + uint64_t(s.xp * 4); h = h * 131 + uint64_t(s.funken); for (int p : s.pts) h = h * 131 + uint64_t(p); } return h; }
} // namespace aether
