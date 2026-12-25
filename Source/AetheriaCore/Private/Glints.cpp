#include "Aether/Glints.h"
#include "Aether/World.h"
#include <algorithm>
#include <array>
#include <cstring>

namespace aether {
namespace {
struct Heap { V3 p, n, c, top; float flux = 0, day = 0, most = 0; };
// Leuchtkraft wie in Shaders/AetherSurface.ush: Licht 1.4 + 2.2 nachts, Kristall nach Alpha, Blueten (u ueber 2) nachts staerker
template <class F> void each(const Geo& g, F&& f) {
	for (const Mat k : {Mat::Glow, Mat::Crystal}) { const Mesh& m = g.m[size_t(k)]; for (size_t i = 0; i + 2 < m.i.size(); i += 3) { const Vertex &a = m.v[m.i[i]], &b = m.v[m.i[i + 1]], &c = m.v[m.i[i + 2]]; const V3 n = cross(b.p - a.p, c.p - a.p); const float A = len(n) * .5f; if (A < 1e-7f) continue; const bool petal = k == Mat::Crystal && a.u > 2; const float s = k == Mat::Glow ? 5.2f : petal ? .55f * a.c.a : .70f * a.c.a, day = k == Mat::Glow ? .39f : petal ? .4f : 1.f; const V3 col = V3{a.c.r, a.c.g, a.c.b} * (s * A); const float fl = std::max({col.x, col.y, col.z}); if (fl > 0) f((a.p + b.p + c.p) * (1 / 3.f), n * (dot(n, a.n) < 0 ? -.5f / A : .5f / A), col, fl, day); } }
}
void add(Heap& h, V3 p, V3 n, V3 c, float fl, float day) { h.p += p * fl; h.n += n * fl; h.c += c; h.flux += fl; h.day += day * fl; if (fl > h.most) { h.most = fl; h.top = p; } }
bool make(const Heap& h, float scale, Glint& g) { // Zusammenfassung zu einem Licht: der Halbmesser waechst mit der Wurzel des Lichtstroms
	const float F = h.flux * scale * scale; if (F < .004f) return false; const float q = std::sqrt(F); g.n = norm(h.n); g.flat = smooth(.25f, .85f, len(h.n) / h.flux); g.r = clampf(1.1f + 2.3f * q, 1.2f, 6.f); g.c = h.c * (clampf(.16f + .85f * q, .16f, 1.1f) / std::max(1e-6f, std::max({h.c.x, h.c.y, h.c.z}))); g.day = h.day / h.flux; return true;
}
uint64_t mix64(uint64_t h, uint64_t v) { h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2); return h; }
uint64_t sumOf(const Geo& g) { uint64_t h = 0; for (const Mat k : {Mat::Glow, Mat::Crystal}) { const Mesh& m = g.m[size_t(k)]; if (m.i.empty()) continue; h = mix64(h, m.i.size()); for (const Vertex* v : {&m.v.front(), &m.v[m.v.size() / 2], &m.v.back()}) { uint32_t b[4]; std::memcpy(b, &v->p, 12); std::memcpy(b + 3, &v->c.r, 4); h = mix64(mix64(h, uint64_t(b[0]) << 32 | b[1]), uint64_t(b[2]) << 32 | b[3]); } } return h; }
// Ein Licht je leuchtendem Ding: feine Haeufchen sammeln, das staerkste zieht seine Nachbarn an und bestimmt den Ort. So sitzt kein Lichtfleck zwischen zwei Pilzen
void gather(const Geo& g, std::vector<Glint>& out) {
	std::map<std::array<int, 3>, Heap> fine; each(g, [&](V3 p, V3 n, V3 c, float fl, float day) { add(fine[{int(std::floor(p.x / .6f)), int(std::floor(p.y / .6f)), int(std::floor(p.z / .6f))}], p, n, c, fl, day); });
	std::vector<const Heap*> by; for (const auto& [k, h] : fine) by.push_back(&h); std::stable_sort(by.begin(), by.end(), [](const Heap* a, const Heap* b) { return a->flux > b->flux; }); constexpr float R = 1.5f; std::map<std::array<int, 3>, std::vector<int>> grid; std::vector<Heap> seat; std::vector<V3> mid; auto cell = [](V3 p) { return std::array<int, 3>{int(std::floor(p.x / R)), int(std::floor(p.y / R)), int(std::floor(p.z / R))}; };
	for (const Heap* h : by) { const V3 p = h->p * (1 / h->flux); const auto c = cell(p); int best = -1; float d = R * R; for (int z = -1; z < 2; ++z) for (int y = -1; y < 2; ++y) for (int x = -1; x < 2; ++x) if (const auto it = grid.find({c[0] + x, c[1] + y, c[2] + z}); it != grid.end()) for (int i : it->second) if (const float e = len2(mid[size_t(i)] - p); e < d) { d = e; best = i; } if (best < 0) { grid[c].push_back(int(seat.size())); seat.push_back(*h); mid.push_back(p); continue; } Heap& s = seat[size_t(best)]; s.p += h->p; s.n += h->n; s.c += h->c; s.flux += h->flux; s.day += h->day; }
	for (size_t i = 0; i < seat.size(); ++i) { const Heap& h = seat[i]; Glint q; if (!make(h, 1, q)) continue; V3 to = h.p * (1 / h.flux) - mid[i]; if (const float l = len(to); l > .35f) to = to * (.35f / l); q.p = mid[i] + to + h.n * (.22f / h.flux); out.push_back(q); }
}
}

