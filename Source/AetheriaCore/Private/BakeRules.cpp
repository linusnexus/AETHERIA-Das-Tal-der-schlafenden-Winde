// Regeldatei spiel.bin: alles, was das laufende Spiel von der Welt wissen muss, Bit fuer Bit wie gebaut.
#include "Aether/Bake.h"
#include "Aether/Folk.h"
#include "BakeMesh.h"
#include <array>
#include <bit>
#include <cstring>
#include <type_traits>
#include <unordered_map>

namespace aether {
namespace {
// Dieselbe Funktion pass() beschreibt Schreiben und Lesen, so koennen die beiden Seiten nicht auseinanderlaufen.
struct Out { static constexpr bool reads = false; std::vector<uint8_t> b; bool ok = true; void raw(void* p, size_t n) { const uint8_t* q = static_cast<const uint8_t*>(p); b.insert(b.end(), q, q + n); } bool room(size_t) const { return true; } };
struct In { static constexpr bool reads = true; const uint8_t *p, *e; bool ok = true; void raw(void* d, size_t n) { if (size_t(e - p) < n) { ok = false; p = e; std::memset(d, 0, n); return; } std::memcpy(d, p, n); p += n; } bool room(size_t n) { if (n > size_t(e - p)) ok = false; return ok; } };

template <class A, class T> std::enable_if_t<std::is_arithmetic_v<T> || std::is_enum_v<T>> pass(A& a, T& v) { a.raw(&v, sizeof v); }
template <class A> void pass(A& a, V2& v) { pass(a, v.x); pass(a, v.y); }
template <class A> void pass(A& a, V3& v) { pass(a, v.x); pass(a, v.y); pass(a, v.z); }
template <class A> void pass(A& a, Quat& q) { pass(a, q.x); pass(a, q.y); pass(a, q.z); pass(a, q.w); }
template <class A> void pass(A& a, Xf& x) { pass(a, x.p); pass(a, x.q); }
template <class A> void pass(A& a, Col& c) { pass(a, c.r); pass(a, c.g); pass(a, c.b); pass(a, c.a); }
template <class A> void pass(A& a, std::string& s) { uint32_t n = uint32_t(s.size()); pass(a, n); if (!a.room(n)) return; if constexpr (A::reads) s.resize(n); if (n) a.raw(s.data(), n); }
template <class A, class T> void pass(A& a, std::vector<T>& v);
template <class A> void pass(A& a, PolyPt& p) { pass(a, p.p); pass(a, p.w); }
template <class A> void pass(A& a, Polyline& l) { pass(a, l.id); pass(a, l.pts); }
template <class A> void pass(A& a, NavNode& n) { pass(a, n.id); pass(a, n.p); pass(a, n.to); }
template <class A> void pass(A& a, Door& d) { pass(a, d.id); pass(a, d.dyn); pass(a, d.center); pass(a, d.half); pass(a, d.yaw); pass(a, d.label); pass(a, d.openAngle); }
template <class A> void pass(A& a, Light& l) { pass(a, l.p); pass(a, l.c); pass(a, l.radius); pass(a, l.power); pass(a, l.nightOnly); pass(a, l.indoor); }
template <class A> void pass(A& a, Place& p) { pass(a, p.id); pass(a, p.name); pass(a, p.building); pass(a, p.kind); pass(a, p.p); pass(a, p.floor); pass(a, p.nav); pass(a, p.gated); }
template <class A> void pass(A& a, Seat& s) { pass(a, s.id); pass(a, s.p); pass(a, s.yaw); pass(a, s.up); pass(a, s.wade); }
template <class A> void pass(A& a, DynBox& b) { pass(a, b.c); pass(a, b.h); pass(a, b.q); pass(a, b.on); pass(a, b.mat); pass(a, b.flags); } // rim: haengt an Koerpern, die erst im Spiel entstehen
template <class A> void pass(A& a, VillageSpots& s) { pass(a, s.house); pass(a, s.mid); pass(a, s.post); }
template <class A, class T> void pass(A& a, std::vector<T>& v) { uint32_t n = uint32_t(v.size()); pass(a, n); if (!a.room(n)) return; /* jeder Eintrag braucht mindestens ein Byte */ if constexpr (A::reads) v.resize(n); for (T& q : v) { pass(a, q); if (!a.ok) return; } }

struct Small { // alles Kleine in einem Abschnitt
	World& w; V3 foot; std::vector<std::string> dynId; std::vector<Xf> dynRest; std::vector<V2> axis; VillageSpots folk;
	template <class A> void all(A& a) { pass(a, w.terrain.streams); pass(a, w.terrain.trails); pass(a, w.terrain.canalLine); pass(a, axis); pass(a, dynId); pass(a, dynRest); pass(a, w.doors); pass(a, w.lights); pass(a, w.places); pass(a, w.seats); pass(a, w.bath); pass(a, w.nav.n); pass(a, w.canal); pass(a, w.col.boxes); pass(a, foot); pass(a, folk); }
};
struct Hash3 { size_t operator()(const std::array<uint32_t, 3>& k) const { uint64_t h = k[0] * 0x9e3779b97f4a7c15ull; h = (h ^ (h >> 29) ^ k[1]) * 0xbf58476d1ce4e5b9ull; h = (h ^ (h >> 32) ^ k[2]) * 0x94d049bb133111ebull; return size_t(h ^ (h >> 31)); } };
} // namespace

std::vector<uint8_t> bakeRules(const World& w) {
	BakeWriter o; { const uint32_t v = kRulesVersion; o.add("FASS", &v, 1, 4); }
	{ // Hoehen: Unterschied der Bitmuster zur Zeile davor, den Rest macht Step32
		constexpr size_t W = Terrain::N + 1; std::vector<uint32_t> b(w.terrain.h.size()); if (!b.empty()) std::memcpy(b.data(), w.terrain.h.data(), b.size() * 4); for (size_t k = b.size(); k-- > W;) b[k] -= b[k - W]; o.add("HOEH", b.data(), b.size(), 4, BakeCode::Step32);
	}
	{ // Dreiecke der Kollision in ihrer Reihenfolge, gemeinsame Ecken nur einmal
		const std::vector<Tri>& T = w.col.all(); std::unordered_map<std::array<uint32_t, 3>, uint32_t, Hash3> seen; seen.reserve(T.size()); std::vector<V3> pts; std::vector<uint32_t> idx; idx.reserve(T.size() * 3); std::vector<uint8_t> kind; kind.reserve(T.size() * 2);
		for (const Tri& t : T) { for (const V3& p : {t.a, t.b, t.c}) { const std::array<uint32_t, 3> k{std::bit_cast<uint32_t>(p.x), std::bit_cast<uint32_t>(p.y), std::bit_cast<uint32_t>(p.z)}; const auto [it, fresh] = seen.try_emplace(k, uint32_t(pts.size())); if (fresh) pts.push_back(p); idx.push_back(it->second); } kind.push_back(t.mat); kind.push_back(t.flags); }
		o.add("ECKE", pts.data(), pts.size(), 12, BakeCode::Step32); o.add("DREI", idx.data(), T.size(), 12, BakeCode::Index32); o.add("ARTE", kind.data(), T.size(), 2, BakeCode::Step8);
	}
	{
		World& m = const_cast<World&>(w); /* pass() schreibt beim Speichern nichts zurueck */ Small s{m, {}, {}, {}, w.terrain.axis(), villageSpots()}; for (const Dyn& d : w.dyn) { s.dynId.push_back(d.id); s.dynRest.push_back(d.rest); }
		V3 sum; int n = 0; float lo = 1e9f; for (const Vertex& v : w.fall.v) lo = std::min(lo, v.p.z); for (const Vertex& v : w.fall.v) if (v.p.z < lo + 1.5f) { sum += v.p; ++n; } s.foot = n ? sum * (1.f / float(n)) : V3{0, 0, -1e9f}; // vom Wasserfall braucht das Spiel nur den Fusspunkt, siehe Vfx::init
		Out a; s.all(a); o.add("WELT", a.b.data(), a.b.size(), 1);
	}
	{ std::vector<const Mesh*> m; std::vector<uint32_t> at; for (size_t i = 0; i < w.dyn.size(); ++i) for (size_t k = 0; k < size_t(Mat::Count); ++k) if (const Mesh& q = w.dyn[i].geo.m[k]; !q.i.empty()) { m.push_back(&q); at.push_back(uint32_t(i << 8 | k)); } bakeMeshes(o, m, at); } // bewegliche Teile: ihre Netze zeichnet das Spiel selbst
	return o.file(BakeKind::Rules);
}

void Terrain::restore(std::vector<V2> axis) {
	axisTab = std::move(axis); markStreams(); nrm.resize(h.size()); mask.clear(); for (int y = 0; y <= N; ++y) for (int x = 0; x <= N; ++x) nrm[size_t(y) * (N + 1) + size_t(x)] = slope(x, y);
}

bool World::open(const uint8_t* d, size_t n) {
	std::vector<BakeData> f; if (!bakeRead(d, n, BakeKind::Rules, f)) return false;
	auto part = [&](const char* name, size_t stride) -> const BakeData* { for (const BakeData& q : f) if (std::memcmp(q.head.name, name, 4) == 0) return q.head.stride == stride ? &q : nullptr; return nullptr; };
	const BakeData *ver = part("FASS", 4), *hs = part("HOEH", 4), *ps = part("ECKE", 12), *is = part("DREI", 12), *ks = part("ARTE", 2), *sm = part("WELT", 1); constexpr size_t W = Terrain::N + 1;
	if (!ver || !hs || !ps || !is || !ks || !sm || ver->head.n != 1 || *ver->as<uint32_t>() != kRulesVersion || hs->head.n != W * W || is->head.n != ks->head.n) return false;
	*this = World{};
	Small s{*this, {}, {}, {}, {}, {}}; In a{sm->v.data(), sm->v.data() + sm->v.size()}; s.all(a); if (!a.ok || a.p != a.e || s.dynId.size() != s.dynRest.size()) { *this = World{}; return false; }
	{ std::vector<uint32_t> b(hs->as<uint32_t>(), hs->as<uint32_t>() + W * W); for (size_t k = W; k < b.size(); ++k) b[k] += b[k - W]; terrain.h.resize(b.size()); std::memcpy(terrain.h.data(), b.data(), b.size() * 4); terrain.restore(std::move(s.axis)); }
	for (size_t i = 0; i < s.dynId.size(); ++i) { Dyn q; q.id = s.dynId[i]; q.geo.id = q.id; q.rest = s.dynRest[i]; dyn.push_back(std::move(q)); }
	std::vector<Mesh> m; std::vector<uint32_t> at; if (!openMeshes(f, m, at)) { *this = World{}; return false; } for (size_t i = 0; i < m.size(); ++i) { const size_t j = at[i] >> 8, k = at[i] & 255; if (j >= dyn.size() || k >= size_t(Mat::Count)) { *this = World{}; return false; } dyn[j].geo.m[k] = std::move(m[i]); }
	for (size_t i = 0; i < nav.n.size(); ++i) { nav.byId[nav.n[i].id] = int(i); for (const int t : nav.n[i].to) if (t < 0 || size_t(t) >= nav.n.size()) { *this = World{}; return false; } }
	for (const Door& q : doors) if (q.dyn >= int(dyn.size())) { *this = World{}; return false; }
	if (s.foot.z > -1e8f) fall.v.push_back({s.foot, {0, 0, 1}, 0, 0, {}});
	std::vector<Tri> t(is->head.n); const V3* p = ps->as<V3>(); const uint32_t *ix = is->as<uint32_t>(), np = ps->head.n; const uint8_t* k = ks->v.data();
	for (size_t i = 0; i < t.size(); ++i) { const uint32_t x = ix[i * 3], y = ix[i * 3 + 1], z = ix[i * 3 + 2]; if (x >= np || y >= np || z >= np) { *this = World{}; return false; } t[i] = {p[x], p[y], p[z], k[i * 2], k[i * 2 + 1]}; }
	const std::vector<DynBox> boxes = std::move(col.boxes); col.build(&terrain, std::move(t)); col.boxes = boxes; setVillageSpots(std::move(s.folk)); return true;
}

} // namespace aether
