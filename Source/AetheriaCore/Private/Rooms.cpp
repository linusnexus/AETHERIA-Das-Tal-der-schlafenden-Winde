#include "Aether/Rooms.h"
#include "Aether/World.h"
#include <cstring>

namespace aether {
Prism Prism::from(V3 q) const {
	Prism r = *this; r.p = q; const V3 d = q - p; const float c = std::cos(yaw), s = std::sin(yaw), x = c * d.x + s * d.y, y = c * d.y - s * d.x, k = .70710678f; const float m[8] = {x, (x + y) * k, y, (y - x) * k, -x, -(x + y) * k, -y, (x - y) * k};
	for (int i = 0; i < 8; ++i) if (side[i] < kOpen * .5f) r.side[i] = side[i] - m[i];
	if (hi < kOpen * .5f) r.hi = hi - d.z; if (lo > -kOpen * .5f) r.lo = lo - d.z;
	if (slope != 0) { const float t = std::fabs(slope), z = d.z * std::sqrt(1 - t * t), w = (slope > 0 ? y : x) * t; r.up0 = up0 - z - w; r.up1 = up1 - z + w; } return r;
}

// Strahlen von mehreren Punkten aus: ein Pfosten verdeckt nur einem davon die Wand. Eine Ebene ist Wand, wenn die meisten Strahlen, die sie erreichen, dort enden
Prism prismAt(const Nearby& col, V3 p, float reach, bool rock, float* fit) {
	Prism R; R.p = p; struct Hit { V3 o, d, q, n; float t; bool hit, wild; }; std::vector<Hit> flatHits, up, down; std::vector<V3> from; auto cast = [&](std::vector<Hit>& to, V3 o, V3 d) { const RayHit h = col.cast(o, d, reach); to.push_back({o, d, o + d * (h.hit ? h.t : reach), h.n, h.hit ? h.t : reach, h.hit, !rock && (h.mat == uint8_t(Mat::Terrain) || h.mat == uint8_t(Mat::Rock))}); };
	const RayHit top = col.cast(p, {0, 0, 1}, reach), bot = col.cast(p, {0, 0, -1}, reach); std::vector<float> zs{p.z}; if (top.hit && top.t > .5f) zs.push_back(top.p.z - .3f); if (bot.hit && bot.t > 1.1f) zs.push_back(bot.p.z + std::min(1.5f, bot.t * .6f));
	for (float z : zs) { const V3 c{p.x, p.y, z}; if (z != p.z && col.cast(p, {0, 0, z > p.z ? 1.f : -1.f}, std::fabs(z - p.z)).hit) continue; from.push_back(c); for (int k = 0; k < 3; ++k) { const V3 d = yawDir(.4f + z + float(k) * kTau / 3); const RayHit h = col.cast(c, d, 1.6f); const float s = h.hit ? h.t * .6f : 1.1f; if (s > .12f) from.push_back(c + d * s); } }
	for (size_t i = 0; i < from.size(); ++i) for (int k = 0; k < 24; ++k) cast(flatHits, from[i], yawDir((float(k) + (i % 2 ? .25f : .75f)) * kTau / 24.f));
	// Ausrichtung: Waende stehen in Schritten von 90 oder 45 Grad
	float s4 = 0, c4 = 0, s8 = 0, c8 = 0, n = 0; for (const Hit& h : flatHits) if (h.hit && std::fabs(h.n.z) < .25f) { const float a = yawOf(h.n); s4 += std::sin(4 * a); c4 += std::cos(4 * a); s8 += std::sin(8 * a); c8 += std::cos(8 * a); n += 1; }
	const float r4 = n > 0 ? std::hypot(s4, c4) / n : 0, r8 = n > 0 ? std::hypot(s8, c8) / n : 0; R.yaw = r4 >= .5f || r8 < .5f ? std::atan2(s4, c4) / 4 : std::atan2(s8, c8) / 8; const bool eight = r4 < .5f && r8 >= .5f;
	auto plane = [&](const std::vector<Hit>& H, V3 a, float match, float need, int least, float part = .8f) { // naechste Ebene mit Normale -a, an der die meisten Strahlen enden
		std::vector<float> off; for (const Hit& h : H) if (h.hit && !h.wild && dot(h.n, a) < -match) off.push_back(dot(h.q - p, a)); std::sort(off.begin(), off.end());
		for (size_t i = 0; i < off.size();) { float o = off[i]; const float slack = .10f + (eight ? .04f * o : 0); size_t j = i; while (j < off.size() && off[j] <= off[i] + slack) o = off[j++]; float stop = 0, pass = 0; std::vector<float> ends; if (o > -.02f && j - i >= 3) for (const Hit& h : H) { const float v = dot(h.d, a); if (v < .45f) continue; const float s0 = dot(h.o - p, a), at = s0 + v * h.t; if (s0 > o) continue; if (h.hit && at >= o - slack - .02f && at <= o + .32f) { stop += 1; ends.push_back(at); } else if (at > o + .32f) pass += 1; } if (stop >= float(least) && stop >= need * (stop + pass)) { std::sort(ends.begin(), ends.end()); return std::max(o, ends[size_t(float(ends.size() - 1) * part)]); } /* Balken und Pfosten stehen vor der Wand: gemessen wird bis zur Flaeche dahinter */ i = std::max(j, i + 1); }
		return kOpen; };
	for (int k = 0; k < 8; k += eight ? 1 : 2) R.side[k] = plane(flatHits, yawDir(R.yaw + float(k) * kPi * .25f), eight ? .90f : .96f, .62f, 5);
	for (const V3& o : from) for (int k = 0; k < 7; ++k) { const V3 s = k ? yawDir(R.yaw + float(k) * kPi / 3 + .3f) * (k & 1 ? .9f : .45f) : V3{}; cast(up, o, norm(V3{s.x, s.y, 1})); if (k < 5) cast(down, o, norm(V3{s.x, s.y, -1})); }
	R.hi = plane(up, {0, 0, 1}, .9f, .62f, 6, .97f); const float lo = plane(down, {0, 0, -1}, .9f, .62f, 6); if (lo < kOpen * .5f) R.lo = -lo;
	if (R.walls() >= 3) { // unter dem Dach: zwei Schraegen
		float sum[2] = {0, 0}, cnt[2] = {0, 0}; std::vector<float> o0[2], o1[2]; const V3 ax[2] = {yawDir(R.yaw + kPi * .5f), yawDir(R.yaw)}; for (const Hit& h : up) if (h.hit && h.n.z < -.3f && h.n.z > -.95f) for (int a = 0; a < 2; ++a) { const float v = -dot(h.n, ax[a]); if (std::fabs(v) > .92f * std::sqrt(1 - h.n.z * h.n.z)) { sum[a] += std::fabs(v); cnt[a] += 1; (v > 0 ? o0[a] : o1[a]).push_back(-dot(h.q - p, h.n)); } }
		const int a = cnt[1] > cnt[0]; float all = 0; for (const Hit& h : up) all += h.hit; if (cnt[a] >= 8 && cnt[a] >= .3f * all) { auto far = [](std::vector<float>& v) { if (v.empty()) return kOpen; std::sort(v.begin(), v.end()); return v[v.size() * 3 / 4] + .06f; }; R.slope = (a ? -1.f : 1.f) * std::min(.98f, sum[a] / cnt[a]); R.up0 = far(o0[a]); R.up1 = far(o1[a]); }
		if (R.hi > kOpen * .5f) { std::vector<float> z; for (const Hit& h : up) if (h.hit) z.push_back(h.q.z - p.z); if (float(z.size()) >= .85f * float(up.size())) { std::sort(z.begin(), z.end()); R.hi = (R.slope != 0 ? z.back() : z[z.size() / 3]) + .05f; } } }
	if (fit) { float in = 0, all = 0; for (const auto* H : {&flatHits, &up, &down}) for (const Hit& h : *H) if (h.hit) { all += 1; in += std::fabs(R.beyond(h.q)) < .22f; } *fit = all > 0 ? in / all : 0; } // Anteil der Treffer, die auf den gefundenen Waenden liegen
	return R;
}

void Rooms::bin() { grid.assign(4096, {}); for (uint32_t i = 0; i < room.size(); ++i) { const V3 m = room[i].mid(), h = room[i].half(); const float r = std::hypot(h.x, h.y); for (int y = int(std::floor((m.y - r) / 16)); y <= int(std::floor((m.y + r) / 16)); ++y) for (int x = int(std::floor((m.x - r) / 16)); x <= int(std::floor((m.x + r) / 16)); ++x) { auto& c = grid[(uint32_t(x) * 73856093u ^ uint32_t(y) * 19349663u) & 4095u]; if (c.empty() || c.back() != i) c.push_back(i); } } }
int Rooms::at(V3 p, float slack) const { if (grid.empty()) return -1; int best = -1; float d = slack; for (uint32_t i : grid[(uint32_t(int(std::floor(p.x / 16))) * 73856093u ^ uint32_t(int(std::floor(p.y / 16))) * 19349663u) & 4095u]) if (const float b = room[i].beyond(p); b < d) { d = b; best = int(i); } return best; }
void Rooms::attach(int r) { std::vector<int>& g = glass[size_t(r)]; g.clear(); const Prism& q = room[size_t(r)]; for (size_t i = 0; i < pane.size(); ++i) { Pane& a = pane[i]; if (len2(a.mid - q.p) > 900) continue; const float at = q.beyond(a.mid); if (at > .45f || at < -.35f) continue; if (len2(a.out) < .5f) { const V3 n = norm(flat(a.mid - q.mid())); a.out = n; } if (q.beyond(a.mid - a.out * .5f) < .12f && q.beyond(a.mid + a.out * .7f) > 0) { a.room = r; g.push_back(int(i)); } } }
void Rooms::around(const Terrain& t, V3 p, float reach) { near.build(bins ? *bins : own, &t, p, reach); }
int Rooms::claim(const Terrain& t, V3 p) {
	for (size_t i = 0; i < room.size(); ++i) if (len2(room[i].p - p) < 900 && room[i].beyond(p) < .02f) return int(i);
	around(t, p, 14); const Prism q = prismAt(near, p); if (!q.closed()) return -1; const V3 h = q.half(); if (h.x > 13 || h.y > 13 || h.z > 7 || h.x < .5f || h.y < .5f || h.z < .8f) return -1;
	room.push_back(q); glass.push_back({}); attach(int(room.size()) - 1); bin(); return int(room.size()) - 1;
}

// Eine Scheibe ist im Netz ein Viereck aus vier Ecken; die Farbe traegt die Richtung nach draussen (glassOut)
void Rooms::panes(const World& w, const Geo* built) {
	pane.clear(); auto add = [&](const Geo& g) { const Mesh& m = g.m[size_t(Mat::Glass)]; for (size_t i = 0; i + 3 < m.v.size(); i += 4) { const V3 a = m.v[i].p, b = m.v[i + 1].p, c = m.v[i + 2].p, d = m.v[i + 3].p, e = b - a, f = d - a; const float ew = len(e), fh = len(f); if (len2(a + c - b - d) > .01f || ew < .15f || fh < .15f) continue; const bool up = std::fabs(f.z) > std::fabs(e.z); const V3 n = norm(cross(e, f)); if (std::fabs(n.z) > .3f) continue; const Col k = m.v[i].c; Pane q; q.mid = (a + b + c + d) * .25f; q.hw = (up ? ew : fh) * .5f; q.hh = (up ? fh : ew) * .5f; q.out = k.b > .99f ? norm(V3{k.r * 2 - 1, k.g * 2 - 1, 0}) : V3{}; if (!pane.empty() && len2(pane.back().mid - q.mid) < 1e-4f) continue; /* die Rueckseite derselben Scheibe */ pane.push_back(q); } };
	for (const Geo& g : w.geos) add(g); if (built) add(*built);
}

bool Rooms::sync(const World& w, const Geo* built) {
	uint64_t h = 1469598103934665603ull; for (const Light& l : w.lights) { h = (h ^ uint64_t(int64_t(l.p.x * 100) * 73856093 ^ int64_t(l.p.y * 100) * 19349663 ^ int64_t(l.p.z * 100) * 83492791)) * 1099511628211ull; } const size_t bn = built ? built->m[size_t(Mat::Glass)].v.size() : 0;
	const bool same = h == mark && site.size() == w.lights.size(), neu = !bins && own.tris != &w.col.all() /* andere Welt mit zufaellig gleich vielen Dreiecken */, still = !neu && tris == w.col.count() && geoN == w.geos.size() && built0 == bn; if (same && still) return false;
	if (!bins && (neu || tris != w.col.count())) own.build(w.col.all());
	if (geoN != w.geos.size() || built0 != bn) { panes(w, built); for (size_t r = 0; r < room.size(); ++r) attach(int(r)); }
	if (!still && tris != ~size_t(0)) for (Site& s : site) if (s.state == 1) s.state = 2;
	if (!same) { old.insert(old.end(), site.begin(), site.end()); site.assign(w.lights.size(), {}); for (size_t i = 0; i < site.size(); ++i) { Site& s = site[i]; s.p = w.lights[i].p; s.radius = w.lights[i].radius; s.shown = tris == ~size_t(0) ? 1.f : 0.f; for (const Site& o : old) if (o.state && len2(o.p - s.p) < 1e-4f && std::fabs(o.radius - s.radius) < 1) { s.wall = o.wall; s.room = o.room; s.state = o.state; s.shown = o.shown; break; } } old.erase(std::remove_if(old.begin(), old.end(), [&](const Site& o) { return !o.state; }), old.end()); if (old.size() > 4096) old.clear(); }
	mark = h; tris = w.col.count(); geoN = w.geos.size(); built0 = bn; return true;
}

int Rooms::work(const World& w, V3 eye, float reach, int most) {
	int done = 0; while (done < most) {
		int best = -1; float d = reach; for (size_t i = 0; i < site.size(); ++i) if (site[i].state != 1) if (const float e = dist(site[i].p, eye) - site[i].radius + (site[i].state == 2 ? 20.f : 0.f); e < d) { d = e; best = int(i); } if (best < 0) break;
		Site& s = site[size_t(best)]; if (s.state == 2 && s.room >= 0) { around(w.terrain, room[size_t(s.room)].p, 14); const Prism q = prismAt(near, room[size_t(s.room)].p); if (q.closed()) { room[size_t(s.room)] = q; attach(s.room); bin(); } }
		s.room = w.lights[size_t(best)].radius < 14 ? claim(w.terrain, s.p) : -1; if (s.room >= 0) s.wall = room[size_t(s.room)].from(s.p); else { const float r = std::min(14.f, s.radius + 1); around(w.terrain, s.p, r); s.wall = prismAt(near, s.p, r, false); /* Boden im Freien ist keine Wand: am Hang laege sonst alles Tiefere im Dunkeln. Nur unter Stegen und Lauben */ if (s.wall.lo > -kOpen * .5f && (std::fabs(s.p.x) > Terrain::kHalf || std::fabs(s.p.y) > Terrain::kHalf || s.p.z + s.wall.lo - w.terrain.height(s.p.x, s.p.y) < 1.2f)) s.wall.lo = -kOpen; } s.state = 1; ++done; }
	return done;
}

namespace { template <class T> void put(std::vector<uint8_t>& o, const T& v) { const size_t n = o.size(); o.resize(n + sizeof(T)); std::memcpy(o.data() + n, &v, sizeof(T)); } template <class T> bool get(const uint8_t*& p, const uint8_t* e, T& v) { if (size_t(e - p) < sizeof(T)) return false; std::memcpy(&v, p, sizeof(T)); p += sizeof(T); return true; } constexpr uint32_t kRoomMark = 0x31524541; /* AER1 */ }
void Rooms::save(std::vector<uint8_t>& o) const { put(o, kRoomMark); put(o, uint32_t(room.size())); for (const Prism& q : room) put(o, q); uint32_t n = 0; for (const Site& s : site) n += s.state == 1; put(o, n); for (const Site& s : site) if (s.state == 1) { put(o, s.p); put(o, s.radius); put(o, s.wall); put(o, int32_t(s.room)); } }
bool Rooms::load(const uint8_t* p, size_t n) { // vor dem ersten sync
	const uint8_t* e = p + n; uint32_t m = 0, k = 0; if (!get(p, e, m) || m != kRoomMark || !get(p, e, k) || k > 100000) return false; std::vector<Prism> r(k); for (Prism& q : r) if (!get(p, e, q)) return false; if (!get(p, e, k) || k > 1000000) return false; std::vector<Site> s(k); for (Site& q : s) { int32_t id = -1; if (!get(p, e, q.p) || !get(p, e, q.radius) || !get(p, e, q.wall) || !get(p, e, id) || id >= int32_t(r.size())) return false; q.room = id; q.state = 1; }
	clear(); room = std::move(r); glass.resize(room.size()); old = std::move(s); bin(); return true;
}
} // namespace aether
