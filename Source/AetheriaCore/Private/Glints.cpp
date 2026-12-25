#include "Aether/Glints.h"
#include "Aether/World.h"
#include <array>
#include <map>

namespace aether {
namespace {
struct Heap { V3 p, n, c; float flux = 0, day = 0; };
// Leuchtkraft wie in Shaders/AetherSurface.ush: Licht 1.4 + 2.2 nachts, Kristall nach Alpha, Blueten (u ueber 2) nachts staerker
template <class F> void each(const Geo& g, F&& f) {
	for (const Mat k : {Mat::Glow, Mat::Crystal}) { const Mesh& m = g.m[size_t(k)]; for (size_t i = 0; i + 2 < m.i.size(); i += 3) { const Vertex &a = m.v[m.i[i]], &b = m.v[m.i[i + 1]], &c = m.v[m.i[i + 2]]; const V3 n = cross(b.p - a.p, c.p - a.p); const float A = len(n) * .5f; if (A < 1e-7f) continue; const bool petal = k == Mat::Crystal && a.u > 2; const float s = k == Mat::Glow ? 5.2f : petal ? .55f * a.c.a : .70f * a.c.a, day = k == Mat::Glow ? .39f : petal ? .4f : 1.f; const V3 col = V3{a.c.r, a.c.g, a.c.b} * (s * A); const float fl = std::max({col.x, col.y, col.z}); if (fl > 0) f((a.p + b.p + c.p) * (1 / 3.f), n * (dot(n, a.n) < 0 ? -.5f / A : .5f / A), col, fl, day); } }
}
bool make(const Heap& h, float scale, Glint& g) { // Zusammenfassung zu einem Licht: der Halbmesser waechst mit der Wurzel des Lichtstroms
	const float F = h.flux * scale * scale; if (F < .004f) return false; const float q = std::sqrt(F); g.n = norm(h.n); g.flat = smooth(.25f, .85f, len(h.n) / h.flux); g.r = clampf(1.1f + 2.3f * q, 1.2f, 6.f); g.c = h.c * (clampf(.16f + .85f * q, .16f, 1.1f) / std::max(1e-6f, std::max({h.c.x, h.c.y, h.c.z}))); g.day = h.day / h.flux; return true;
}
void add(Heap& h, V3 p, V3 n, V3 c, float fl, float day) { h.p += p * fl; h.n += n * fl; h.c += c; h.flux += fl; h.day += day * fl; }
}

bool Glints::sync(const World& w, const Geo* built) {
	const size_t b = built ? built->m[size_t(Mat::Glow)].i.size() + built->m[size_t(Mat::Crystal)].i.size() : 0; if (geoN == w.geos.size() && instN == w.inst.size() && builtN == b && lampN == w.lights.size()) return false; geoN = w.geos.size(); instN = w.inst.size(); builtN = b; lampN = w.lights.size(); on.assign(geoN, 1.f);
	std::vector<Glint> L; auto lamp = [&](V3 p) { for (const Light& l : w.lights) if (len2(l.p - p) < 1.2f) return true; return false; }; // was in einer Laterne brennt, zaehlt schon
	auto heaps = [&](const Geo& g, int id) { std::map<std::array<int, 3>, Heap> H; each(g, [&](V3 p, V3 n, V3 c, float fl, float day) { add(H[{int(std::floor(p.x / 3.2f)), int(std::floor(p.y / 3.2f)), int(std::floor(p.z / 3.2f))}], p, n, c, fl, day); }); for (const auto& [k, h] : H) { Glint q; if (!make(h, 1, q)) continue; q.p = h.p * (1 / h.flux) + h.n * (.22f / std::max(1e-6f, h.flux)); q.geo = id; if (!lamp(q.p)) L.push_back(q); } };
	for (size_t i = 0; i < w.geos.size(); ++i) heaps(w.geos[i], int(i)); if (built) heaps(*built, -1);
	std::vector<Heap> P(w.protos.size()); for (size_t i = 0; i < P.size(); ++i) each(w.protos[i], [&](V3 p, V3 n, V3 c, float fl, float day) { add(P[i], p, n, c, fl, day); }); for (const Inst& t : w.inst) if (t.proto < P.size() && P[t.proto].flux > 0) { Glint q; if (!make(P[t.proto], t.scale, q)) continue; q.p = t.x.at(P[t.proto].p * (t.scale / P[t.proto].flux)) + V3{0, 0, .1f}; q.n = rot(t.x.q, q.n); if (!lamp(q.p)) L.push_back(q); }
	// Faecher zu 16 m
	auto cell = [](V3 p) { return std::pair<int, int>{int(std::floor(p.x / Cell)), int(std::floor(p.y / Cell))}; }; first.assign(1025, 0); for (const Glint& q : L) { const auto c = cell(q.p); ++first[key(c.first, c.second) + 1]; } for (size_t i = 1; i < first.size(); ++i) first[i] += first[i - 1]; all.resize(L.size()); at.resize(L.size()); std::vector<uint32_t> put(first.begin(), first.end() - 1); for (const Glint& q : L) { const auto c = cell(q.p); const uint32_t i = put[key(c.first, c.second)]++; all[i] = q; at[i] = c; } return true;
}
} // namespace aether
