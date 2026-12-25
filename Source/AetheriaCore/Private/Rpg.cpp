#include "Aether/Rpg.h"
#include "Aether/Game.h"
#include "Zeile.h"

namespace aether {
float dealGap(float d) { const float k = clampf(1 - .045f * d, .08f, 1.25f); return d <= 15 ? k : mix(std::max(k, .02f), .02f, sat((d - 15) / 5)); }
float takeGap(float d) { return clampf(1 + .09f * d, .8f, 3.f); }

const Stats* Rpg::stats(const Game& g, int pl) const { if (pl < 0 || pl >= int(g.players.size())) return nullptr; for (const Stats& s : all) if (s.who == g.players[size_t(pl)].id) return &s; return nullptr; }
int Rpg::level(const Game& g, int pl) const { const Stats* s = stats(g, pl); return s ? s->level : 0; }
Stats& Rpg::grant(Game& g, int pl, int level) { const std::string& who = g.players[size_t(pl)].id; Stats* s = nullptr; for (Stats& q : all) if (q.who == who) s = &q; if (!s) { all.push_back({}); s = &all.back(); s->who = who; } s->level = std::clamp(level, 1, kMaxLevel); return *s; }
float Rpg::deal(const Game& g, int pl, int foe) const { const int L = level(g, pl); return L <= 0 || foe <= 0 ? 1.f : growth(float(L)) / growth(float(foe)) * dealGap(float(foe - L)); }
float Rpg::take(const Game& g, int pl, const Bite& b) const { const int L = level(g, pl); return L <= 0 || b.level <= 0 ? 1.f : growth(float(b.level)) / growth(float(L)) * takeGap(float(b.level - L)); }
void Rpg::gain(Game&, int, float, float, V3) {}
void Rpg::save(ModLines& l, bool) const { for (const Stats& s : all) { std::string o; LineOut{o}.s(lineEsc(s.who)).n(s.level); l.push_back(std::move(o)); } }
bool Rpg::read(const ModLines& l, int) { for (const std::string& q : l) { LineIn r{q}; Stats s; s.who = r.word(); s.level = r.whole(1, kMaxLevel); if (!r.ok) return false; all.push_back(std::move(s)); } return true; }
uint64_t Rpg::sig() const { uint64_t h = 7; for (const Stats& s : all) h = h * 131 + uint64_t(s.level); return h; }
} // namespace aether
