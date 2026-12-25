#include "Aether/Rooms.h"
#include "Aether/World.h"

namespace aether {
Prism Prism::from(V3 q) const {
	Prism r = *this; r.p = q; const V3 d = q - p; const float c = std::cos(yaw), s = std::sin(yaw), x = c * d.x + s * d.y, y = c * d.y - s * d.x, k = .70710678f; const float m[8] = {x, (x + y) * k, y, (y - x) * k, -x, -(x + y) * k, -y, (x - y) * k};
	for (int i = 0; i < 8; ++i) if (side[i] < kOpen * .5f) r.side[i] = side[i] - m[i]; if (hi < kOpen * .5f) r.hi = hi - d.z; if (lo > -kOpen * .5f) r.lo = lo - d.z; return r;
}

// Strahlen von mehreren Punkten aus: Ein Pfosten verdeckt nur einem davon die Wand. Eine Ebene ist Wand, wenn die meisten Strahlen, die sie erreichen, dort enden
Prism prismAt(const Collision& col, V3 p, float reach) {
	Prism R; R.p = p; struct Hit { V3 o, d, q, n; float t; bool hit; }; std::vector<Hit> flatHits, up, down; std::vector<V3> from; auto cast = [&](std::vector<Hit>& to, V3 o, V3 d) { const RayHit h = col.ray(o, d, reach); to.push_back({o, d, o + d * (h.hit ? h.t : reach), h.n, h.hit ? h.t : reach, h.hit}); };
	const RayHit top = col.ray(p, {0, 0, 1}, reach), bot = col.ray(p, {0, 0, -1}, reach); std::vector<float> zs{p.z}; if (top.hit && top.t > .5f) zs.push_back(top.p.z - .3f); if (bot.hit && bot.t > 1.1f) zs.push_back(bot.p.z + std::min(1.5f, bot.t * .6f));
	for (float z : zs) { const V3 c{p.x, p.y, z}; if (z != p.z && col.ray(p, c - p, std::fabs(z - p.z)).hit) continue; from.push_back(c); for (int k = 0; k < 4; ++k) { const V3 d = yawDir(.4f + float(k) * kPi * .5f); const RayHit h = col.ray(c, d, 1.6f); const float s = h.hit ? h.t * .6f : 1.1f; if (s > .12f) from.push_back(c + d * s); } }
	for (const V3& o : from) for (int k = 0; k < 40; ++k) cast(flatHits, o, yawDir((float(k) + .5f) * kTau / 40.f));
	// Ausrichtung: Waende stehen in Schritten von 90 oder 45 Grad
	float s4 = 0, c4 = 0, s8 = 0, c8 = 0, n = 0; for (const Hit& h : flatHits) if (h.hit && std::fabs(h.n.z) < .25f) { const float a = yawOf(h.n); s4 += std::sin(4 * a); c4 += std::cos(4 * a); s8 += std::sin(8 * a); c8 += std::cos(8 * a); n += 1; }
	const float r4 = n > 0 ? std::hypot(s4, c4) / n : 0, r8 = n > 0 ? std::hypot(s8, c8) / n : 0; R.yaw = r4 >= .5f || r8 < .5f ? std::atan2(s4, c4) / 4 : std::atan2(s8, c8) / 8; const bool eight = r4 < .5f;
	auto plane = [&](const std::vector<Hit>& H, V3 a, float match, float need) { // naechste Ebene mit Normale -a, an der die meisten Strahlen enden
		std::vector<float> off; for (const Hit& h : H) if (h.hit && dot(h.n, a) < -match) off.push_back(dot(h.q - p, a)); std::sort(off.begin(), off.end());
		for (size_t i = 0; i < off.size();) { float o = off[i]; const float slack = .10f + (eight ? .04f * o : 0); size_t j = i; while (j < off.size() && off[j] <= off[i] + slack) o = off[j++]; float stop = 0, pass = 0; if (o > -.02f && j - i >= 4) for (const Hit& h : H) { const float v = dot(h.d, a); if (v < .55f) continue; const float s0 = dot(h.o - p, a), at = s0 + v * h.t; if (s0 > o) continue; if (h.hit && at >= o - slack - .02f && at <= o + .32f) stop += 1; else if (at > o + .32f) pass += 1; } if (stop >= 6 && stop >= need * (stop + pass)) return o; i = std::max(j, i + 1); }
		return kOpen; };
	for (int k = 0; k < 8; k += eight ? 1 : 2) R.side[k] = plane(flatHits, yawDir(R.yaw + float(k) * kPi * .25f), eight ? .90f : .96f, .62f);
	for (const V3& o : from) for (int k = 0; k < 9; ++k) { const V3 s = k ? yawDir(float(k) * kPi * .25f) * (k & 1 ? .8f : .4f) : V3{}; cast(up, o, norm(V3{s.x, s.y, 1})); cast(down, o, norm(V3{s.x, s.y, -1})); }
	R.hi = plane(up, {0, 0, 1}, .9f, .62f); const float lo = plane(down, {0, 0, -1}, .9f, .62f); if (lo < kOpen * .5f) R.lo = -lo;
	if (R.hi > kOpen * .5f && R.walls() >= 3) { float m = 0, c = 0; for (const Hit& h : up) if (h.hit) { m = std::max(m, h.q.z - p.z); c += 1; } if (c >= .85f * float(up.size())) R.hi = m + .05f; } // unter der Schraege: bis zum First
	return R;
}

void Rooms::bin() { grid.assign(4096, {}); auto key = [](int x, int y) { return (uint32_t(x) * 73856093u ^ uint32_t(y) * 19349663u) & 4095u; }; for (uint32_t i = 0; i < room.size(); ++i) { const V3 m = room[i].mid(), h = room[i].half(); const float r = std::hypot(h.x, h.y); for (int y = int(std::floor((m.y - r) / 16)); y <= int(std::floor((m.y + r) / 16)); ++y) for (int x = int(std::floor((m.x - r) / 16)); x <= int(std::floor((m.x + r) / 16)); ++x) { auto& c = grid[key(x, y)]; if (c.empty() || c.back() != i) c.push_back(i); } } }
int Rooms::at(V3 p, float slack) const { if (grid.empty()) return -1; int best = -1; float d = slack; for (uint32_t i : grid[(uint32_t(int(std::floor(p.x / 16))) * 73856093u ^ uint32_t(int(std::floor(p.y / 16))) * 19349663u) & 4095u]) if (const float b = room[i].beyond(p); b < d) { d = b; best = int(i); } return best; }
int Rooms::claim(const Collision& c, V3 p) { for (size_t i = 0; i < room.size(); ++i) if (len2(room[i].p - p) < 900 && room[i].beyond(p) < .02f) return int(i); const Prism q = prismAt(c, p); if (!q.closed()) return -1; const V3 h = q.half(); if (h.x > 13 || h.y > 13 || h.z > 7 || h.x < .5f || h.y < .5f || h.z < .8f) return -1; room.push_back(q); return int(room.size()) - 1; }

void Rooms::build(const World& w) {
	room.clear(); pane.clear(); lampRoom.clear(); lamp.clear(); const Collision& c = w.col;
	for (const Light& l : w.lights) { const int r = claim(c, l.p); lampRoom.push_back(r); lamp.push_back(r >= 0 ? room[size_t(r)].from(l.p) : prismAt(c, l.p, std::min(14.f, l.radius + 1))); }
	bin();
}
} // namespace aether
