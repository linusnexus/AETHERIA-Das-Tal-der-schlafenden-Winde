#include "Aether/Drill.h"
#include "Aether/Game.h"
#include "Wire.h"
#include "Zeile.h"

namespace aether {
const PuppetDef& puppetDef(int i) {
	static const PuppetDef d[] = {
		{"Strohpuppe", {-27.5f, 32.f, 0}, kPi, .34f, 1.75f, 0, 1},
		{"Eichenpuppe", {-27.2f, 29.5f, 0}, kPi, .38f, 1.9f, 5, 1},
		{"Panzerpuppe", {-27.4f, 27.f, 0}, kPi, .42f, 2.05f, 0, .6f}};
	return d[size_t(std::clamp(i, 0, kPuppets - 1))];
}
V3 puppetSpot(const Game& g, int i) { V3 p = puppetDef(i).p; p.z = g.world.ground(p + V3{0, 0, 60}); return p; }

void Drill::tick(Game& g, float dt) {
	for (Puppet& q : at) { q.last += dt; const int n = std::max(1, int(std::ceil(dt / .02f))); for (int k = 0; k < n; ++k) { const float h = dt / float(n); q.leanV += (-q.lean * 90 - q.leanV * 6) * h; q.lean += q.leanV * h; }
		if (g.authority && q.sum > 0 && q.last > kPuppetRest) { if (q.sum > best + .05f) { best = q.sum; if (best > 6) g.emit(EvKind::Toast, -1, {}, "Neuer Bestwert auf dem Übungsplatz: " + std::to_string(int(std::lround(best * 10))) + " Schaden in einer Folge."); } q.sum = 0; } }
}
void Drill::foes(const Game& g, std::vector<Foe>& out) const { for (int i = 0; i < kPuppets; ++i) { const PuppetDef& d = puppetDef(i); const V3 p = puppetSpot(g, i); Foe t; t.kind = FoeKind::Puppet; t.id = uint16_t(i); t.idx = i; t.a = p + V3{0, 0, d.r}; t.b = p + V3{0, 0, d.h - d.r}; t.r = d.r; t.mul = d.mul; t.big = true; out.push_back(t); } }
bool Drill::struck(Game& g, const Foe& t, const Hit& h, float dmg) {
	if (t.kind != FoeKind::Puppet || t.idx < 0 || t.idx >= kPuppets) return false; Puppet& q = at[size_t(t.idx)]; q.sum = q.last > kPuppetRest ? dmg : q.sum + dmg; q.last = 0; ++q.n; q.dir = norm(flat(h.dir), {1, 0, 0}); q.leanV += std::min(5.f, 1.2f + .5f * h.stagger); g.emit(EvKind::Effect, -1, h.at, "klinge.treffer", "puppe", dmg, h.dir); return true;
}
void Drill::boxes(const Game& g, std::vector<DynBox>& out) const { for (int i = 0; i < kPuppets; ++i) { const PuppetDef& d = puppetDef(i); DynBox b; b.c = puppetSpot(g, i) + V3{0, 0, d.h * .5f}; b.h = {d.r * .8f, d.r * .8f, d.h * .5f}; b.q = qYaw(d.yaw); b.flags = kTriThin | kTriNoClimb; out.push_back(b); } }
void Drill::save(ModLines& l, bool) const { if (best <= 0) return; std::string o; LineOut{o}.s("best").n(best); l.push_back(std::move(o)); }
bool Drill::read(const ModLines& l, int) { for (const std::string& q : l) { LineIn r{q}; if (r.word() != "best") return false; best = r.f(); if (!r.ok || best < 0) return false; } return true; }
bool Drill::put(const Game& g, int pl, int part, std::string& out) const { // nur fuer Gaeste in der Naehe und nur, solange etwas pendelt
	if (part > 0 || dist(g.players[size_t(pl)].m.p, puppetSpot(g, 1)) > 90) return false; bool busy = false; for (const Puppet& q : at) busy |= q.last < kPuppetRest + 1; if (!busy) return false;
	wire::Out o; for (const Puppet& q : at) o.u8(q.n).f(q.sum).q(std::min(q.last, 60.f), 60).q8(q.dir.x, 1).q8(q.dir.y, 1); out = std::move(o.b); return true;
}
bool Drill::get(Game&, int part, const std::string& b) {
	if (part != 0) return false; wire::In r{b}; std::array<Puppet, kPuppets> neu = at; for (Puppet& q : neu) { const uint8_t n = uint8_t(r.u8()); q.sum = r.f(); q.last = r.q(60); V3 d; d.x = r.q8(1); d.y = r.q8(1); if (!r.ok || q.sum < 0 || q.last < 0 || len2(d) < .2f) return false; q.dir = norm(d); if (n != q.n) { q.n = n; q.leanV += 2.5f; } } if (!r.end()) return false; at = neu; return true;
}
} // namespace aether