bool Glints::sync(const World& w, const Geo* built) {
	uint64_t now = mix64(mix64(w.inst.size(), w.lights.size()), built ? sumOf(*built) : 0); for (const Geo& g : w.geos) if (!g.m[size_t(Mat::Glow)].i.empty() || !g.m[size_t(Mat::Crystal)].i.empty()) now = mix64(now, sumOf(g)); now = mix64(now, w.geos.size()); if (now == was) return false; was = now; on.assign(w.geos.size(), 1.f);
	std::vector<Glint> L; auto lamp = [&](V3 p) { for (const Light& l : w.lights) if (len2(l.p - p) < 1.2f) return true; return false; }; // was in einer Laterne brennt, zaehlt schon
	std::map<std::string, Part> keep; auto take = [&](const Geo& g, const std::string& id, int nr) { const uint64_t s = sumOf(g); if (!s) return; Part& P = keep[id]; if (const auto it = part.find(id); it != part.end() && it->second.sum == s) P = std::move(it->second); else { P.sum = s; P.g.clear(); gather(g, P.g); } for (Glint q : P.g) if (!lamp(q.p)) { q.geo = nr; L.push_back(q); } };
	for (size_t i = 0; i < w.geos.size(); ++i) take(w.geos[i], w.geos[i].id + "#" + std::to_string(i), int(i)); if (built) take(*built, "*", -1); part = std::move(keep);
	std::vector<Heap> P(w.protos.size()); for (size_t i = 0; i < P.size(); ++i) each(w.protos[i], [&](V3 p, V3 n, V3 c, float fl, float day) { add(P[i], p, n, c, fl, day); }); for (const Inst& t : w.inst) if (t.proto < P.size() && P[t.proto].flux > 0) { Glint q; if (!make(P[t.proto], t.scale, q)) continue; q.p = t.x.at(P[t.proto].p * (t.scale / P[t.proto].flux)) + V3{0, 0, .1f}; q.n = rot(t.x.q, q.n); if (!lamp(q.p)) L.push_back(q); }
	// Faecher zu 16 m
	auto cell = [](V3 p) { return std::pair<int, int>{int(std::floor(p.x / Cell)), int(std::floor(p.y / Cell))}; }; first.assign(1025, 0); for (const Glint& q : L) { const auto c = cell(q.p); ++first[key(c.first, c.second) + 1]; } for (size_t i = 1; i < first.size(); ++i) first[i] += first[i - 1]; all.resize(L.size()); at.resize(L.size()); std::vector<uint32_t> put(first.begin(), first.end() - 1); for (const Glint& q : L) { const auto c = cell(q.p); const uint32_t i = put[key(c.first, c.second)]++; all[i] = q; at[i] = c; } return true;
}
} // namespace aether
